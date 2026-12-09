#pragma once

#include "block.hpp"

#include <memory>
#include <string>

namespace bulk
{
    using BlockPtr = std::shared_ptr<const Block>;

    class BlockSink
    {
    public:
        virtual ~BlockSink() = default;
        virtual void onBlock(const BlockPtr& block) = 0;
    };

    [[nodiscard]] inline std::string joinCommands(const Block& block)
    {
        std::string result;
        for (const auto& cmd : block.commands())
        {
            if (!result.empty()) result += ", ";
            result += cmd;
        }
        return result;
    }
}
