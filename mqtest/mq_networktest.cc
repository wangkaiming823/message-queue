#include "../mqclient/mq_connection.hpp"
#include <stdexcept>

static void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

int main(int argc, char** argv) {
    try {
        int port = argc > 1 ? std::stoi(argv[1]) : 8085;
        auto worker = std::make_shared<bitmq::AsyncWorker>();
        auto connection = std::make_shared<bitmq::Connection>("127.0.0.1", port, worker);
        auto channel = connection->openChannel();
        check(static_cast<bool>(channel), "open channel");
        google::protobuf::Map<std::string, std::string> args;
        check(channel->declareExchange("capacity-test", bitmq::DIRECT, false, false, args), "declare exchange");
        args["x-max-length"] = "2";
        check(channel->declareQueue("capacity-test", false, false, false, args), "declare queue");
        check(args["x-max-length"] == "2", "declaration must not consume caller args");
        check(channel->queueBind("capacity-test", "capacity-test", ""), "bind");
        check(channel->basicPublish("capacity-test", nullptr, "first"), "publish first");
        check(channel->basicPublish("capacity-test", nullptr, "second"), "publish second");
        check(!channel->basicPublish("capacity-test", nullptr, "overflow"), "reject overflow");
        bitmq::QueueStatsInfo stats;
        check(channel->queueStats("capacity-test", stats), "stats before subscribe");
        check(stats.ready() == 2 && stats.unacked() == 0 && stats.rejected() == 1, "ready backlog snapshot");

        struct State {
            std::mutex mutex;
            std::condition_variable cv;
            std::vector<std::string> ids;
        };
        auto state = std::make_shared<State>();
        check(channel->basicConsume("capacity-consumer", "capacity-test", false,
            [state](const std::string, const bitmq::BasicProperties* properties, const std::string) {
                std::lock_guard<std::mutex> lock(state->mutex);
                state->ids.push_back(properties->id());
                state->cv.notify_all();
            }), "subscribe");
        {
            std::unique_lock<std::mutex> lock(state->mutex);
            check(state->cv.wait_for(lock, std::chrono::seconds(5), [&]() { return state->ids.size() == 2; }), "receive backlog");
        }
        check(channel->queueStats("capacity-test", stats), "stats after delivery");
        check(stats.ready() == 0 && stats.unacked() == 2 && stats.total() == 2, "unacked occupies capacity");
        check(!channel->basicPublish("capacity-test", nullptr, "still-full"), "unacked backpressure");
        check(channel->basicAck(state->ids[0]), "ack first");
        check(channel->basicAck(state->ids[1]), "ack second");
        check(channel->queueStats("capacity-test", stats) && stats.total() == 0, "ack releases capacity");
        check(channel->basicPublish("capacity-test", nullptr, "third"), "publish after ack");
        {
            std::unique_lock<std::mutex> lock(state->mutex);
            check(state->cv.wait_for(lock, std::chrono::seconds(5), [&]() { return state->ids.size() == 3; }), "receive after ack");
        }
        check(channel->basicAck(state->ids[2]), "ack third");
        check(!channel->queueStats("missing-queue", stats), "missing queue response");
        channel->basicCancel();
        channel->deleteQueue("capacity-test");
        channel->deleteExchange("capacity-test");
        connection->closeChannel(channel);
        std::cout << "Network capacity/statistics smoke test passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Network test failed: " << error.what() << '\n';
        return 1;
    }
}
