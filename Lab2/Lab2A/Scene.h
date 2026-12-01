#pragma once
#include <array>
#include <iosfwd>
#include <vector>

using Color = std::array<int, 3>;
struct Rectangle {
    int x, y, width, height;
    Color color;
    int priority;
};
struct Scene {
    int width, height;
    Color background;
    std::vector<Rectangle> rectangles;
};
struct Pixel {
    Color color;
    int priority;
    std::size_t owner; // 0 — фон, далее номера с единицы
};
class Image {
public:
    Image(const Scene& scene);
    const Pixel& at(int x, int y) const;
    void paintRow(int y, int left, int right, const Pixel& candidate);
    void save(std::ostream& out) const;

private:
    int width, height;
    std::vector<Pixel> pixels;
};
Scene readScene(std::istream& in);

