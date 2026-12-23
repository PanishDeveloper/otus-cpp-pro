#pragma once

#include "network_router.hpp"

#include <boost/asio.hpp>
#include <memory>
#include <string>

namespace bulk
{
    class Session : public std::enable_shared_from_this<Session>
    {
    public:
        Session(boost::asio::ip::tcp::socket socket, NetworkRouter& router, int session_id);
        void start();

    private:
        void do_read();
        void handle_line(const std::string& line) const;

        boost::asio::ip::tcp::socket m_socket;
        NetworkRouter& m_router;
        int m_sessionId;
        boost::asio::streambuf m_buffer{1024 * 1024};
    };
}