#include "mq_connection.hpp"

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "usage: queue_stats_client <queue-name>\n";
        return 2;
    }
    auto worker = std::make_shared<bitmq::AsyncWorker>();
    auto connection = std::make_shared<bitmq::Connection>("127.0.0.1", 8085, worker);
    auto channel = connection->openChannel();
    if (!channel) return 1;
    bitmq::QueueStatsInfo stats;
    bool ok = channel->queueStats(argv[1], stats);
    connection->closeChannel(channel);
    if (!ok) {
        std::cerr << "Queue not found or request failed\n";
        return 1;
    }
    std::cout << "queue=" << argv[1] << " ready=" << stats.ready()
              << " unacked=" << stats.unacked() << " total=" << stats.total()
              << " durable=" << stats.durable() << " capacity=" << stats.capacity()
              << " rejected=" << stats.rejected() << '\n';
    return 0;
}
