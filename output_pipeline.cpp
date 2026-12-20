#include "output_pipeline.hpp"

#include <atomic>
#include <fstream>
#include <iostream>
#include <string>
#include <filesystem>

namespace bulk
{
    namespace
    {
        std::atomic<unsigned long long> g_fileSeq{0};
        std::mutex g_consoleMutex;
        std::mutex g_instanceMutex;
        std::weak_ptr<OutputPipeline> g_instance;

        void writeBlockFile(const Block& block, int worker_id)
        {
            std::error_code ec;
            std::filesystem::create_directories("logs", ec);

            const auto seq = g_fileSeq.fetch_add(1);
            const std::string name = "logs/bulk_" + std::to_string(block.startedAt()) + "_"
                                     + std::to_string(worker_id) + "_" + std::to_string(seq) + ".log";

            std::ofstream out(name);
            if (!out)
            {
                std::lock_guard<std::mutex> lock(g_consoleMutex);
                std::cerr << "Failed to open file: " << name << "\n";
                return;
            }
            out << joinCommands(block) << "\n";

            if (!out)
            {
                std::lock_guard<std::mutex> lock(g_consoleMutex);
                std::cerr << "Failed to write file: " << name << "\n";
            }
        }
    }

    void Completion::add()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        ++m_pending;
    }

    void Completion::done()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (--m_pending == 0)
            m_cv.notify_all();
    }

    void Completion::wait()
    {
        std::unique_lock<std::mutex> lock(m_mutex);
        m_cv.wait(lock, [this]() { return m_pending == 0; });
    }

    std::shared_ptr<OutputPipeline> OutputPipeline::acquire()
    {
        std::lock_guard<std::mutex> lock(g_instanceMutex);
        if (auto existing = g_instance.lock())
            return existing;

        std::shared_ptr<OutputPipeline> created(new OutputPipeline);
        g_instance = created;
        return created;
    }

    OutputPipeline::OutputPipeline()
    {
        try
        {
            m_log_thread = std::thread(&OutputPipeline::log_worker, this);
            m_file_thread1 = std::thread(&OutputPipeline::file_worker, this, 1);
            m_file_thread2 = std::thread(&OutputPipeline::file_worker, this, 2);
        } catch (...)
        {
            m_log_queue.stop();
            m_file_queue.stop();
            if (m_log_thread.joinable()) m_log_thread.join();
            if (m_file_thread1.joinable()) m_file_thread1.join();
            if (m_file_thread2.joinable()) m_file_thread2.join();
            throw;
        }
    }

    OutputPipeline::~OutputPipeline()
    {
        m_log_queue.stop();
        m_file_queue.stop();
        if (m_log_thread.joinable()) m_log_thread.join();
        if (m_file_thread1.joinable()) m_file_thread1.join();
        if (m_file_thread2.joinable()) m_file_thread2.join();
    }

    void OutputPipeline::pushLog(Job job) { m_log_queue.push(std::move(job)); }
    void OutputPipeline::pushFile(Job job) { m_file_queue.push(std::move(job)); }

    void OutputPipeline::log_worker()
    {
        while (auto job = m_log_queue.pop())
        {
            {
                std::string out = "bulk: " + joinCommands(*job->block) + "\n";
                std::lock_guard<std::mutex> lock(g_consoleMutex);
                std::cout << out << std::flush;
            }
            job->completion->done();
        }
    }

    void OutputPipeline::file_worker(int worker_id)
    {
        while (auto job = m_file_queue.pop())
        {
            writeBlockFile(*job->block, worker_id);
            job->completion->done();
        }
    }

    class OutputChannel::Sink final : public BlockSink
    {
    public:
        Sink(OutputPipeline& pipeline, std::shared_ptr<Completion> completion, bool toLog)
            : m_pipeline(pipeline), m_completion(std::move(completion)), m_toLog(toLog) {}

        void onBlock(const BlockPtr& block) override
        {
            m_completion->add();
            try
            {
                Job job{block, m_completion};
                if (m_toLog) m_pipeline.pushLog(std::move(job));
                else m_pipeline.pushFile(std::move(job));
            } catch (...)
            {
                m_completion->done();
                throw;
            }
        }

    private:
        OutputPipeline& m_pipeline;
        std::shared_ptr<Completion> m_completion;
        bool m_toLog;
    };

    OutputChannel::OutputChannel()
        : m_pipeline(OutputPipeline::acquire()),
          m_completion(std::make_shared<Completion>()),
          m_log_sink(std::make_unique<Sink>(*m_pipeline, m_completion, true)),
          m_file_sink(std::make_unique<Sink>(*m_pipeline, m_completion, false))
    {
    }
}
