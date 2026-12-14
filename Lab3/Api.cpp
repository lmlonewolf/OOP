#include "Api.h"

#include <boost/json/src.hpp>

namespace json = boost::json;

Response answer(int code, const json::value& body) {
    Response response;
    response.result(code);
    response.set(http::field::content_type, "application/json; charset=utf-8");
    response.keep_alive(false);
    response.body() = json::serialize(body);
    response.prepare_payload();
    return response;
}

json::object toJson(const Client& c) {
    return {{"id", c.id}, {"name", c.name}};
}

json::object toJson(const Parcel& p) {
    return {{"id", p.id}, {"clientId", p.clientId}, {"weight", p.weight}, {"value", p.value}};
}

json::object toJson(const Order& o) {
    json::array services;
    for (const std::string& service : o.services) services.emplace_back(service);
    return {{"id", o.id}, {"parcelId", o.parcelId}, {"address", o.address},
        {"price", o.price}, {"status", o.cancelled ? "Отменён" : "Оформлен"},
        {"services", services}};
}

int number(const json::object& body, const std::string& key) {
    auto field = body.if_contains(key);
    if (!field || !field->is_int64() || field->as_int64() < 0 ||
        field->as_int64() > 2147483647 || (key != "value" && field->as_int64() == 0))
        throw std::invalid_argument("Неверное поле " + key);
    return static_cast<int>(field->as_int64());
}

std::string readText(const json::object& body, const std::string& key) {
    auto field = body.if_contains(key);
    if (!field || !field->is_string()) throw std::invalid_argument("Неверное поле " + key);
    const auto& text = field->as_string();
    return std::string(text.data(), text.size());
}

std::vector<std::string> readServices(const json::object& body) {
    std::vector<std::string> services;
    auto field = body.if_contains("services");
    if (!field) return services;
    if (!field->is_array()) throw std::invalid_argument("Нужен массив услуг");
    for (const auto& item : field->as_array()) {
        if (!item.is_string()) throw std::invalid_argument("Неверная услуга");
        services.emplace_back(item.as_string().data(), item.as_string().size());
    }
    return services;
}

Response route(const Request& request, Delivery& delivery) {
    std::string method(request.method_string());
    std::string path(request.target());
    json::object body;
    if (!request.body().empty()) {
        boost::system::error_code error;
        auto value = json::parse(request.body(), error);
        if (error || !value.is_object()) throw std::invalid_argument("Неверный JSON");
        body = value.as_object();
    }

    if (path == "/price" && method == "POST")
        return answer(200, {{"price", delivery.calculate(number(body, "parcelId"), readServices(body))}});

    int id = 0;
    auto slash = path.find('/', 1);
    if (slash != std::string::npos) {
        std::string part = path.substr(slash + 1);
        path = path.substr(0, slash);
        if (part.empty() || part.size() > 10 || part.find_first_not_of("0123456789") != std::string::npos ||
            std::stoll(part) > 2147483647 || std::stoi(part) == 0)
            throw std::invalid_argument("Неверный id");
        id = std::stoi(part);
    }

    json::array list;
    const Data& data = delivery.getData();
    if (path == "/clients") {
        if (method == "GET") {
            if (id) return answer(200, toJson(delivery.getClient(id)));
            for (const Client& c : data.clients) list.push_back(toJson(c));
            return answer(200, list);
        }
        if (!id && method == "POST")
            return answer(201, toJson(delivery.addClient(readText(body, "name"))));
        if (id && method == "PUT") {
            delivery.editClient(id, readText(body, "name"));
            return answer(200, toJson(delivery.getClient(id)));
        }
        if (id && method == "DELETE") {
            delivery.removeClient(id);
            return answer(200, {{"deleted", id}});
        }
    }
    else if (path == "/parcels") {
        if (method == "GET") {
            if (id) return answer(200, toJson(delivery.getParcel(id)));
            for (const Parcel& p : data.parcels) list.push_back(toJson(p));
            return answer(200, list);
        }
        if ((!id && method == "POST") || (id && method == "PUT")) {
            int client = number(body, "clientId");
            int weight = number(body, "weight");
            int value = number(body, "value");
            if (!id) return answer(201, toJson(delivery.addParcel(client, weight, value)));
            delivery.editParcel(id, client, weight, value);
            return answer(200, toJson(delivery.getParcel(id)));
        }
        if (id && method == "DELETE") {
            delivery.removeParcel(id);
            return answer(200, {{"deleted", id}});
        }
    }
    else if (path == "/orders") {
        if (method == "GET") {
            if (id) return answer(200, toJson(delivery.getOrder(id)));
            for (const Order& o : data.orders) list.push_back(toJson(o));
            return answer(200, list);
        }
        if (!id && method == "POST")
            return answer(201, toJson(delivery.addOrder(number(body, "parcelId"),
                readText(body, "address"), readServices(body))));
        if (id && method == "PATCH") {
            if (readText(body, "status") != "Отменён")
                throw std::invalid_argument("Разрешена только отмена");
            delivery.cancelOrder(id);
            return answer(200, toJson(delivery.getOrder(id)));
        }
    }
    else if (path != "/price") return answer(404, {{"error", "Путь не найден"}});
    return answer(405, {{"error", "Метод не поддерживается"}});
}

Response handle(const Request& request, Delivery& delivery, const Csv& file) {
    try {
        if (request.method() == http::verb::get || request.target() == "/price")
            return route(request, delivery);
        Delivery copy = delivery;
        Response result = route(request, copy);
        if (result.result_int() < 300) {
            file.save(copy.getData());
            delivery = copy;
        }
        return result;
    }
    catch (const std::invalid_argument& e) { return answer(400, {{"error", e.what()}}); }
    catch (const std::out_of_range& e) { return answer(404, {{"error", e.what()}}); }
    catch (const std::logic_error& e) { return answer(409, {{"error", e.what()}}); }
    catch (const std::exception& e) { return answer(500, {{"error", e.what()}}); }
}
