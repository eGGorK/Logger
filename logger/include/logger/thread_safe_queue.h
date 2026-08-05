#pragma once

#include <condition_variable>
#include <mutex>
#include <optional>
#include <queue>

template <typename T>
class ThreadSafeQueue {

private:
    mutable std::mutex mtx_;
    std::condition_variable cv_;
    std::queue<T> data_;
    bool closed_ = false;

public:
    ThreadSafeQueue() = default;

    ThreadSafeQueue(const ThreadSafeQueue&) = delete;
    ThreadSafeQueue& operator=(const ThreadSafeQueue&) = delete;

    void push(T value) {
        {
            std::lock_guard<std::mutex> lock(mtx_);
            data_.push(std::move(value));
        }
        cv_.notify_one();
    }

    bool wait_pop(T& out) {
        std::unique_lock<std::mutex> lock(mtx_);
        cv_.wait(lock, [this] { return closed_ || !data_.empty(); });
        if (data_.empty()) {
            return false;
        }
        out = std::move(data_.front());
        data_.pop();
        return true;
    }

    std::optional<T> try_pop() {
        std::lock_guard<std::mutex> lock(mtx_);
        if (data_.empty()) {
            return std::nullopt;
        }
        std::optional<T> result(std::move(data_.front()));
        data_.pop();
        return result;
    }

    bool empty() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return data_.empty();
    }

    std::size_t size() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return data_.size();
    }

    void close() {
        {
            std::lock_guard<std::mutex> lock(mtx_);
            closed_ = true;
        }
        cv_.notify_all();
    }

};
