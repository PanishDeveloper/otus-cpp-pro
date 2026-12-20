#include <gtest/gtest.h>
#include "async.h"
#include <vector>
#include <string>
#include <fstream>
#include <filesystem>
#include <algorithm>
#include <thread>

namespace {

class AsyncTest : public ::testing::Test {
protected:
    void SetUp() override { clearLogs(); }
    void TearDown() override { clearLogs(); }

    static void clearLogs() {
        if (!std::filesystem::exists("logs")) return;
        for (const auto& entry : std::filesystem::directory_iterator("logs")) {
            if (entry.path().extension() == ".log") {
                std::filesystem::remove(entry.path());
            }
        }
    }

    static std::vector<std::string> getLogContents() {
        std::vector<std::string> contents;
        if (!std::filesystem::exists("logs")) return contents;
        for (const auto& entry : std::filesystem::directory_iterator("logs")) {
            if (entry.path().extension() == ".log") {
                std::ifstream in(entry.path());
                std::string line;
                while (std::getline(in, line)) {
                    contents.push_back(line);
                }
            }
        }
        return contents;
    }

    static size_t countLogFiles() {
        size_t count = 0;
        if (!std::filesystem::exists("logs")) return count;
        for (const auto& entry : std::filesystem::directory_iterator("logs")) {
            if (entry.path().extension() == ".log") ++count;
        }
        return count;
    }
};

} // namespace

TEST_F(AsyncTest, StaticBlock) {
    void* ctx = connect(2);
    ASSERT_NE(ctx, nullptr);
    std::string data = "cmd1\ncmd2\n";
    receive(ctx, data.data(), data.size());
    disconnect(ctx);
    auto files = getLogContents();
    ASSERT_EQ(files.size(), 1u);
    EXPECT_EQ(files[0], "cmd1, cmd2");
}

TEST_F(AsyncTest, DynamicBlock) {
    void* ctx = connect(3);
    ASSERT_NE(ctx, nullptr);
    std::string data = "{\ncmd1\ncmd2\n}\n";
    receive(ctx, data.data(), data.size());
    disconnect(ctx);
    auto files = getLogContents();
    ASSERT_EQ(files.size(), 1u);
    EXPECT_EQ(files[0], "cmd1, cmd2");
}

TEST_F(AsyncTest, ChunkedReceive) {
    void* ctx = connect(2);
    ASSERT_NE(ctx, nullptr);
    receive(ctx, "cmd", 3);
    receive(ctx, "1\ncm", 4);
    receive(ctx, "d2\n", 3);
    disconnect(ctx);
    auto files = getLogContents();
    ASSERT_EQ(files.size(), 1u);
    EXPECT_EQ(files[0], "cmd1, cmd2");
}

TEST_F(AsyncTest, MultipleContexts) {
    void* ctx1 = connect(1);
    void* ctx2 = connect(1);
    ASSERT_NE(ctx1, nullptr);
    ASSERT_NE(ctx2, nullptr);
    receive(ctx1, "a\n", 2);
    receive(ctx2, "b\n", 2);
    disconnect(ctx1);
    disconnect(ctx2);
    auto files = getLogContents();
    ASSERT_EQ(files.size(), 2u);
    std::sort(files.begin(), files.end());
    EXPECT_EQ(files[0], "a");
    EXPECT_EQ(files[1], "b");
}

TEST_F(AsyncTest, UniqueFileNames) {
    void* ctx = connect(1);
    ASSERT_NE(ctx, nullptr);
    for (int i = 0; i < 4; ++i) {
        std::string data = "cmd" + std::to_string(i) + "\n";
        receive(ctx, data.data(), data.size());
    }
    disconnect(ctx);
    EXPECT_EQ(countLogFiles(), 4u);
    EXPECT_EQ(getLogContents().size(), 4u);
}

TEST_F(AsyncTest, MultithreadedRace) {
    constexpr int num_threads = 8;
    constexpr int blocks_per_thread = 20;
    std::vector<std::thread> threads;
    threads.reserve(num_threads);

    for (int t = 0; t < num_threads; ++t) {
        threads.emplace_back([t]() {
            void* ctx = connect(1);
            for (int i = 0; i < blocks_per_thread; ++i) {
                std::string data = "t" + std::to_string(t) + "_b" + std::to_string(i) + "\n";
                receive(ctx, data.data(), data.size());
            }
            disconnect(ctx);
        });
    }

    for (auto& t : threads) t.join();
    EXPECT_EQ(getLogContents().size(), static_cast<size_t>(num_threads * blocks_per_thread));
    EXPECT_EQ(countLogFiles(), static_cast<size_t>(num_threads * blocks_per_thread));
}