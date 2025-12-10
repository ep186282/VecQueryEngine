#include "operators.h"

long long SumOperator::execute() {
    long long total_sum = 0;

    while (true) {
        RecordBatch batch = input_->next();
        if (batch.eos) {
            break;
        }

        if (batch.length == 0) {
            continue;
        }

        int* col_data = static_cast<int*>(batch.columns[0]);
        
        if (batch.sel) {
            // Sum values at filtered indices
            for (size_t i = 0; i < batch.length; ++i) {
                uint16_t physical_idx = (*batch.sel)[i];
                total_sum += col_data[physical_idx];
            }
        } else {
            // Sum all values in the batch
            for (size_t i = 0; i < batch.length; ++i) {
                total_sum += col_data[i];
            }
        }
    }
    return total_sum;
}
