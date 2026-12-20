#pragma once

#include "bulk_processor.hpp"
#include "clock.hpp"
#include <map>
#include <memory>
#include <mutex>

namespace bulk
{
    class NetworkRouter
    {
    public:
        NetworkRouter(std::size_t bulk_size, const Clock& clock, BlockSink& log_sink, BlockSink& file_sink);

        void sessionOpened();
        void addLine(int session_id, const std::string& line);
        void finishSession(int session_id);
        void finish();

    private:
        struct SessionState
        {
            std::unique_ptr<BulkProcessor> processor;
            int depth = 0;
        };

        std::size_t m_bulkSize;
        const Clock& m_clock;
        BlockSink& m_logSink;
        BlockSink& m_fileSink;
        std::size_t m_active = 0;

        BulkProcessor m_globalProcessor;
        std::map<int, SessionState> m_sessions;

        std::mutex m_mutex;
    };
}
