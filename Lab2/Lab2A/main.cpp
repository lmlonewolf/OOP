#include "Console.h"
#include "Renderer.h"
#include "RunLog.h"
#include "Tests.h"
#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <optional>

namespace fs = std::filesystem;
using Coordinate = std::pair<int, int>;

static int number(const std::wstring& text) {
    size_t end;
    int value = std::stoi(text, &end);
    if (end != text.size()) {
        throw std::invalid_argument("Требуется целое число");
    }
    return value;
}

static void compose(RunLog& log, int mode, int threads, const fs::path& source,
                    const fs::path& target, std::optional<Coordinate> query) {
    auto start = std::chrono::steady_clock::now();
    if (mode < 1 || mode > 3 || threads < 1) {
        throw std::invalid_argument("Допустимы режимы 1–3 и положительное число потоков");
    }
    const char* modes[] = {"последовательный обход одним потоком",
                           "полосы без блокировок, каждый поток рисует только свои строки",
                           "распределение прямоугольников между потоками, один мьютекс на строку"};
    log.line(std::format("Режим {}: {}. Запрошено потоков: {}", mode, modes[mode - 1], threads));
    log.line("Файл сцены: " + pathText(source));
    std::ifstream input(source);
    if (!input) {
        throw std::runtime_error("Не удалось открыть файл сцены");
    }
    Scene scene = readScene(input);
    auto renderStart = std::chrono::steady_clock::now();
    Image image = Renderer::create(mode, threads)->render(scene);
    log.line(std::format(
        "Построение, мс: {:.3f}",
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - renderStart)
            .count()));
    if (query) {
        auto [x, y] = *query;
        if (x < 0 || y < 0 || x >= scene.width || y >= scene.height) {
            throw std::out_of_range(
                std::format("Пиксель ({}, {}) вне холста. Допустимо x: 0–{}, y: 0–{}", x, y,
                            scene.width - 1, scene.height - 1));
        }
        const Pixel& pixel = image.at(x, y);
        std::string owner = pixel.owner ? std::format("прямоугольник №{}, приоритет {}",
                                                      pixel.owner, pixel.priority)
                                        : "фон";
        log.line(std::format("Пиксель ({}, {}) — RGB: {} {} {} ({}).", x, y, pixel.color[0],
                             pixel.color[1], pixel.color[2], owner));
    }
    std::ofstream out(target);
    image.save(out);
    out.close();
    if (!out) {
        throw std::runtime_error("Ошибка записи PPM");
    }
    log.line("Сохранено: " + pathText(fs::absolute(target)));
    log.line(std::format("Всего, мс: {:.3f}", std::chrono::duration<double, std::milli>(
                                                  std::chrono::steady_clock::now() - start)
                                                  .count()));
}

static fs::path readPath(const std::string& prompt) {
    const std::string text = readText(prompt);
    return fs::path(std::u8string(text.begin(), text.end()));
}

static void manualMode(RunLog& log) {
    std::cout << "\nРежим построения\n"
              << "1. Последовательно, в одном потоке\n"
              << "2. По полосам изображения, без блокировок\n"
              << "3. По прямоугольникам, с мьютексом для каждой строки\n";
    int mode = readNumber("Выберите режим (1–3): ", 1, 3);
    int threads = readNumber("Число потоков: ", 1, INT_MAX);
    auto input = readPath("Файл сцены: ");
    auto output = readPath("Выходной PPM: ");
    std::optional<Coordinate> query;
    if (readNumber("Запросить цвет пикселя (1 — да, 0 — нет)? ", 0, 1)) {
        int x = readNumber("x: ", 0, INT_MAX);
        int y = readNumber("y: ", 0, INT_MAX);
        query = Coordinate{x, y};
    }
    compose(log, mode, threads, input, output, query);
}

int wmain(int argc, wchar_t** argv) try {
    auto demo = [&]() {
        withLog("composer-tests.log", "Готовый пример", [&](RunLog& log) {
            compose(log, 3, 2, fs::absolute(argv[0]).parent_path() / "scene.txt", "demo.ppm",
                    Coordinate{2, 1});
        });
    };
    if (argc == 1) {
        setupConsole();
        while (true) {
            std::cout
                << "\n1. Запустить тесты\n2. Ручное использование\n3. Готовый пример\n0. Выход\n";
            int choice = readNumber("Выбор режима: ", 0, 3);
            if (choice == 0) {
                return 0;
            }
            try {
                if (choice == 1) {
                    runTests();
                } else if (choice == 2) {
                    withLog("composer-tests.log", "Ручная работа", manualMode);
                } else {
                    demo();
                }
            } catch (const std::exception& error) {
                std::cerr << "Ошибка: " << error.what() << '\n';
            }
        }
    }
    if (argc == 2 && std::wstring(argv[1]) == L"--test") {
        runTests();
    } else if (argc == 2 && std::wstring(argv[1]) == L"--demo") {
        demo();
    } else if (argc == 5 || argc == 7) {
        std::optional<Coordinate> query;
        if (argc == 7) {
            query = Coordinate{number(argv[5]), number(argv[6])};
        }
        withLog("composer-tests.log", "Командная строка", [&](RunLog& log) {
            compose(log, number(argv[1]), number(argv[2]), argv[3], argv[4], query);
        });
    } else {
        throw std::runtime_error("composer режим потоки сцена файл.ppm [x y] | --demo | --test");
    }
    return 0;
} catch (const std::exception& error) {
    std::cerr << "Ошибка: " << error.what() << '\n';
    return 1;
}
