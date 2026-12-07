#pragma once

#include "bulk_processor.hpp"
#include "clock.hpp"
#include "safe_queue.hpp"
#include "block.hpp"

#include <thread>
#include <string>
#include <memory>
#include <mutex>

class AsyncContext
{
public:
    AsyncContext(size_t bulk_size);
    ~AsyncContext();

    void receive(const char* data, size_t size);
    void disconnect();

private:
    void log_worker();
    void file_worker(int worker_id);

    bulk::SystemClock m_clock;

    std::unique_ptr<bulk::BlockSink> m_log_sink;
    std::unique_ptr<bulk::BlockSink> m_file_sink;

    SafeQueue<bulk::Block> m_log_queue;
    SafeQueue<bulk::Block> m_file_queue;

    bulk::BulkProcessor m_processor;

    std::thread m_log_thread;
    std::thread m_file_thread1;
    std::thread m_file_thread2;

    std::string m_buffer;

    std::mutex m_receive_mutex;
    bool m_disconnected = false;
};
