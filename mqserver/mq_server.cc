#include "mq_broker.hpp"

int main(int argc, char** argv) {
    if (argc > 3) {
        std::cerr << "usage: mq_server [port] [data-directory]\n";
        return 2;
    }
    try {
        int port = 8085;
        if (argc > 1) {
            size_t end = 0;
            port = std::stoi(argv[1], &end);
            if (end != std::string(argv[1]).size() || port < 1 || port > 65535)
                throw std::invalid_argument("port must be between 1 and 65535");
        }
        bitmq::Server server(port, argc > 2 ? argv[2] : "./data/");
        server.start();
    } catch (const std::exception& error) {
        std::cerr << "Broker startup failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
