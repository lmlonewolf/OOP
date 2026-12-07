#pragma once
#include <string>
#include <memory>
#include <vector>

using Job = std::vector<std::wstring>;
struct Result {
    std::string output, errors, failure;
    unsigned long code = 0;
};
struct Report {
    std::vector<Result> results;
    std::vector<size_t> completed;
};
class Dispatcher {
public:
    virtual ~Dispatcher() = default;
    virtual Report run(const std::vector<Job>& jobs) const = 0;
    static std::unique_ptr<Dispatcher> create(bool asynchronous, int limit);
};
