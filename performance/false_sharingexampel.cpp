#include <new>
#include <iostream>
#include <cstdint>
#include <iostream>
#include <limits>
#include <bitset>
#include <thread>
#include <vector>
#include <unordered_map>
#include <set>
#include <algorithm>
#include <limits>

using namespace std; 

int32_t iterations = INT32_MAX / 100;

// used for comparing thread creation overhead compared to single-threaded.
// to see at what iterations count single-threaded is faster then the multi-threaded implementation
static float multi_threaded_duration_count = std::numeric_limits<float>::max();
static float single_threaded_duration_count = std::numeric_limits<float>::max();

struct alignas(64) DataPadded
{
    alignas(64) int32_t data1;
    alignas(64) int32_t data2;
    alignas(64) int32_t data3;
    alignas(64) int32_t data4;
};

struct Data
{
    std::atomic_int32_t data1;
    std::atomic_int32_t data2;
    std::atomic_int32_t data3;
    std::atomic_int32_t data4;
};

// = DataPadded gives ~0.26 seconds total 
// = Data gives ~2.5 seconds total
using TData = DataPadded;

static void thread_func(TData& d, size_t offset)
{
    std::int32_t* dd = nullptr;
    switch(offset)
    {
        case 0: 
            dd = &d.data1;
            break;
        case 1: 
            dd = &d.data2;
            break;
        case 2: 
            dd = &d.data3;
            break;
        case 3: 
            dd = &d.data4;
            break;
    }
    
    for (size_t i = 0; i < iterations; i++)
    {
        (*dd)++;
    }
}

// write to a local variable instead of writing to the atomic variable each iteration
// which causes lots of lock instructions each time 
// an atomic variable also isn't needed as each thread writes to their own field
//
// but this doesn't require any padding of our data 
// as a local variable is each thread's own private stack, 
// no falshe sharing occurs
static void thread_func_2(TData& d, size_t offset)
{
    std::int32_t* dd = nullptr;
    switch(offset)
    {
        case 0: dd = &d.data1; break;
        case 1: dd = &d.data2; break;
        case 2: dd = &d.data3; break;
        case 3: dd = &d.data4; break;
    }

    volatile int32_t local_count = 0;

    for (size_t i = 0; i < iterations; i++)
    {
        local_count = local_count + 1; 
    }

    *dd += local_count; 
}

static void work(TData& d)
{
    volatile int32_t local1 = 0;
    volatile int32_t local2 = 0;
    volatile int32_t local3 = 0;
    volatile int32_t local4 = 0;

    for (size_t i = 0; i < iterations; i++)
    {
        local1 = local1 + 1;
        local2 = local2 + 1;
        local3 = local3 + 1;
        local4 = local4 + 1;
    }

    d.data1 += local1;
    d.data2 += local2;
    d.data3 += local3;
    d.data4 += local4;
}

static void single_thread()
{
    std::cout << "single_threaded ";
    
    auto start = std::chrono::high_resolution_clock::now();

    TData data {};
    work(data);

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    single_threaded_duration_count = duration.count();
    std::cout << "duurde: " << duration.count() << " ms\n" << "Data: " << data.data1 << std::endl;
}


static void multi_thread()
{
    std::cout << "multi_threaded ";

    auto start = std::chrono::high_resolution_clock::now();

    const size_t thread_count = 4;
    TData data {};
    thread threads[thread_count];
    for (size_t i = 0; i < thread_count; ++i)
    {
        threads[i] = thread(thread_func_2, std::ref(data), i);
    }
    for (auto& th : threads)
    {
        th.join();
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    multi_threaded_duration_count = duration.count();

    std::cout << "duurde: " << duration.count() << " ms\n" << "Data: " << data.data1 << std::endl;
}

int main()
{
    // single_thread();

    while (multi_threaded_duration_count > single_threaded_duration_count)
    {
        multi_thread();
        single_thread();
        iterations -= 1e6;
    }

    std::cout << iterations << std::endl;
        

    return 0;
}
