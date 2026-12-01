#pragma once
#include "Scene.h"
#include <memory>

class Renderer {
public:
    virtual ~Renderer() = default;
    Image render(const Scene& scene) const;
    static std::unique_ptr<Renderer> create(int mode, int threads);

protected:
    virtual void draw(const Scene& scene, Image& image) const = 0;
};
