#include "network_router.hpp"

namespace bulk
{
    NetworkRouter::NetworkRouter(std::size_t bulk_size, const Clock& clock, BlockSink& log_sink, BlockSink& file_sink)
                  : m_bulkSize(bulk_size), m_clock(clock), m_logSink(log_sink), m_fileSink(file_sink),
                    m_globalProcessor(bulk_size, clock)
    {
        m_globalProcessor.addSink(m_logSink);
        m_globalProcessor.addSink(m_fileSink);
    }

    void NetworkRouter::sessionOpened()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        ++m_active;
    }

    void NetworkRouter::addLine(int session_id, const std::string& line)
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        auto& session = m_sessions[session_id];

        if (!session.processor)
        {
            session.processor = std::make_unique<BulkProcessor>(m_bulkSize, m_clock);
            session.processor->addSink(m_logSink);
            session.processor->addSink(m_fileSink);
        }

        if (session.depth == 0)
        {
            if (line == "{")
            {
                m_globalProcessor.finish();
                session.processor->addLine("{");
                session.depth = 1;
            }
            else
            {
                m_globalProcessor.addLine(line);
            }
        }
        else
        {
            session.processor->addLine(line);
            if (line == "{") ++ session.depth;
            else if (line == "}")
            {
                --session.depth;
                if (session.depth == 0)
                {
                    session.processor->finish();
                    session.processor.reset();
                }
            }
        }
    }

    void NetworkRouter::finishSession(int session_id)
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        auto it = m_sessions.find(session_id);
        if (it != m_sessions.end())
        {
            if (it->second.processor) it->second.processor->finish();
            m_sessions.erase(it);
        }

        if (m_active > 0 && --m_active == 0) m_globalProcessor.finish();
    }

    void NetworkRouter::finish()
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        m_globalProcessor.finish();
        for (auto& [id, s] : m_sessions)
            if (s.processor) s.processor->finish();
        m_sessions.clear();
    }
}
