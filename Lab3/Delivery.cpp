#include "Delivery.h"
#include "Tariff.h"
#include <stdexcept>

void checkText(const std::string& text) {
    if (text.find_first_not_of(" \t\r\n") == std::string::npos ||
        text.find_first_of("\r\n") != std::string::npos)
        throw std::invalid_argument("Нужна непустая строка без переноса");
}

void checkParcel(int weight, int value) {
    if (weight <= 0 || value < 0)
        throw std::invalid_argument("Проверьте массу и объявленную стоимость");
}

Delivery::Delivery(const Data& data) : data(data) {}

const Data& Delivery::getData() const {
    return data;
}

Client Delivery::getClient(int id) const {
    for (const Client& client : data.clients)
        if (client.id == id) return client;
    throw std::out_of_range("Клиент не найден");
}

Client Delivery::addClient(const std::string& name) {
    checkText(name);
    Client client = {data.nextClient++, name};
    data.clients.push_back(client);
    return client;
}

void Delivery::editClient(int id, const std::string& name) {
    checkText(name);
    for (Client& client : data.clients) {
        if (client.id == id) {
            client.name = name;
            return;
        }
    }
    throw std::out_of_range("Клиент не найден");
}

void Delivery::removeClient(int id) {
    getClient(id);
    for (const Parcel& parcel : data.parcels)
        if (parcel.clientId == id)
            throw std::logic_error("У клиента есть посылки");
    for (auto it = data.clients.begin(); it != data.clients.end(); ++it) {
        if (it->id == id) {
            data.clients.erase(it);
            return;
        }
    }
}

Parcel Delivery::getParcel(int id) const {
    for (const Parcel& parcel : data.parcels)
        if (parcel.id == id) return parcel;
    throw std::out_of_range("Посылка не найдена");
}

Parcel Delivery::addParcel(int clientId, int weight, int value) {
    getClient(clientId);
    checkParcel(weight, value);
    Parcel parcel = {data.nextParcel++, clientId, weight, value};
    data.parcels.push_back(parcel);
    return parcel;
}

void Delivery::editParcel(int id, int clientId, int weight, int value) {
    Parcel old = getParcel(id);
    getClient(clientId);
    checkParcel(weight, value);
    for (const Order& order : data.orders)
        if (order.parcelId == id && (old.weight != weight || old.value != value))
            throw std::logic_error("После оформления нельзя менять массу и стоимость");

    for (Parcel& parcel : data.parcels)
        if (parcel.id == id) parcel = {id, clientId, weight, value};
}

void Delivery::removeParcel(int id) {
    getParcel(id);
    for (const Order& order : data.orders)
        if (order.parcelId == id)
            throw std::logic_error("На посылку есть заказ");
    for (auto it = data.parcels.begin(); it != data.parcels.end(); ++it) {
        if (it->id == id) {
            data.parcels.erase(it);
            return;
        }
    }
}

Order Delivery::getOrder(int id) const {
    for (const Order& order : data.orders)
        if (order.id == id) return order;
    throw std::out_of_range("Заказ не найден");
}

long long Delivery::calculate(int parcelId, const std::vector<std::string>& services) const {
    return deliveryPrice(getParcel(parcelId).weight, services);
}

Order Delivery::addOrder(int parcelId, const std::string& address,
    const std::vector<std::string>& services) {
    checkText(address);
    long long price = calculate(parcelId, services);
    for (const Order& order : data.orders)
        if (order.parcelId == parcelId && !order.cancelled)
            throw std::logic_error("Заказ уже оформлен");

    Order order = {data.nextOrder++, parcelId, address, price, false, services};
    data.orders.push_back(order);
    return order;
}

void Delivery::cancelOrder(int id) {
    for (Order& order : data.orders) {
        if (order.id == id) {
            if (order.cancelled) throw std::logic_error("Заказ уже отменён");
            order.cancelled = true;
            return;
        }
    }
    throw std::out_of_range("Заказ не найден");
}
