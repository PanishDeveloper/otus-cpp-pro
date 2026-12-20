#include "server.hpp"
#include "session.hpp"

#include <memory>

namespace bulk
{
    Server::Server(boost::asio::io_context& io, uint16_t port, NetworkRouter& router)
           : m_acceptor(io, boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(), port)),
             m_router(router){}

    void Server::start()
    {
        do_accept();
    }

    void Server::do_accept()
    {
        m_acceptor.async_accept([this](const boost::system::error_code& ec, boost::asio::ip::tcp::socket socket)
        {
            if (ec == boost::asio::error::operation_aborted) return;

            if (!ec)
            {
                auto session = std::make_shared<Session>(std::move(socket), m_router, m_nextSessionId++);
                session->start();
            }
            do_accept();
        });
    }
}
