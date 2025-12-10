#pragma once
#include <vector>
#include <array>
#include <cstdint>
#include <memory>
#include <iostream>

constexpr int VECTOR_SIZE = 1024;

// Selection vector stores row indices that survived a filter
using SelectionVector = std::vector<uint16_t>;

struct RecordBatch {
    size_t length;
    
    // nullptr means all rows are active, otherwise only *sel indices are active
    SelectionVector* sel; 

    void* columns[1];

    bool eos = false; // End of stream
};