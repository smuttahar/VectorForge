#pragma once
#include <algorithm>
#include <cstddef>
#include <thread>
#include <vector>

namespace vf {

template <typename Fn>
void parallel_for(std::size_t n, std::size_t threads, Fn fn) {
    if (threads == 0) {
        threads = std::max(1u, std::thread::hardware_concurrency());
    }
    threads = std::min(threads, n);
    if (threads <= 1) {
        if (n) {
            fn(0, n);
        }
        return;
    }
    std::size_t chunk = (n + threads - 1) / threads;
    std::vector<std::thread> workers;
    for (std::size_t i = 0; i < threads; ++i) {
        std::size_t start = i * chunk;
        std::size_t end = std::min(start + chunk, n);
        if (start < end) {
            workers.emplace_back(fn, start, end);
        }
    }
    for (auto& w : workers) {
        w.join();
    }
}

}  // namespace vf