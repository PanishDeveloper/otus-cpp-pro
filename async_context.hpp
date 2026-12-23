#pragma once

#include "bulk_processor.hpp"
#include "clock.hpp"
#include "output_pipeline.hpp"

#include <mutex>
#include <string>

class AsyncContext
{
public:
    AsyncContext(size_t bulk_size);
    ~AsyncContext();

    void receive(const char* data, size_t size);
    void disconnect();

private:
    bulk::SystemClock m_clock;
    bulk::OutputChannel m_output;

    // Зависит от m_clock и m_output.
    // Должен уничтожаться раньше них.
    bulk::BulkProcessor m_processor;

    std::string m_buffer;

    std::mutex m_receive_mutex;
    bool m_disconnected = false;
};
