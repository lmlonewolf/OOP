#pragma once
#include "Delivery.h"

class Csv {
private:
    std::string path;

public:
    Csv(const std::string& path);
    Data load() const;
    void save(const Data& data) const;
};
