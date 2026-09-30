#include "../mqserver/mq_queue.hpp"
#include <gtest/gtest.h>

class QueueTest : public testing::Test {
protected:
    void SetUp() override {
        manager = std::make_shared<bitmq::MsgQueueManager>("./data/meta.db");
        manager->clear();
    }
    void TearDown() override { manager->clear(); }
    bitmq::MsgQueueManager::ptr manager;
};

TEST_F(QueueTest, DeclareSelectDelete) {
    google::protobuf::Map<std::string, std::string> args;
    args["k1"] = "v1";
    ASSERT_TRUE(manager->declareQueue("queue", true, false, false, args));
    auto queue = manager->selectQueue("queue");
    ASSERT_NE(queue, nullptr);
    EXPECT_TRUE(queue->durable);
    EXPECT_FALSE(queue->exclusive);
    EXPECT_FALSE(queue->auto_delete);
    EXPECT_EQ(queue->getArgs(), "k1=v1&");
    EXPECT_FALSE(manager->exists("missing"));
    manager->deleteQueue("queue");
    EXPECT_FALSE(manager->exists("queue"));
}

TEST_F(QueueTest, RecoverOnlyDurableQueue) {
    google::protobuf::Map<std::string, std::string> args;
    ASSERT_TRUE(manager->declareQueue("durable", true, false, false, args));
    ASSERT_TRUE(manager->declareQueue("temporary", false, false, false, args));
    manager.reset(new bitmq::MsgQueueManager("./data/meta.db"));
    EXPECT_TRUE(manager->exists("durable"));
    EXPECT_FALSE(manager->exists("temporary"));
}

int main(int argc, char** argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
