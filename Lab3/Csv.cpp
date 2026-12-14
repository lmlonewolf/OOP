#include "Csv.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cstdio>

Csv::Csv(const std::string& path) : path(path) {}

std::string quote(const std::string& text) {
    std::string result = "\"";
    for (char c : text) {
        if (c == '"') result += c;
        result += c;
    }
    return result + "\"";
}

void Csv::save(const Data& data) const {
    std::string temp = path + ".tmp";
    std::ofstream out(temp);
    out << "next;" << data.nextClient << ";" << data.nextParcel << ";"
        << data.nextOrder << ";0;;\"\"\n";
    for (const Client& c : data.clients)
        out << "client;" << c.id << ";0;0;0;;" << quote(c.name) << "\n";
    for (const Parcel& p : data.parcels)
        out << "parcel;" << p.id << ";" << p.clientId << ";" << p.weight
            << ";" << p.value << ";;\"\"\n";
    for (const Order& o : data.orders) {
        out << "order;" << o.id << ";" << o.parcelId << ";" << o.price
            << ";" << o.cancelled << ";";
        for (const std::string& service : o.services) out << service << " ";
        out << ";" << quote(o.address) << "\n";
    }
    out.close();
    if (!out) throw std::runtime_error("Ошибка записи CSV");

    std::string backup = path + ".bak";
    std::remove(backup.c_str());
    bool previous = std::rename(path.c_str(), backup.c_str()) == 0;
    if (std::rename(temp.c_str(), path.c_str()) != 0) {
        if (previous) std::rename(backup.c_str(), path.c_str());
        throw std::runtime_error("Не удалось заменить CSV");
    }
    if (previous) std::remove(backup.c_str());
}

Data Csv::load() const {
    Data data;
    std::ifstream in(path);
    if (!in) {
        if (errno != ENOENT) throw std::runtime_error("Ошибка открытия CSV");
        if (std::rename((path + ".bak").c_str(), path.c_str()) == 0)
            in.open(path);
        if (!in && errno == ENOENT) return data;
        if (!in) throw std::runtime_error("Ошибка открытия CSV");
    }
    std::string line;
    std::runtime_error error("Неверный формат CSV");
    bool first = true;
    while (std::getline(in, line)) {
        std::istringstream row(line);
        std::string type, services, text;
        int id, ref, b;
        long long a;
        char s1, s2, s3, s4;
        std::getline(row, type, ';');
        if (!(row >> id >> s1 >> ref >> s2 >> a >> s3 >> b >> s4) ||
            s1 != ';' || s2 != ';' || s3 != ';' || s4 != ';') throw error;
        std::getline(row, services, ';');
        if (row.get() != '"') throw error;
        char c;
        while (row.get(c)) {
            if (c == '"') {
                if (row.peek() == -1) break;
                if (row.get() != '"') throw error;
            }
            text += c;
        }
        if (row.fail()) throw error;
        if (first) {
            if (type != "next") throw error;
            data.nextClient = id;
            data.nextParcel = ref;
            data.nextOrder = static_cast<int>(a);
            first = false;
        }
        else if (type == "client") data.clients.push_back({id, text});
        else if (type == "parcel") data.parcels.push_back({id, ref, static_cast<int>(a), b});
        else if (type == "order") {
            Order order = {id, ref, text, a, b != 0, {}};
            std::istringstream list(services);
            std::string service;
            while (list >> service) order.services.push_back(service);
            data.orders.push_back(order);
        }
        else throw error;
    }
    if (first || in.bad()) throw error;
    return data;
}

