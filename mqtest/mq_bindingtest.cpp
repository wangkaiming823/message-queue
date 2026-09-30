#include "../mqserver/mq_binding.hpp"
#include <gtest/gtest.h>

class BindingTest : public testing::Test {
protected:
    void SetUp() override {
        manager = std::make_shared<bitmq::BindingManager>("./data/meta.db");
        manager->clear();
        manager = std::make_shared<bitmq::BindingManager>("./data/meta.db");
    }
    void TearDown() override { manager->clear(); }
    bitmq::BindingManager::ptr manager;
};

TEST_F(BindingTest, RecoverDurableBinding) {
    ASSERT_TRUE(manager->bind("exchange", "durable", "news.#", true));
    ASSERT_TRUE(manager->bind("exchange", "temporary", "news.*", false));
    manager.reset(new bitmq::BindingManager("./data/meta.db"));
    ASSERT_TRUE(manager->exists("exchange", "durable"));
    EXPECT_FALSE(manager->exists("exchange", "temporary"));
    EXPECT_EQ(manager->getBinding("exchange", "durable")->binding_key, "news.#");
}

TEST_F(BindingTest, RemoveBindingsByQueueAndExchange) {
    ASSERT_TRUE(manager->bind("e1", "q1", "news.#", true));
    ASSERT_TRUE(manager->bind("e1", "q2", "news.*", true));
    ASSERT_TRUE(manager->bind("e2", "q1", "news", true));
    manager->removeMsgQueueBindings("q1");
    EXPECT_FALSE(manager->exists("e1", "q1"));
    EXPECT_FALSE(manager->exists("e2", "q1"));
    EXPECT_TRUE(manager->exists("e1", "q2"));
    manager->removeExchangeBindings("e1");
    EXPECT_FALSE(manager->exists("e1", "q2"));
}

int main(int argc, char** argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
