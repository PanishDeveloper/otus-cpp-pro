#include "async.h"
#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <algorithm>

static void worker_demo(const std::string& input, size_t bulk_size)
{
    void* ctx = connect(bulk_size);
    if (!ctx) return;

    size_t chunk_size = 5;
    for (size_t i = 0; i < input.size(); i += chunk_size)
    {
        size_t len = std::min(chunk_size, input.size() - i);
        receive(ctx, input.data() + i, len);
    }
    disconnect(ctx);
}

int main()
{
    std::string all_input, line;
    while (std::getline(std::cin, line))
    {
        all_input += line + "\n";
    }

    std::cout << "=== Single Context Demo ===" << std::endl;
    worker_demo(all_input, 3);

    std::cout << "\n=== Multiple Contexts Demo (Threaded) ===" << std::endl;
    std::vector<std::thread> threads;

    for (int i = 1; i <= 3; ++i)
    {
        threads.emplace_back(worker_demo, all_input, 3);
    }
    for (auto& t : threads)
    {
        t.join();
    }

    return 0;
}