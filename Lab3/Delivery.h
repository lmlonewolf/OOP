#pragma once

#include <vector>
#include <string>

struct Client {
    int id;
    std::string name;
};

struct Parcel {
    int id, clientId;
    int weight, value;
};

struct Order {
    int id, parcelId;
    std::string address;
    long long price;
    bool cancelled;
    std::vector<std::string> services;
};

struct Data {
    int nextClient = 1, nextParcel = 1, nextOrder = 1;
    std::vector<Client> clients;
    std::vector<Parcel> parcels;
    std::vector<Order> orders;
};

class Delivery {
private:
    Data data;

public:
    Delivery() = default;
    Delivery(const Data& data);

    const Data& getData() const;

    Client getClient(int id) const;
    Client addClient(const std::string& name);
    void editClient(int id, const std::string& name);
    void removeClient(int id);

    Parcel getParcel(int id) const;
    Parcel addParcel(int clientId, int weight, int value);
    void editParcel(int id, int clientId, int weight, int value);
    void removeParcel(int id);

    Order getOrder(int id) const;
    long long calculate(int parcelId, const std::vector<std::string>& services) const;
    Order addOrder(int parcelId, const std::string& address,
        const std::vector<std::string>& services);
    void cancelOrder(int id);
};
