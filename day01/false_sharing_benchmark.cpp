#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <thread>

constexpr std::size_t CACHE_LINE = 64;
constexpr std::uint64_t N = 10'000'000;

// 两个计数器位于同一条 Cache Line
struct alignas(CACHE_LINE) SharedCounter {
    std::atomic<std::uint64_t> a{0};
    std::atomic<std::uint64_t> b{0};
};

// 两个计数器分别位于不同 Cache Line
struct SeparateCounter {
    alignas(CACHE_LINE)
    std::atomic<std::uint64_t> a{0};

    alignas(CACHE_LINE)
    std::atomic<std::uint64_t> b{0};
};

template <typename T>
void benchmark(const char* name) {
    T counter;

    std::atomic<int> ready{0};
    std::atomic<bool> start{false};

    auto worker = [&](std::atomic<std::uint64_t>& value) {
        ready.fetch_add(1, std::memory_order_release);

        while (!start.load(std::memory_order_acquire)) {
            std::this_thread::yield();
        }

        for (std::uint64_t i = 0; i < N; ++i) {
            value.fetch_add(
                1, std::memory_order_relaxed
            );
        }
    };

    std::thread t1([&] {
        worker(counter.a);
    });

    std::thread t2([&] {
        worker(counter.b);
    });

    while (ready.load(std::memory_order_acquire) != 2) {
        std::this_thread::yield();
    }

    auto begin = std::chrono::steady_clock::now();

    start.store(true, std::memory_order_release);

    t1.join();
    t2.join();

    auto end = std::chrono::steady_clock::now();

    double elapsed_ms =
        std::chrono::duration<double, std::milli>(
            end - begin
        ).count();

    double ns_per_op =
        elapsed_ms * 1'000'000.0 / (2 * N);

    auto addr_a =
        reinterpret_cast<std::uintptr_t>(&counter.a);

    auto addr_b =
        reinterpret_cast<std::uintptr_t>(&counter.b);

    std::cout
        << name
        << " sizeof=" << sizeof(T)
        << " alignof=" << alignof(T)
        << " offset_a=" << offsetof(T, a)
        << " offset_b=" << offsetof(T, b)
        << " same_cache_line="
        << (addr_a / CACHE_LINE == addr_b / CACHE_LINE)
        << " lock_free=" << counter.a.is_lock_free()
        << " elapsed_ms=" << elapsed_ms
        << " ns_per_op=" << ns_per_op
        << " checksum="
        << counter.a.load() + counter.b.load()
        << '\n';
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: "
                  << argv[0] << " A|B\n";
        return 1;
    }

    std::string mode = argv[1];

    if (mode == "A") {
        benchmark<SharedCounter>("SharedCounter");
    } else if (mode == "B") {
        benchmark<SeparateCounter>("SeparateCounter");
    } else {
        return 1;
    }
}
