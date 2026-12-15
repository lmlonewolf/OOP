#include "Tariff.h"
#include <stdexcept>

const int C1 = 200, C2 = 50;
const int C3 = 100, C4 = 300, C5 = 70;

long long BasicTariff::price(int weight) const {
    int kg = weight / 1000 + (weight % 1000 != 0 ? 1 : 0);
    return C1 + kg * C2;
}

ExtraService::ExtraService(const Tariff& tariff, int cost)
    : tariff(tariff), cost(cost) {}

long long ExtraService::price(int weight) const {
    return tariff.price(weight) + cost;
}

long long deliveryPrice(int weight, const std::vector<std::string>& services) {
    bool fragile = false, express = false, packing = false;
    for (const std::string& service : services) {
        if (service == "fragile" && !fragile) fragile = true;
        else if (service == "express" && !express) express = true;
        else if (service == "packing" && !packing) packing = true;
        else throw std::invalid_argument("Услуга неизвестна или повторяется");
    }

    BasicTariff basic;
    const Tariff* tariff = &basic;
    ExtraService fragileCargo(*tariff, C3);
    if (fragile) tariff = &fragileCargo;
    ExtraService urgentDelivery(*tariff, C4);
    if (express) tariff = &urgentDelivery;
    ExtraService extraPacking(*tariff, C5);
    if (packing) tariff = &extraPacking;
    return tariff->price(weight);
}
