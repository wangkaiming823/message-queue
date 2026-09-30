#include "mq_proto.pb.h"
#include <gtest/gtest.h>

TEST(QueueStatsProtocol, RoundTripKeepsLargeCountersAndRequestIdentity) {
    bitmq::queueStatsRequest request;
    request.set_rid("request-1");
    request.set_cid("channel-1");
    request.set_queue_name("queue");
    bitmq::queueStatsRequest decoded;
    ASSERT_TRUE(decoded.ParseFromString(request.SerializeAsString()));
    EXPECT_EQ(decoded.queue_name(), "queue");
    bitmq::basicCommonResponse response;
    response.set_rid(decoded.rid());
    response.set_cid(decoded.cid());
    response.set_ok(true);
    response.mutable_queue_stats()->set_total((uint64_t{1} << 40) + 7);
    response.mutable_queue_stats()->set_capacity(0);
    bitmq::basicCommonResponse parsed;
    ASSERT_TRUE(parsed.ParseFromString(response.SerializeAsString()));
    EXPECT_EQ(parsed.rid(), "request-1");
    EXPECT_EQ(parsed.cid(), "channel-1");
    EXPECT_TRUE(parsed.ok());
    ASSERT_TRUE(parsed.has_queue_stats());
    EXPECT_EQ(parsed.queue_stats().total(), (uint64_t{1} << 40) + 7);
    EXPECT_EQ(parsed.queue_stats().capacity(), 0u);
}

TEST(QueueStatsProtocol, LegacyCommonResponseHasNoSnapshot) {
    bitmq::basicCommonResponse response;
    response.set_ok(true);
    bitmq::basicCommonResponse parsed;
    ASSERT_TRUE(parsed.ParseFromString(response.SerializeAsString()));
    EXPECT_TRUE(parsed.ok());
    EXPECT_FALSE(parsed.has_queue_stats());
}

int main(int argc, char** argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
