#pragma once
#include "common.h"
#include "column.h"
#include <algorithm>

// Base class for all execution nodes using iterator model
class Operator {
public:
    virtual ~Operator() = default;
    
    // Pull the next batch of data, return a batch with length 0 when done
    virtual RecordBatch next() = 0;
};

// Scan operator that reads chunks from a column in vector-sized batches
class ScanOperator : public Operator {
    Column<int>* source_;
    size_t current_pos_;
    size_t total_rows_;
    
public:
    ScanOperator(Column<int>* source) 
        : source_(source), current_pos_(0), total_rows_(source->size()) {}

    RecordBatch next() override {
        if (current_pos_ >= total_rows_) {
            RecordBatch empty_batch = {0, nullptr, {}, true};
            return empty_batch;
        }

        size_t remaining = total_rows_ - current_pos_;
        size_t batch_size = (std::min)((size_t)VECTOR_SIZE, remaining);

        RecordBatch batch;
        batch.length = batch_size;
        batch.sel = nullptr;
        batch.eos = false;
        
        batch.columns[0] = static_cast<void*>(source_->get_raw_ptr() + current_pos_);

        current_pos_ += batch_size;
        return batch;
    }
};

class FilterOperator : public Operator {
    Operator* input_;
    int threshold_;
    
    SelectionVector selection_buffer_; 

public:
    FilterOperator(Operator* input, int threshold) 
        : input_(input), threshold_(threshold) {
        selection_buffer_.resize(VECTOR_SIZE);
    }

    RecordBatch next() override {
        // Pull data from child operator
        RecordBatch batch = input_->next();
        if (batch.eos) {
            return batch;
        }

        // Get raw pointer for column 0
        int* col_data = static_cast<int*>(batch.columns[0]);

        int new_count = 0;
        
        // Input already has a selection vector
        if (batch.sel) {
            for (size_t i = 0; i < batch.length; ++i) {
                uint16_t physical_idx = (*batch.sel)[i];
                if (col_data[physical_idx] > threshold_) {
                    selection_buffer_[new_count++] = physical_idx;
                }
            }
        } 
        // No selection vector
        else {
            for (size_t i = 0; i < batch.length; ++i) {
                // col_data points to batch start, physical index is just i
                if (col_data[i] > threshold_) {
                    selection_buffer_[new_count++] = (uint16_t)i;
                }
            }
        }

        // Update batch metadata with filtered results
        batch.sel = &selection_buffer_;
        batch.length = new_count;
        
        return batch;
    }
};

// Sum aggregator that consumes all batches and calculates the total
class SumOperator {
    Operator* input_;
public:
    SumOperator(Operator* input) : input_(input) {}
    
    // Implementation in engine.cpp to separate operator logic from execution engine
    long long execute();
};