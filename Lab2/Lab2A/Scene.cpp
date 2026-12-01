#include "Scene.h"
#include <algorithm>
#include <istream>
#include <limits>
#include <mutex>
#include <ostream>
#include <stdexcept>
#include <thread>

static Color readColor(std::istream& in) {
    Color color{};
    for (int& channel : color) {
        if (!(in >> channel) || channel < 0 || channel > 255) {
            throw std::runtime_error("Ошибочное значение RGB");
        }
    }
    return color;
}

Scene readScene(std::istream& in) {
    Scene scene{};
    if (!(in >> scene.width >> scene.height) || scene.width < 1 || scene.height < 1) {
        throw std::runtime_error("Ошибочный размер изображения");
    }
    scene.background = readColor(in);
    while ((in >> std::ws).peek() != EOF) {
        Rectangle r{};
        if (!(in >> r.x >> r.y >> r.width >> r.height) || r.width < 1 || r.height < 1) {
            throw std::runtime_error("Ошибочные размеры прямоугольника");
        }
        r.color = readColor(in);
        if (!(in >> r.priority)) {
            throw std::runtime_error("Требуется приоритет");
        }
        scene.rectangles.push_back(r);
    }
    return scene;
}

Image::Image(const Scene& s) : width(s.width), height(s.height) {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("Размеры холста должны быть положительными");
    }
    if (pixels.max_size() / width < static_cast<size_t>(height)) {
        throw std::length_error("Слишком большое изображение");
    }
    pixels.assign(static_cast<size_t>(width) * height, {s.background, 0, 0});
}
const Pixel& Image::at(int x, int y) const {
    if (x < 0 || x >= width || y < 0 || y >= height) {
        throw std::out_of_range("Пиксель за границами");
    }
    return pixels[static_cast<size_t>(y) * width + x];
}
void Image::save(std::ostream& out) const {
    out << "P3\n" << width << ' ' << height << "\n255\n";
    for (const Pixel& p : pixels) {
        out << p.color[0] << ' ' << p.color[1] << ' ' << p.color[2] << '\n';
    }
    if (!out) {
        throw std::runtime_error("Ошибка записи PPM");
    }
}

// Участок уже отсечён по границам холста стратегией отрисовки.
void Image::paintRow(int y, int left, int right, const Pixel& candidate) {
    auto offset = static_cast<size_t>(y) * width;
    for (int x = left; x < right; ++x) {
        Pixel& current = pixels[offset + x];
        if (!current.owner || candidate.priority > current.priority ||
            (candidate.priority == current.priority && candidate.owner > current.owner)) {
            current = candidate;
        }
    }
}
