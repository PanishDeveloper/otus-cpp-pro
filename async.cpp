#include "async.h"
#include "async_context.hpp"

AsyncContext::AsyncContext(size_t bulk_size) : m_processor(bulk_size, m_clock)
{
    m_processor.addSink(m_output.logSink());
    m_processor.addSink(m_output.fileSink());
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
    }

    m_output.waitDone();
}

AsyncContext::~AsyncContext()
{
    try
    {
        disconnect();
    }
    catch (...)
    {
    }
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