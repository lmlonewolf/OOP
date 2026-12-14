#include "Api.h"
#include "Tests.h"
#include <boost/asio.hpp>
#include <iostream>
#include <windows.h>

using boost::asio::ip::tcp;

int main(int argc, char* argv[]) {
    SetConsoleOutputCP(CP_UTF8);
    try {
        if (argc == 2 && std::string(argv[1]) == "--test") {
            runTests();
            return 0;
        }
        Csv file("delivery.csv");
        Delivery delivery(file.load());
        boost::asio::io_context context;
        tcp::acceptor acceptor(context, tcp::endpoint(boost::asio::ip::make_address("127.0.0.1"), 8080));
        std::cout << "http://127.0.0.1:8080" << std::endl;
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
            Response response = handle(request, delivery, file);
            http::write(socket, response, error);
        }
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}

