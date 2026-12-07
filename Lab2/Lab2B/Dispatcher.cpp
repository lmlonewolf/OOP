#include "ChildProcess.h"
#include <algorithm>
#include <future>
#include <stdexcept>

namespace {
class SyncDispatcher final : public Dispatcher {
    Report run(const std::vector<Job>& jobs) const override {
        asio::io_context io;
        Report report;
        report.results.resize(jobs.size());
        for (size_t i = 0; i < jobs.size(); ++i) {
            try {
                ChildProcess child(io, jobs[i]);
                child.collect(report, i);
            } catch (const std::exception& error) {
                report.results[i].failure = error.what();
            }
        }
        return report;
    }
};

// Все корутины одной очереди исполняются одним потоком io_context.
class ProcessQueue {
public:
    explicit ProcessQueue(const std::vector<Job>& jobs) : jobs(jobs) {
        report.results.resize(jobs.size());
    }

    Report run(size_t limit) {
        std::vector<std::future<void>> workers;
        for (size_t i = 0; i < std::min(limit, jobs.size()); ++i)
            workers.push_back(asio::co_spawn(io, worker(), asio::use_future));
        io.run();
        for (auto& worker : workers)
            worker.get();
        return std::move(report);
    }

private:
    const std::vector<Job>& jobs;
    asio::io_context io;
    Report report;
    size_t next = 0;

    asio::awaitable<void> worker() {
        while (next < jobs.size()) {
            size_t index = next++;
            try {
                ChildProcess child(io, jobs[index]);
                co_await child.collectAsync(report, index);
            } catch (const std::exception& error) {
                report.results[index].failure = error.what();
            }
        }
    }
};

class AsyncDispatcher final : public Dispatcher {
public:
    explicit AsyncDispatcher(size_t limit) : limit(limit) {}

private:
    size_t limit;
    Report run(const std::vector<Job>& jobs) const override {
        ProcessQueue queue(jobs);
        return queue.run(limit);
    }
};
} // namespace

std::unique_ptr<Dispatcher> Dispatcher::create(bool asynchronous, int limit) {
    if (limit < 1)
        throw std::invalid_argument("Лимит должен быть положительным");
    if (asynchronous)
        return std::make_unique<AsyncDispatcher>(limit);
    return std::make_unique<SyncDispatcher>();
}
