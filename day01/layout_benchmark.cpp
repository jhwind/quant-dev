#include <iostream>
#include <vector>
#include <chrono>
#include <cstdint>

struct MarketDataA {
    uint8_t side;
    uint64_t timestamp;
    uint32_t instrument_id;
    int64_t price;
    uint32_t quantity;
};

struct MarketDataB {
    uint64_t timestamp;
    int64_t price;
    uint32_t instrument_id;
    uint32_t quantity;
    uint8_t side;
};

template<typename T>
void Benchmark(const char* name) {
    constexpr size_t N = 5000000;
    constexpr int rounds = 10;

    std::vector<T> data(N);

    for (size_t i = 0; i < N; ++i) {
        data[i].price = i % 10000;
        data[i].quantity = i % 100 + 1;
    }

    uint64_t sum = 0;

    auto begin = std::chrono::steady_clock::now();

    for (int r = 0; r < rounds; ++r) {
        for (const auto& item : data) {
            sum += item.price * item.quantity;
        }
    }

    auto end = std::chrono::steady_clock::now();

    double ms =
        std::chrono::duration<double, std::milli>(
            end - begin
        ).count();

    std::cout
        << name
        << " sizeof=" << sizeof(T)
        << " memory_MiB="
        << N * sizeof(T) / 1048576.0
        << " elapsed_ms=" << ms
        << " ns_per_item="
        << ms * 1000000.0 / (N * rounds)
        << " checksum=" << sum
        << '\n';
}

int main(int argc, char** argv) {
    if (argc > 1 && argv[1][0] == 'B') {
        Benchmark<MarketDataB>("MarketDataB");
    } else {
        Benchmark<MarketDataA>("MarketDataA");
    }
}
