#pragma once
#include <vector>
#include <random>
#include <algorithm>

template <typename T>
// Columnar data structure
class Column {
public:
    std::vector<T> data;

    // Fill with random data for benchmarking
    void fill_random(size_t size, T min_val, T max_val) {
        data.resize(size);
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<T> dist(min_val, max_val);

        for (size_t i = 0; i < size; ++i) {
            data[i] = dist(gen);
        }
    }

    T* get_raw_ptr() {
        return data.data();
    }

    size_t size() const {
        return data.size();
    }
};