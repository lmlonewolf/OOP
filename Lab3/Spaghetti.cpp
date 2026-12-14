#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <boost/json/src.hpp>
#include <windows.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdio>
#include <stdexcept>
#include <vector>
#include <string>

using namespace std;
using boost::asio::ip::tcp;
namespace json = boost::json;
namespace http = boost::beast::http;
using Response = http::response<http::string_body>;
using Request = http::request<http::string_body>;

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

Data data1, old;
string path = "spaghetti.csv";
bool testing = false;
int id, i, j, k, backTo, code1, weight, value1, clientId, parcelId;
long long sum;
bool f, e, p;
string url, method, name1, address, part;
vector<string> services;
json::object body;
json::array list1;
json::value result1;

std::string quote(const std::string& text) {
    std::string result = "\"";
    for (char c : text) {
        if (c == '"') result += c;
        result += c;
    }
    return result + "\"";
}

Data load() {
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


Response answer(int code, const json::value& body) {
    cout << "HTTP " << code << endl;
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



void checkText(const std::string& text) {
    if (text.find_first_not_of(" \t\r\n") == std::string::npos ||
        text.find_first_of("\r\n") != std::string::npos)
        throw std::invalid_argument("Нужна непустая строка без переноса");
}


Response processRequest(const Request& request) {
    cout << request.method_string() << " " << request.target() << endl;
    old = data1;
    try {
        goto L50;

L10:
        cout << "L10 -> ";
        if (i == (int)data1.clients.size()) goto L404C;
        if (data1.clients[i].id != clientId) { ++i; goto L10; }
        if (backTo == 1) goto L80;
        if (backTo == 2) goto L220;
        if (backTo == 3) goto L130;
        goto L330;

L20:
        cout << "L20 -> ";
        if (method == "GET") goto L310;
        if (method == "POST" && !id) goto L180;
        if (method != "PATCH" || !id) goto L405;
        if (readText(body, "status") != "Отменён")
            throw invalid_argument("Разрешена только отмена");
        j = 0;
        goto L240;

L30:
        cout << "L30 -> ";
        if (j == (int)data1.parcels.size()) goto L404P;
        if (data1.parcels[j].id != parcelId) { j++; goto L30; }
        if (backTo == 4) goto L290;
        if (backTo == 5) goto L160;
        if (backTo == 6) goto L350;
        weight = data1.parcels[j].weight;
        sum = 200 + (weight + 999LL) / 1000 * 50;
        f = e = p = false;
        k = 0;
        goto L200;

L40:
        cout << "L40 -> ";
        if (k == (int)data1.orders.size()) goto L260;
        if (data1.orders[k].parcelId == parcelId && !data1.orders[k].cancelled)
            throw logic_error("Заказ уже оформлен");
        k++;
        goto L40;

L50:
        cout << "L50 -> ";
        url = string(request.target());
        method = string(request.method_string());
        body.clear();
        list1.clear();
        id = i = j = k = backTo = 0;
        code1 = 200;
        if (request.body().empty()) goto L90;
        {
            boost::system::error_code err;
            auto v = json::parse(request.body(), err);
            if (err || !v.is_object()) throw invalid_argument("Неверный JSON");
            body = v.as_object();
        }
        goto L90;

L60:
        cout << "L60 -> ";
        if (method == "POST" && !id) {
            name1 = readText(body, "name");
            checkText(name1);
            data1.clients.push_back({data1.nextClient++, name1});
            result1 = toJson(data1.clients.back());
            code1 = 201;
            goto L400;
        }
        if (!id && method == "GET") goto L320;
        if (!id) goto L405;
        clientId = id;
        if (method == "GET") backTo = 1;
        else if (method == "PUT") backTo = 2;
        else if (method == "DELETE") backTo = 3;
        else goto L405;
        goto L10;

L70:
        cout << "L70 -> ";
        if (k == (int)data1.orders.size()) goto L360;
        if (data1.orders[k].parcelId == parcelId) {
            if (backTo == 5) throw logic_error("На посылку есть заказ");
            if (weight != data1.parcels[j].weight || value1 != data1.parcels[j].value)
                throw logic_error("После оформления нельзя менять массу и стоимость");
        }
        ++k;
        goto L70;

L80:
        cout << "L80 -> ";
        result1 = toJson(data1.clients[i]);
        if (method == "PUT") goto L400;
        goto L500;

L90:
        cout << "L90 -> ";
        if (url == "/price" && method == "POST") goto L100;
        {
            auto pos = url.find('/', 1);
            if (pos != string::npos) {
                part = url.substr(pos + 1);
                url = url.substr(0, pos);
                if (part.empty() || part.size() > 10 || part.find_first_not_of("0123456789") != string::npos ||
                    stoll(part) > 2147483647 || stoi(part) == 0) throw invalid_argument("Неверный id");
                id = stoi(part);
            }
        }
        if (url == "/orders") goto L20;
        if (url == "/clients") goto L60;
        if (url == "/parcels") goto L150;
        if (url == "/price") goto L405;
        return answer(404, {{"error", "Путь не найден"}});

L100:
        cout << "L100 -> ";
        parcelId = number(body, "parcelId");
        services = readServices(body);
        backTo = 7;
        goto L30;

L110:
        cout << "L110 -> ";
        if (f) sum += 100;
        if (e) sum += 300;
        if (p) sum += 70;
        if (url == "/price") {
            result1 = json::object{{"price", sum}};
            goto L500;
        }
        k = 0;
        goto L40;

L130:
        cout << "L130 -> ";
        if (j == (int)data1.parcels.size()) {
            data1.clients.erase(data1.clients.begin() + i);
            goto L270;
        }
        if (data1.parcels[j++].clientId == id)
            throw logic_error("У клиента есть посылки");
        goto L130;

L150:
        cout << "L150 -> ";
        if (!id && method == "GET") goto L340;
        parcelId = id;
        if (method == "GET") { backTo = 4; goto L30; }
        if (method == "DELETE" && id) { backTo = 5; goto L30; }
        if ((!id && method == "POST") || (id && method == "PUT")) {
            clientId = number(body, "clientId");
            weight = number(body, "weight");
            value1 = number(body, "value");
            backTo = 8;
            goto L10;
        }
        goto L405;

L160:
        cout << "L160 -> ";
        k = 0;
        goto L70;

L180:
        cout << "L180 -> ";
        address = readText(body, "address");
        checkText(address);
        goto L100;

L200:
        cout << "L200 -> ";
        if (k == (int)services.size()) goto L110;
        if (services[k] == "fragile" && !f) f = true;
        else if (services[k] == "express" && !e) e = true;
        else if (services[k] == "packing" && !p) p = true;
        else throw invalid_argument("Услуга неизвестна или повторяется");
        ++k;
        goto L200;

L220:
        cout << "L220 -> ";
        name1 = readText(body, "name");
        checkText(name1);
        data1.clients[i].name = name1;
        goto L80;

L240:
        cout << "L240 -> ";
        if (j == (int)data1.orders.size()) throw out_of_range("Заказ не найден");
        if (data1.orders[j].id != id) { j++; goto L240; }
        if (method == "GET") goto L250;
        if (data1.orders[j].cancelled) throw logic_error("Заказ уже отменён");
        data1.orders[j].cancelled = true;
L250:
        cout << "L250 -> ";
        result1 = toJson(data1.orders[j]);
        if (method == "GET") goto L500;
        goto L400;

L260:
        cout << "L260 -> ";
        data1.orders.push_back({data1.nextOrder++, parcelId, address, sum, false, services});
        j = (int)data1.orders.size() - 1;
        code1 = 201;
        goto L250;

L270:
        cout << "L270 -> ";
        result1 = json::object{{"deleted", id}};
        goto L400;

L290:
        cout << "L290 -> ";
        result1 = toJson(data1.parcels[j]);
        if (method == "GET") goto L500;
        goto L400;

L310:
        cout << "L310 -> ";
        if (id) goto L240;
        if (i == (int)data1.orders.size()) goto L370;
        list1.push_back(toJson(data1.orders[i++]));
        goto L310;

L320:
        cout << "L320 -> ";
        if (i == (int)data1.clients.size()) goto L370;
        list1.push_back(toJson(data1.clients[i++]));
        goto L320;

L330:
        cout << "L330 -> ";
        if (id) { backTo = 6; goto L30; }
        data1.parcels.push_back({data1.nextParcel++, clientId, weight, value1});
        j = (int)data1.parcels.size() - 1;
        code1 = 201;
        goto L290;

L340:
        cout << "L340 -> ";
        if (i == (int)data1.parcels.size()) goto L370;
        list1.push_back(toJson(data1.parcels[i++]));
        goto L340;

L350:
        cout << "L350 -> ";
        goto L160;

L360:
        cout << "L360 -> ";
        if (backTo == 5) {
            data1.parcels.erase(data1.parcels.begin() + j);
            goto L270;
        }
        data1.parcels[j] = {id, clientId, weight, value1};
        goto L290;

L370:
        cout << "L370 -> ";
        result1 = list1;
        goto L500;

L404C:
        cout << "L404C -> ";
        throw out_of_range("Клиент не найден");
L405:
        cout << "L405 -> ";
        return answer(405, {{"error", "Метод не поддерживается"}});
L404P:
        cout << "L404P -> ";
        throw out_of_range("Посылка не найдена");

L400:
        cout << "L400 -> ";
        if (testing) goto L500;
        {
            std::string temp = path + ".tmp";
            std::ofstream out(temp);
            out << "next;" << data1.nextClient << ";" << data1.nextParcel << ";"
                << data1.nextOrder << ";0;;\"\"\n";
            for (const Client& c : data1.clients)
                out << "client;" << c.id << ";0;0;0;;" << quote(c.name) << "\n";
            for (const Parcel& p : data1.parcels)
                out << "parcel;" << p.id << ";" << p.clientId << ";" << p.weight
                    << ";" << p.value << ";;\"\"\n";
            for (const Order& o : data1.orders) {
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
L500:
        cout << "L500 -> ";
        return answer(code1, result1);
    }
    catch (const invalid_argument& ex) { data1 = old; return answer(400, {{"error", ex.what()}}); }
    catch (const out_of_range& ex) { data1 = old; return answer(404, {{"error", ex.what()}}); }
    catch (const logic_error& ex) { data1 = old; return answer(409, {{"error", ex.what()}}); }
    catch (const exception& ex) { data1 = old; return answer(500, {{"error", ex.what()}}); }
}

void check(string m, string u, json::object b, int expected, int price = -1) {
    Request r;
    r.method_string(m);
    r.target(u);
    r.body() = json::serialize(b);
    auto a = processRequest(r);
    if (a.result_int() != expected || (price >= 0 && json::parse(a.body()).at("price").as_int64() != price))
        throw runtime_error(m + " " + u + " " + a.body());
    cout << "[OK] " << m << " " << u << " " << a.result_int() << " " << a.body() << endl;
}

void runTests() {
    testing = true;
    check("POST","/clients",{{"name","Иван"}},201);
    check("POST","/parcels",{{"clientId",1},{"weight",1000},{"value",0}},201);
    check("POST","/price",{{"parcelId",1}},200,250);
    check("PUT","/parcels/1",{{"clientId",1},{"weight",1200},{"value",0}},200);
    check("POST","/price",{{"parcelId",1},{"services",json::array{"fragile","packing"}}},200,470);
    check("POST","/price",{{"parcelId",1},{"services",json::array{"express","express"}}},400);
    check("DELETE","/clients/1",{},409);
    json::object order{{"parcelId",1},{"address","Москва"},{"services",json::array{"fragile","express","packing"}}};
    check("POST","/orders",order,201,770);
    check("POST","/orders",order,409);
    check("PATCH","/orders/1",{{"status","Отменён"}},200);
    check("PATCH","/orders/1",{{"status","Отменён"}},409);
    check("PUT","/parcels/1",{{"clientId",1},{"weight",1201},{"value",0}},409);
    check("DELETE","/parcels/1",{},409);
    check("POST","/orders",{{"parcelId",1},{"address","Тула"}},201,300);
}

int main(int argc, char* argv[]) {
    SetConsoleOutputCP(CP_UTF8);
    try {
        if (argc == 2 && std::string(argv[1]) == "--test") {
            runTests();
            return 0;
        }
        data1 = load();
        boost::asio::io_context context;
        tcp::acceptor acceptor(context, tcp::endpoint(boost::asio::ip::make_address("127.0.0.1"), 18082), false);
        std::cout << "http://127.0.0.1:18082" << std::endl;
        while (true) {
            tcp::socket socket(context);
            acceptor.accept(socket);
            boost::beast::flat_buffer buffer;
            Request request;
            boost::system::error_code error;
            http::read(socket, buffer, request, error);
            if (error) {
                http::write(socket, answer(400, {{"error", "Неверный HTTP-запрос"}}), error);
                continue;
            }
            Response response = processRequest(request);
            http::write(socket, response, error);
        }
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}

