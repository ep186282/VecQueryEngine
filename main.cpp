#include <iostream>
#include <vector>
#include <chrono>
#include <windows.h>
#include "column.h"
#include "operators.h"

// Naive column-based implementation for performance comparison
long long run_naive_benchmark(const Column<int>& col, int threshold) {
    long long sum = 0;
    const std::vector<int>& data = col.data;
    size_t size = col.size();

    for (size_t i = 0; i < size; ++i) {
        if (data[i] > threshold) {
            sum += data[i];
        }
    }
    return sum;
}

int main() {
    HANDLE thread = GetCurrentThread();
    DWORD_PTR mask = 1;
    SetThreadAffinityMask(thread, mask);

    SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS);

    const size_t NUM_ROWS = 50000000;
    const int THRESHOLD = 99;
    
    std::cout << "Generating " << NUM_ROWS << " rows of data..." << std::endl;

    // Generate columnar data for vectorized processing
    Column<int> db_column;
    db_column.fill_random(NUM_ROWS, 0, 100);

    auto start_row = std::chrono::high_resolution_clock::now();
    long long res_row = run_naive_benchmark(db_column, THRESHOLD);
    auto end_row = std::chrono::high_resolution_clock::now();
    
    std::chrono::duration<double> diff_row = end_row - start_row;
    std::cout << "[Naive]" << std::endl;
    std::cout << "Sum: " << res_row << std::endl;
    std::cout << "Time: " << diff_row.count() << " s" << std::endl;
    std::cout << "---------------------" << std::endl;

    auto start_vec = std::chrono::high_resolution_clock::now();
    
    // Scan -> Filter -> Sum
    ScanOperator scan_op(&db_column);
    FilterOperator filter_op(&scan_op, THRESHOLD);
    SumOperator sum_op(&filter_op);
    
    long long res_vec = sum_op.execute();
    
    auto end_vec = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diff_vec = end_vec - start_vec;

    std::cout << "[Vectorized]" << std::endl;
    std::cout << "Sum: " << res_vec << std::endl;
    std::cout << "Time: " << diff_vec.count() << " seconds" << std::endl;
    std::cout << "---------------------" << std::endl;

    double speedup = diff_row.count() / diff_vec.count();
    std::cout << ">>> Speedup: " << speedup << "x" << std::endl;

    return 0;
}
