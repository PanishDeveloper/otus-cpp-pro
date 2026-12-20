#include "server.hpp"
#include "network_router.hpp"
#include "output_pipeline.hpp"
#include "clock.hpp"

#include <boost/asio.hpp>
#include <boost/program_options.hpp>
#include <iostream>
#include <csignal>

namespace po = boost::program_options;

int main(int argc, char** argv)
{
    po::options_description desc("Allowed options");
    desc.add_options()
       ("help,h", "produce help message")
       ("port,p", po::value<uint16_t>()->required(), "TCP port")
       ("bulk-size,s", po::value<std::size_t>()->required(), "bulk size");

    po::positional_options_description pos;
    pos.add("port", 1).add("bulk-size", 1);

    po::variables_map vm;
    try
    {
        po::store(po::command_line_parser(argc, argv).options(desc).positional(pos).run(), vm);

        if (vm.count("help"))
        {
            std::cout << desc << "\n";
            return 0;
        }
       po::notify(vm);
    } catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    uint16_t port = vm["port"].as<uint16_t>();
    std::size_t bulk_size = vm["bulk-size"].as<std::size_t>();

    if (bulk_size == 0)
    {
        std::cerr << "Error: bulk size must be > 0\n";
        return 1;
    }

    try
    {
        bulk::SystemClock clock;
        bulk::OutputChannel output;

        bulk::NetworkRouter router(bulk_size, clock, output.logSink(), output.fileSink());

        boost::asio::io_context io;
        bulk::Server server(io, port, router);
        server.start();

        boost::asio::signal_set signals(io, SIGINT, SIGTERM);
        signals.async_wait([&io] (const boost::system::error_code&, int) { io.stop(); });

        std::cout << "Server listening on port " << port << "\n";
        io.run();

        router.finish();
        output.waitDone();
    } catch (const std::exception& e)
    {
        std::cerr << "Fatal: " << e.what() << "\n";
        return 2;
    }

    return 0;
}