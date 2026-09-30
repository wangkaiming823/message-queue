#include "../mqserver/mq_delivery.hpp"
#include <gtest/gtest.h>

class DeliveryTest : public testing::Test {
protected:
    void SetUp() override {
        host = std::make_shared<bitmq::VirtualHost>("test", "./data/messages", "./data/meta.db");
        host->clear();
        consumers = std::make_shared<bitmq::ConsumerManager>();
        google::protobuf::Map<std::string, std::string> args;
        args["x-max-length"] = "3";
        ASSERT_TRUE(host->declareQueue("queue", false, false, false, args));
        consumers->initQueueConsumer("queue");
        for (int i = 0; i < 3; ++i) ASSERT_TRUE(host->basicPublish("queue", nullptr, std::to_string(i)));
    }
    void TearDown() override { host->clear(); }
    bitmq::VirtualHost::ptr host;
    bitmq::ConsumerManager::ptr consumers;
};

TEST_F(DeliveryTest, MissingConsumerLeavesBacklogReady) {
    EXPECT_EQ(bitmq::DeliveryDispatcher::consume(host, consumers, "queue", 3), 0u);
    bitmq::QueueStats stats;
    ASSERT_TRUE(host->queueStats("queue", stats));
    EXPECT_EQ(stats.ready, 3u);
    EXPECT_EQ(stats.unacked, 0u);
}

TEST_F(DeliveryTest, LateSubscriberDrainsBacklogAndAutoAckReleasesCapacity) {
    std::vector<std::string> bodies;
    ASSERT_NE(consumers->create("c1", "queue", true,
        [&](const std::string, const bitmq::BasicProperties*, const std::string body) { bodies.push_back(body); }), nullptr);
    EXPECT_EQ(bitmq::DeliveryDispatcher::consume(host, consumers, "queue", 3), 3u);
    EXPECT_EQ(bodies, (std::vector<std::string>{"0", "1", "2"}));
    bitmq::QueueStats stats;
    ASSERT_TRUE(host->queueStats("queue", stats));
    EXPECT_EQ(stats.total, 0u);
    EXPECT_TRUE(host->basicPublish("queue", nullptr, "new"));
}

TEST_F(DeliveryTest, ManualAckKeepsCapacityOccupied) {
    std::vector<std::string> ids;
    ASSERT_NE(consumers->create("c1", "queue", false,
        [&](const std::string, const bitmq::BasicProperties* bp, const std::string) { ids.push_back(bp->id()); }), nullptr);
    EXPECT_EQ(bitmq::DeliveryDispatcher::consume(host, consumers, "queue", 2), 2u);
    bitmq::QueueStats stats;
    ASSERT_TRUE(host->queueStats("queue", stats));
    EXPECT_EQ(stats.ready, 1u);
    EXPECT_EQ(stats.unacked, 2u);
    EXPECT_FALSE(host->basicPublish("queue", nullptr, "full"));
    ASSERT_TRUE(host->basicAck("queue", ids.front()));
    EXPECT_TRUE(host->basicPublish("queue", nullptr, "released"));
}

TEST_F(DeliveryTest, RoundRobinAndTaskBudget) {
    std::vector<std::string> tags;
    auto callback = [&](const std::string tag, const bitmq::BasicProperties*, const std::string) { tags.push_back(tag); };
    ASSERT_NE(consumers->create("c1", "queue", true, callback), nullptr);
    ASSERT_NE(consumers->create("c2", "queue", true, callback), nullptr);
    EXPECT_EQ(bitmq::DeliveryDispatcher::consume(host, consumers, "queue", 2), 2u);
    EXPECT_EQ(tags, (std::vector<std::string>{"c1", "c2"}));
    bitmq::QueueStats stats;
    ASSERT_TRUE(host->queueStats("queue", stats));
    EXPECT_EQ(stats.ready, 1u);
}

int main(int argc, char** argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
