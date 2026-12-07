#include "ChildProcess.h"
#include <array>
#include <boost/asio.hpp>
#include <boost/asio/experimental/awaitable_operators.hpp>
#include <future>
#include <system_error>
#include <windows.h>

using namespace asio::experimental::awaitable_operators;

static void check(BOOL success) {
    if (!success)
        throw std::system_error(GetLastError(), std::system_category());
}
// Правила разбора аргументов Windows CRT. Обратные слеши перед кавычкой удваиваются.
static std::wstring quote(const std::wstring& arg) {
    std::wstring text = L"\"";
    size_t slashes = 0;
    for (wchar_t c : arg) {
        if (c == L'\\') {
            ++slashes;
            continue;
        }
        text.append(c == L'"' ? 2 * slashes + 1 : slashes, L'\\');
        text += c;
        slashes = 0;
    }
    text.append(2 * slashes, L'\\');
    return text + L'"';
}

ChildProcess::ChildProcess(asio::io_context& io, const Job& job)
    : output(io), errors(io), handle(io) {
    asio::writable_pipe out(io), err(io);
    asio::connect_pipe(output, out);
    asio::connect_pipe(errors, err);
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdOutput = out.native_handle();
    startup.hStdError = err.native_handle();
    check(SetHandleInformation(startup.hStdOutput, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT));
    check(SetHandleInformation(startup.hStdError, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT));
    std::wstring line;
    for (const auto& arg : job) {
        if (!line.empty())
            line += L' ';
        line += quote(arg);
    }
    PROCESS_INFORMATION process{};
    check(CreateProcessW(job.at(0).c_str(), line.data(), nullptr, nullptr, TRUE, 0, nullptr,
                         nullptr, &startup, &process));
    CloseHandle(process.hThread);
    handle.assign(process.hProcess);
}
unsigned long ChildProcess::exitCode() {
    DWORD code;
    check(GetExitCodeProcess(handle.native_handle(), &code));
    return code;
}

static void append(std::string& dest, const char* data, size_t count,
                   boost::system::error_code ec) {
    dest.append(data, count);
    if (ec && ec != asio::error::eof && ec != asio::error::broken_pipe)
        throw boost::system::system_error(ec);
}
static void readSync(asio::readable_pipe& pipe, std::string& dest) {
    std::array<char, 8192> data;
    boost::system::error_code ec;
    while (!ec) {
        size_t n = pipe.read_some(asio::buffer(data), ec);
        append(dest, data.data(), n, ec);
    }
}
static asio::awaitable<void> readAsync(asio::readable_pipe& pipe, std::string& dest) {
    std::array<char, 8192> data;
    boost::system::error_code ec;
    while (!ec) {
        size_t n = co_await pipe.async_read_some(asio::buffer(data),
                                                 asio::redirect_error(asio::use_awaitable, ec));
        append(dest, data.data(), n, ec);
    }
}

void ChildProcess::collect(Report& report, size_t index) {
    auto& result = report.results[index];
    auto reader =
        std::async(std::launch::async, readSync, std::ref(errors), std::ref(result.errors));
    readSync(output, result.output);
    reader.get();
    handle.wait();
    result.code = exitCode();
    report.completed.push_back(index);
}

asio::awaitable<void> ChildProcess::waitAsync(Report& report, size_t index) {
    co_await handle.async_wait(asio::use_awaitable);
    report.completed.push_back(index);
    report.results[index].code = exitCode();
}

asio::awaitable<void> ChildProcess::collectAsync(Report& report, size_t index) {
    auto& result = report.results[index];
    co_await (waitAsync(report, index) && readAsync(output, result.output) &&
              readAsync(errors, result.errors));
}
