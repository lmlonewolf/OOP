#pragma once
#include "Csv.h"
#include <boost/beast.hpp>
#include <boost/json.hpp>

namespace http = boost::beast::http;
using Response = http::response<http::string_body>;
using Request = http::request<http::string_body>;

Response answer(int code, const boost::json::value& body);
Response handle(const Request& request, Delivery& delivery, const Csv& file);
