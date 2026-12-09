#pragma once

#include "block_sink.hpp"
#include "safe_queue.hpp"

#include <condition_variable>
#include <cstddef>
#include <memory>
#include <mutex>
#include <thread>

namespace bulk
{
    class Completion
    {
    public:
        void add();
        void done();
        void wait();

    private:
        std::mutex m_mutex;
        std::condition_variable m_cv;
        std::size_t m_pending = 0;
    };

    struct Job
    {
        BlockPtr block;
        std::shared_ptr<Completion> completion;
    };

    class OutputPipeline
    {
    public:
        static std::shared_ptr<OutputPipeline> acquire();

        ~OutputPipeline();
        OutputPipeline(const OutputPipeline&) = delete;
        OutputPipeline& operator=(const OutputPipeline&) = delete;

        void pushLog(Job job);
        void pushFile(Job job);

    private:
        OutputPipeline();

        void log_worker();
        void file_worker(int worker_id);

        SafeQueue<Job> m_log_queue;
        SafeQueue<Job> m_file_queue;

        std::thread m_log_thread;
        std::thread m_file_thread1;
        std::thread m_file_thread2;
    };

    class OutputChannel
    {
    public:
        OutputChannel();

        BlockSink& logSink() { return *m_log_sink; }
        BlockSink& fileSink() { return *m_file_sink; }
        
        void waitDone() { m_completion->wait(); }

    private:
        class Sink;

        std::shared_ptr<OutputPipeline> m_pipeline;
        std::shared_ptr<Completion> m_completion;
        std::unique_ptr<BlockSink> m_log_sink;
        std::unique_ptr<BlockSink> m_file_sink;
    };
}
