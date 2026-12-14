#include "Tests.h"
#include "Delivery.h"
#include <iostream>
#include <stdexcept>

void require(bool condition, const std::string& name) {
    if (!condition) throw std::runtime_error("Тест не пройден: " + name);
    std::cout << "[OK] " << name << "\n";
}

void testPrice() {
    Delivery delivery;
    int client = delivery.addClient("Иван").id;
    int id = delivery.addParcel(client, 1000, 0).id;
    require(delivery.calculate(id, {}) == 250, "Ровно килограмм");
    delivery.editParcel(id, client, 1001, 100);
    require(delivery.calculate(id, {}) == 300, "Начат второй килограмм");
    require(delivery.calculate(id, {"fragile", "express", "packing"}) == 770, "Все услуги");

    bool rejected = false;
    try { delivery.calculate(id, {"packing", "packing"}); }
    catch (const std::invalid_argument&) { rejected = true; }
    require(rejected, "Повтор услуги запрещён");
}

void testOrders() {
    Delivery delivery;
    int client = delivery.addClient("Анна").id;
    int parcel = delivery.addParcel(client, 1200, 500).id;
    Order first = delivery.addOrder(parcel, "Москва", {"express"});
    require(first.price == 600, "Цена при оформлении");

    bool rejected = false;
    try { delivery.addOrder(parcel, "Тула", {}); }
    catch (const std::logic_error&) { rejected = true; }
    require(rejected, "Второй активный заказ запрещён");

    delivery.cancelOrder(first.id);
    rejected = false;
    try { delivery.cancelOrder(first.id); }
    catch (const std::logic_error&) { rejected = true; }
    require(rejected, "Повторная отмена запрещена");

    rejected = false;
    try { delivery.editParcel(parcel, client, 1201, 500); }
    catch (const std::logic_error&) { rejected = true; }
    require(rejected, "Масса зафиксирована даже после отмены");

    Order second = delivery.addOrder(parcel, "Тула", {});
    Order saved = delivery.getOrder(first.id);
    require(second.id != first.id && second.price == 300 && !second.cancelled,
        "Новый заказ без услуг");
    require(saved.cancelled && saved.price == 600 && saved.services == first.services,
        "Старый заказ сохранён");
}

void testLinks() {
    Delivery delivery;
    int client = delivery.addClient("Пётр").id;
    int parcel = delivery.addParcel(client, 1, 0).id;
    bool rejected = false;
    try { delivery.removeClient(client); }
    catch (const std::logic_error&) { rejected = true; }
    require(rejected, "Удаление клиента с посылкой запрещено");
    delivery.removeParcel(parcel);
    delivery.removeClient(client);
    require(delivery.getData().clients.empty() && delivery.getData().parcels.empty(),
        "Удаление в правильном порядке");
}

void runTests() {
    testPrice();
    testOrders();
    testLinks();
}
