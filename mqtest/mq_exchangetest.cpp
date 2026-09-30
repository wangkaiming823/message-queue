#include "../mqserver/mq_exchange.hpp"
#include <gtest/gtest.h>

class ExchangeTest : public testing::Test {
protected:
    void SetUp() override {
        manager = std::make_shared<bitmq::ExchangeManager>("./data/meta.db");
        manager->clear();
        manager = std::make_shared<bitmq::ExchangeManager>("./data/meta.db");
    }
    void TearDown() override { manager->clear(); }
    bitmq::ExchangeManager::ptr manager;
};

TEST_F(ExchangeTest, DeclareSelectAndDelete) {
    google::protobuf::Map<std::string, std::string> args;
    args["k1"] = "v1";
    ASSERT_TRUE(manager->declareExchange("exchange", bitmq::DIRECT, true, false, args));
    auto exchange = manager->selectExchange("exchange");
    ASSERT_NE(exchange, nullptr);
    EXPECT_EQ(exchange->name, "exchange");
    EXPECT_EQ(exchange->type, bitmq::DIRECT);
    EXPECT_TRUE(exchange->durable);
    EXPECT_EQ(exchange->getArgs(), "k1=v1&");
    EXPECT_FALSE(manager->exists("missing"));
    manager->deleteExchange("exchange");
    EXPECT_FALSE(manager->exists("exchange"));
}

TEST_F(ExchangeTest, RecoverOnlyDurableExchange) {
    google::protobuf::Map<std::string, std::string> args;
    ASSERT_TRUE(manager->declareExchange("durable", bitmq::TOPIC, true, false, args));
    ASSERT_TRUE(manager->declareExchange("temporary", bitmq::FANOUT, false, false, args));
    manager.reset(new bitmq::ExchangeManager("./data/meta.db"));
    EXPECT_TRUE(manager->exists("durable"));
    EXPECT_FALSE(manager->exists("temporary"));
}

int main(int argc, char** argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
