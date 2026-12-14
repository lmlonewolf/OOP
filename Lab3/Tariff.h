#pragma once
#include <string>
#include <vector>

class Tariff {
public:
    virtual long long price(int weight) const = 0;
    virtual ~Tariff() = default;
};

class BasicTariff : public Tariff {
public:
    long long price(int weight) const override;
};

class ExtraService : public Tariff {
private:
    const Tariff& tariff;
    int cost;

public:
    ExtraService(const Tariff& tariff, int cost);
    long long price(int weight) const override;
};

long long deliveryPrice(int weight, const std::vector<std::string>& services);
