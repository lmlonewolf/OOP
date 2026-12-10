#include "Renderer.h"
#include <algorithm>
#include <functional>
#include <mutex>
#include <stdexcept>
#include <thread>

namespace {
struct Region {
    int left, right, top, bottom;

    Region(const Rectangle& r, int width, int firstRow, int endRow) :
        left(std::max(0, r.x)),
        right(static_cast<int>(std::min<long long>(width, static_cast<long long>(r.x) + r.width))),
        top(std::max(firstRow, r.y)),
        bottom(static_cast<int>(std::min<long long>(endRow, static_cast<long long>(r.y) + r.height)))
        {}
};

void drawBand(const Scene& scene, Image& image, int firstRow, int endRow) {
    for (size_t i = 0; i < scene.rectangles.size(); ++i) {
        const auto& rect = scene.rectangles[i];
        Region part(rect, scene.width, firstRow, endRow);
        const Pixel candidate{rect.color, rect.priority, i + 1};
        for (int y = part.top; y < part.bottom; ++y)
            image.paintRow(y, part.left, part.right, candidate);
    }
}

class SequentialRenderer final : public Renderer {
    void draw(const Scene& scene, Image& image) const override {
        drawBand(scene, image, 0, scene.height);
    }
};

class BandRenderer final : public Renderer {
public:
    BandRenderer(int threads) : threadCount(threads) {}

private:
    int threadCount;
    void draw(const Scene& scene, Image& image) const override {
        const int count = std::min(threadCount, scene.height);
        std::vector<std::jthread> workers;
        for (int i = 0; i < count; ++i) {
            int begin = static_cast<long long>(i) * scene.height / count;
            int end = static_cast<long long>(i + 1) * scene.height / count;
            workers.emplace_back(drawBand, std::cref(scene), std::ref(image), begin, end);
        }
    }
};


void drawRectanglesWithLocks(const Scene& scene, Image& image, std::vector<std::mutex>& locks,
                             size_t worker, size_t count) {
    for (size_t i = worker; i < scene.rectangles.size(); i += count) {
        const auto& rect = scene.rectangles[i];
        Region part(rect, scene.width, 0, scene.height);
        const Pixel candidate{rect.color, rect.priority, i + 1};
        for (int y = part.top; y < part.bottom; ++y) {
            std::lock_guard guard(locks[y]);
            image.paintRow(y, part.left, part.right, candidate);
        }
    }
}

class RowLockRenderer final : public Renderer {
public:
    RowLockRenderer(int threads) : threadCount(threads) {}

private:
    int threadCount;
    void draw(const Scene& scene, Image& image) const override {
        size_t count = std::min<size_t>(threadCount, scene.rectangles.size());
        std::vector<std::mutex> locks(scene.height);
        std::vector<std::jthread> workers;
        for (size_t worker = 0; worker < count; ++worker) {
            workers.emplace_back(drawRectanglesWithLocks, std::cref(scene), std::ref(image),
                                 std::ref(locks), worker, count);
        }
    }
};
} // namespace

Image Renderer::render(const Scene& scene) const {
    Image image(scene);
    draw(scene, image);
    return image;
}

std::unique_ptr<Renderer> Renderer::create(int mode, int threads) {
    if (threads < 1)
        throw std::invalid_argument("Число потоков должно быть положительным");
    switch (mode) {
    case 1:
        return std::make_unique<SequentialRenderer>();
    case 2:
        return std::make_unique<BandRenderer>(threads);
    case 3:
        return std::make_unique<RowLockRenderer>(threads);
    default:
        throw std::invalid_argument("Ошибочный режим построения");
    }
}
