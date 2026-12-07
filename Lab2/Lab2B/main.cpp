#include "Console.h"
#include "Dispatcher.h"
#include "RunLog.h"
#include "Tests.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>

namespace fs = std::filesystem;

static fs::path pathFromUtf8(const std::string& text) {
    return fs::path(std::u8string(text.begin(), text.end()));
}

static fs::path readPath(const std::string& prompt) {
    return pathFromUtf8(readText(prompt));
}

static int number(const std::wstring& s) {
    size_t used;
    int n = std::stoi(s, &used);
    if (used != s.size() || n < 0)
        throw std::invalid_argument("Требуется неотрицательное целое");
    return n;
}
static std::vector<Job> readJobs(const fs::path& path) {
    std::ifstream in(path);
    if (!in)
        throw std::runtime_error("Не удалось открыть список заданий");

    std::vector<Job> jobs;
    std::string line;
    while (std::getline(in, line)) {
        if (jobs.empty() && line.starts_with("\xEF\xBB\xBF"))
            line.erase(0, 3);
        if (line.empty())
            continue;
        Job job;
        size_t begin = 0;
        for (;;) {
            size_t end = line.find('\t', begin);
            job.push_back(pathFromUtf8(line.substr(begin, end - begin)).wstring());
            if (end == std::string::npos)
                break;
            begin = end + 1;
        }
        jobs.push_back(std::move(job));
    }
    if (in.bad())
        throw std::runtime_error("Ошибка чтения списка");
    return jobs;
}
static void runJobs(RunLog& log, const std::vector<Job>& jobs, int limit, bool asynchronous,
                    const fs::path& target) {
    std::string strategy =
        asynchronous ? "асинхронно: корутины Boost.Asio" : "синхронно: по одному процессу";
    log.line(std::format("Режим: {}. Лимит: {}, заданий: {}", strategy, asynchronous ? limit : 1,
                         jobs.size()));
    auto begin = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    auto start = std::chrono::steady_clock::now();
    auto report = Dispatcher::create(asynchronous, limit)->run(jobs);
    auto end = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    auto ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    std::ofstream out(target, std::ios::binary);
    out << "Режим: " << strategy << "\n";
    out << std::format("Начало (UTC): {:%F %T}\nКонец (UTC): {:%F %T}\n"
                       "Длительность, мс: {:.3f}\n", begin, end, ms);
    std::string order = "Порядок завершения:";
    for (auto i : report.completed)
        order += " " + std::to_string(i + 1);
    out << order << '\n';
    log.line(order);
    for (size_t i = 0; i < jobs.size(); ++i) {
        const auto& r = report.results[i];
        log.line(
            std::format("Задание {}: {}, stdout: {} байт, stderr: {} байт", i + 1,
                        r.failure.empty() ? std::format("код {}", r.code) : "ошибка: " + r.failure,
                        r.output.size(), r.errors.size()));
        out << "\nЗадание " << i + 1 << "\n";
        if (!r.failure.empty()) {
            out << "Ошибка: " << r.failure << '\n';
        } else {
            out << "Код: " << r.code << '\n';
        }
        out << "stdout (" << r.output.size() << ")\n"
            << r.output << "\nstderr (" << r.errors.size() << ")\n"
            << r.errors << "\n";
    }
    out.close();
    if (!out)
        throw std::runtime_error("Ошибка записи отчёта");
    log.line(std::format("Обработано заданий: {}, длительность: {:.3f} мс. Отчёт: {}", jobs.size(),
                         ms, pathText(fs::absolute(target))));
}
static void manualMode(RunLog& log) {
    std::cout << "\nРежим диспетчера\n"
              << "1. Синхронно, по одному процессу\n"
              << "2. Асинхронно, несколько процессов через Boost.Asio\n";
    int mode = readNumber("Выберите режим (1–2): ", 1, 2);
    int limit = mode == 2 ? readNumber("Лимит процессов: ", 1, INT_MAX) : 1;
    auto jobs = readJobs(readPath("Список заданий: "));
    auto target = readPath("Файл отчёта: ");
    runJobs(log, jobs, limit, mode == 2, target);
}

int wmain(int argc, wchar_t** argv) try {
    std::wstring mode = argc > 1 ? argv[1] : L"";
    if (mode == L"--child" && argc == 5) {
        std::this_thread::sleep_for(std::chrono::milliseconds(number(argv[2])));
        int n = number(argv[4]);
        std::cout << std::string(n, 'O');
        std::cerr << std::string(n, 'E');
        return number(argv[3]);
    }
    setupConsole();
    auto exe = fs::absolute(argv[0]).wstring();
    auto demoJobs = std::vector<Job>{{exe, L"--child", L"400", L"0", L"6"},
                                     {exe, L"--child", L"0", L"7", L"3"}};
    auto runDemo = [&] {
        withLog("dispatcher-tests.log", "Готовый пример",
                [&](RunLog& log) { runJobs(log, demoJobs, 2, true, L"demo-report.txt"); });
    };
    if (argc == 1) {
        while (true) {
            std::cout
                << "\n1. Запустить тесты\n2. Ручное использование\n3. Готовый пример\n0. Выход\n";
            int choice = readNumber("Выбор режима: ", 0, 3);
            if (choice == 0)
                return 0;
            try {
                if (choice == 1) {
                    runTests(exe);
                } else if (choice == 2) {
                    withLog("dispatcher-tests.log", "Ручная работа", manualMode);
                } else {
                    runDemo();
                }
            } catch (const std::exception& error) {
                std::cerr << "Ошибка: " << error.what() << '\n';
            }
        }
    }
    if (mode == L"--test" && argc == 2) {
        runTests(exe);
        return 0;
    }
    bool demo = mode == L"--demo" && argc == 2;
    if (!demo && ((mode != L"sync" && mode != L"async") || argc != 5)) {
        throw std::runtime_error(
            "dispatcher sync|async лимит задания.txt отчёт.txt | --demo | --test");
    }
    if (demo) {
        runDemo();
    } else {
        withLog("dispatcher-tests.log", "Командная строка", [&](RunLog& log) {
            runJobs(log, readJobs(argv[3]), number(argv[2]), mode == L"async", argv[4]);
        });
    }
    return 0;
} catch (const std::exception& error) {
    std::cerr << "Ошибка: " << error.what() << '\n';
    return 1;
}
