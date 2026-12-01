#include "Tests.h"
#include "Renderer.h"
#include "TestLog.h"
#include <sstream>
#include <stdexcept>

static void checkScene(TestLog& log) {
    log.line(
        "Сцена 4 × 3: проверяем фон, обрезку по границам и выбор объекта при равном приоритете.");
    std::istringstream input("4 3 10 20 30 -1 0 3 2 255 0 0 -2 1 1 3 2 0 255 0 5 2 0 1 3 0 0 255 5 "
                             "8 8 2 2 255 255 255 99");
    Scene s = readScene(input);
    size_t owners[] = {1, 1, 3, 0, 1, 2, 3, 2, 0, 2, 3, 2};
    for (int mode : {1, 2, 3}) {
        for (int threads : {1, 2, 8}) {
            std::string scenario =
                "Режим " + std::to_string(mode) + ", задано потоков: " + std::to_string(threads);
            int matched = 0;
            Image image = Renderer::create(mode, threads)->render(s);
            for (int y = 0; y < 3; ++y) {
                for (int x = 0; x < 4; ++x) {
                    size_t id = owners[y * 4 + x];
                    Pixel p = image.at(x, y);
                    if (p.owner != id ||
                        p.color != (id ? s.rectangles[id - 1].color : s.background) ||
                        (id && p.priority != s.rectangles[id - 1].priority)) {
                        throw std::runtime_error(
                            std::format("{}: пиксель ({}, {}), ожидался объект {}, получен {} (RGB "
                                        "{}, {}, {}, приоритет {}).",
                                        scenario, x, y, id, p.owner, p.color[0], p.color[1],
                                        p.color[2], p.priority));
                    }
                    ++matched;
                }
            }
            log.check(matched == 12,
                      scenario +
                          ". Совпали цвет и владелец, у закрашенных пикселей также приоритет: " +
                          std::to_string(matched) + "/12.");
        }
    }
    std::istringstream bad("1 1 300 0 0");
    try {
        readScene(bad);
    } catch (const std::runtime_error& error) {
        log.check(true, std::string("Цвет RGB (300, 0, 0) отклонён. Сообщение: ") + error.what());
        return;
    }
    throw std::runtime_error("Принят неверный цвет");
}

void runTests() {
    TestLog log("composer-tests.log");
    try {
        checkScene(log);
        log.finish();
    } catch (const std::exception& error) {
        log.line(std::string("[ОШИБКА] ") + error.what());
        throw;
    }
}

