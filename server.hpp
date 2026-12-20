#pragma once

#include "network_router.hpp"

#include <boost/asio.hpp>
#include <atomic>

namespace bulk
{
    class Server
    {
    public:
        Server(boost::asio::io_context& io, uint16_t port, NetworkRouter& router);
        void start();

    private:
        void do_accept();

        boost::asio::ip::tcp::acceptor m_acceptor;
        NetworkRouter& m_router;
        std::atomic<int> m_nextSessionId{0};
    };
}
