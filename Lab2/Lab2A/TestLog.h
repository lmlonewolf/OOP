#pragma once
#include "RunLog.h"

class TestLog : public RunLog {
public:
    explicit TestLog(const char* filename) : RunLog(filename, "Тесты") {}

    void check(bool passed, const std::string& description) {
        if (!passed) {
            throw std::runtime_error(description);
        }
        ++count;
        line("[OK] " + description);
    }

    void finish() { line("Итог: все проверки пройдены (" + std::to_string(count) + ")."); }

private:
    int count = 0;
};
