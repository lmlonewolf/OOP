#pragma once

#include <chrono>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

class RunLog {
public:
    RunLog(const char* filename, const char* scenario) : file(filename, std::ios::app) {
        if (!file) {
            throw std::runtime_error(std::string("Не удалось открыть журнал ") + filename);
        }
        auto path = std::filesystem::absolute(filename).u8string();
        line("\nЖурнал: " + std::string(path.begin(), path.end()));
        line(std::format(
            "{} | Начало (UTC): {:%F %T}", scenario,
            std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now())));
    }

    void line(const std::string& text) {
        std::cout << text << '\n';
        file << text << std::endl;
        if (!file) {
            throw std::runtime_error("Ошибка записи журнала");
        }
    }

private:
    std::ofstream file;
};

inline std::string pathText(const std::filesystem::path& path) {
    auto utf = path.u8string();
    return {utf.begin(), utf.end()};
}

template <class Action> void withLog(const char* filename, const char* scenario, Action action) {
    RunLog log(filename, scenario);
    try {
        action(log);
    } catch (const std::exception& error) {
        log.line(std::string("[ОШИБКА] ") + error.what());
        throw;
    }
}
