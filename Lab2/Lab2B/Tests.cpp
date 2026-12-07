#include "Tests.h"
#include "Dispatcher.h"
#include "TestLog.h"
#include <algorithm>

static void checkProcesses(TestLog& log, const std::wstring& exe) {
    std::vector<Job> jobs = {{exe, L"--child", L"400", L"0", L"100000"},
                             {exe, L"--child", L"0", L"7", L"3"},
                             {L"?:\\missing.exe"},
                             {exe, L"--child", L"0", L"0", L"0"}};
    for (bool async : {false, true}) {
        log.line(async ? "Асинхронный запуск, лимит 2 процесса."
                       : "Синхронный запуск, по одному процессу.");
        const Report report = Dispatcher::create(async, 2)->run(jobs);
        const auto& results = report.results;
        log.check(results[0].failure.empty() && results[0].code == 0,
                  "Задание 1: запуск успешен, код " + std::to_string(results[0].code));
        log.check(results[0].output == std::string(100000, 'O'),
                  "stdout: ожидалось 100000 букв O, получено байт: " +
                      std::to_string(results[0].output.size()));
        log.check(results[0].errors == std::string(100000, 'E'),
                  "stderr: ожидалось 100000 букв E, получено байт: " +
                      std::to_string(results[0].errors.size()));
        log.check(results[1].code == 7 && results[1].failure.empty(),
                  "Задание 2: ожидался код 7, получен " + std::to_string(results[1].code));
        log.check(results[1].output == "OOO" && results[1].errors == "EEE",
                  "Задание 2: stdout = [" + results[1].output + "], stderr = [" +
                      results[1].errors + "]");
        log.check(!results[2].failure.empty(),
                  "Задание 3: отсутствующий EXE вызвал ошибку запуска");
        log.check(results[3].failure.empty() && results[3].code == 0 && results[3].output.empty() &&
                      results[3].errors.empty(),
                  "Задание 4 после ошибки запуска: ожидались код 0 и пустые каналы. Код " +
                      std::to_string(results[3].code) +
                      ", stdout/stderr (байт): " + std::to_string(results[3].output.size()) + "/" +
                      std::to_string(results[3].errors.size()));
        auto completed = report.completed;
        std::string order;
        for (size_t id : completed)
            order += " " + std::to_string(id + 1);
        if (async)
            std::sort(completed.begin(), completed.end());
        log.check(completed == std::vector<size_t>{0, 1, 3},
                  "Журнал завершений (номера заданий):" + order);
    }
    const Report empty = Dispatcher::create(true, 1)->run({});
    log.check(empty.results.empty() && empty.completed.empty(),
              "Пустая очередь: результатов " + std::to_string(empty.results.size()) +
                  ", завершений " + std::to_string(empty.completed.size()));
}

void runTests(const std::wstring& exe) {
    TestLog log("dispatcher-tests.log");
    try {
        checkProcesses(log, exe);
        log.finish();
    } catch (const std::exception& error) {
        log.line(std::string("[ОШИБКА] ") + error.what());
        throw;
    }
}

