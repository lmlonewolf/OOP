#pragma once
#include "Dispatcher.h"
#include <boost/asio.hpp>
namespace asio = boost::asio;

class ChildProcess {
public:
    ChildProcess(asio::io_context& io, const Job& job);
    void collect(Report& report, size_t index);
    asio::awaitable<void> collectAsync(Report& report, size_t index);

private:
    asio::readable_pipe output, errors;
    asio::windows::object_handle handle;
    unsigned long exitCode();
    asio::awaitable<void> waitAsync(Report& report, size_t index);
};
