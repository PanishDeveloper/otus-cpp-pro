#include "session.hpp"
#include <boost/asio/read_until.hpp>

namespace bulk
{
    Session::Session(boost::asio::ip::tcp::socket socket, NetworkRouter& router, int session_id)
        : m_socket(std::move(socket)), m_router(router), m_sessionId(session_id) {}

    void Session::start()
    {
        m_router.sessionOpened();
        do_read();
    }

    void Session::do_read()
    {
        auto self = shared_from_this();
        boost::asio::async_read_until(m_socket, m_buffer, '\n',
            [this, self](const boost::system::error_code& ec, std::size_t /*bytes*/)
            {
                (void)self;
                
                if (ec)
                {
                    if (ec == boost::asio::error::eof && m_buffer.size() > 0)
                    {
                        std::istream rest(&m_buffer);
                        std::string tail;
                        while (std::getline(rest, tail))
                        {
                            if (!tail.empty() && tail.back() == '\r')
                                tail.pop_back();
                            if (!tail.empty())
                                handle_line(tail);
                        }
                    }
                    m_router.finishSession(m_sessionId);
                    return;
                }

                std::istream is(&m_buffer);
                std::string line;
                std::getline(is, line);
                if (!line.empty() && line.back() == '\r')
                    line.pop_back();
                handle_line(line);
                do_read();
            });
    }

    void Session::handle_line(const std::string& line) const
    {
        m_router.addLine(m_sessionId, line);
    }
}