#include "async.h"
#include "async_context.hpp"
#include "block_sink.hpp"

#include <iostream>
#include <fstream>
#include <atomic>
#include <mutex>

namespace
{
    std::atomic<unsigned long long> g_fileSeq{0};
    std::mutex g_consoleMutex;

    class QueueSink : public bulk::BlockSink
    {
    public:
        explicit QueueSink(SafeQueue<bulk::Block>& q) : m_q(q) {}
        void onBlock(const bulk::Block& b) override { m_q.push(b); }

    private:
        SafeQueue<bulk::Block>& m_q;
    };
}

AsyncContext::AsyncContext(size_t bulk_size) : m_processor(bulk_size, m_clock)
{
    m_log_sink = std::make_unique<QueueSink>(m_log_queue);
    m_file_sink = std::make_unique<QueueSink>(m_file_queue);

    m_processor.addSink(*m_log_sink);
    m_processor.addSink(*m_file_sink);

    try
    {
        m_log_thread = std::thread(&AsyncContext::log_worker, this);
        m_file_thread1 = std::thread(&AsyncContext::file_worker, this, 1);
        m_file_thread2 = std::thread(&AsyncContext::file_worker, this, 2);
    } catch (...)
    {
        m_log_queue.stop();
        m_file_queue.stop();

        if (m_log_thread.joinable())
            m_log_thread.join();
        if (m_file_thread1.joinable()) m_file_thread1.join();
        if (m_file_thread2.joinable()) m_file_thread2.join();
        throw;
    }
}

void AsyncContext::log_worker()
{
    while (auto block = m_log_queue.pop())
    {
        std::string out = "bulk: " + bulk::joinCommands(*block) + "\n";
        std::lock_guard<std::mutex> lock(g_consoleMutex);
        std::cout << out << std::flush;
    }
}

void AsyncContext::file_worker(int worker_id)
{
    while (auto block = m_file_queue.pop())
    {
        const auto seq = g_fileSeq.fetch_add(1);
        const std::string name = "bulk_" + std::to_string(block->startedAt()) + "_"
                                         + std::to_string(worker_id) + "_" + std::to_string(seq) + ".log";

        std::ofstream out(name);
        if (!out)
        {
            std::lock_guard<std::mutex> lock(g_consoleMutex);
            std::cerr << "Failed to open file: " << name << "\n";
            continue;
        }
        out << bulk::joinCommands(*block) << "\n";

        if (!out)
        {
            std::lock_guard<std::mutex> lock(g_consoleMutex);
            std::cerr << "Failed to write file: " << name << "\n";
        }
    }
}

void AsyncContext::receive(const char* data, size_t size)
{
    std::lock_guard<std::mutex> lock(m_receive_mutex);
    if (m_disconnected) return;

    m_buffer.append(data, size);
    size_t start = 0;
    size_t pos = m_buffer.find('\n', start);

    while (pos != std::string::npos)
    {
        std::string line = m_buffer.substr(start, pos - start);
        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        m_processor.addLine(line);
        start = pos + 1;
        pos = m_buffer.find('\n', start);
    }

    if (start > 0)
    {
        m_buffer.erase(0, start);
    }
}

void AsyncContext::disconnect()
{
    std::lock_guard<std::mutex> lock(m_receive_mutex);
    if (m_disconnected) return;
    m_disconnected = true;

    if (!m_buffer.empty())
    {
        m_processor.addLine(m_buffer);
        m_buffer.clear();
    }
    m_processor.finish();

    m_log_queue.stop();
    m_file_queue.stop();

    if (m_log_thread.joinable())
        m_log_thread.join();
    if (m_file_thread1.joinable())
        m_file_thread1.join();
    if (m_file_thread2.joinable())
        m_file_thread2.join();
}

AsyncContext::~AsyncContext()
{
    disconnect();
}

extern "C" {

void* connect(size_t bulk_size)
{
    try
    {
        return new AsyncContext(bulk_size);
    } catch (...)
    {
        return nullptr;
    }
}

int receive(void* ctx, const char* data, size_t size)
{
    if (!ctx || !data) return -1;
    try
    {
        static_cast<AsyncContext*>(ctx)->receive(data, size);
        return 0;
    } catch (...)
    {
        return -1;
    }
}

void disconnect(void* ctx)
{
    if (!ctx) return;
    auto* context = static_cast<AsyncContext*>(ctx);
    delete context;
}
}