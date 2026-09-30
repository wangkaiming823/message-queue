#include "../mqserver/mq_host.hpp"
#include <gtest/gtest.h>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <limits>
#include <thread>
#include <vector>

namespace {
namespace fs = std::filesystem;
using Args = google::protobuf::Map<std::string, std::string>;

class CapacityTest : public testing::Test {
protected:
    void SetUp() override {
        directory = fs::temp_directory_path() / ("bitmq-capacity-" + bitmq::UUIDHelper::uuid());
        fs::create_directories(directory);
        restart();
    }
    void TearDown() override {
        host.reset();
        fs::remove_all(directory);
    }
    void restart() {
        host.reset();
        host = std::make_shared<bitmq::VirtualHost>("test", (directory / "messages").string(),
                                                   (directory / "metadata.db").string());
    }
    bool declare(size_t capacity, bool durable = false, const std::string &name = "q") {
        Args args;
        args["x-max-length"] = std::to_string(capacity);
        return host->declareQueue(name, durable, false, false, args);
    }
    bool publish(const std::string &id, bool durable = false, const std::string &name = "q") {
        bitmq::BasicProperties properties;
        properties.set_id(id);
        properties.set_delivery_mode(durable ? bitmq::DURABLE : bitmq::UNDURABLE);
        return host->basicPublish(name, &properties, "body-" + id);
    }
    bitmq::QueueStats stats(const std::string &name = "q") {
        bitmq::QueueStats result;
        EXPECT_TRUE(host->queueStats(name, result));
        EXPECT_EQ(result.total, result.ready + result.unacked);
        EXPECT_LE(result.durable, result.total);
        return result;
    }
    fs::path directory;
    bitmq::VirtualHost::ptr host;
};

TEST_F(CapacityTest, EmptyQueueHasAnAtomicZeroSnapshot) {
    ASSERT_TRUE(declare(2));
    const auto snapshot = stats();
    EXPECT_EQ(snapshot.ready, 0u);
    EXPECT_EQ(snapshot.unacked, 0u);
    EXPECT_EQ(snapshot.durable, 0u);
    EXPECT_EQ(snapshot.total, 0u);
    EXPECT_EQ(snapshot.capacity, 2u);
    EXPECT_EQ(snapshot.rejected, 0u);
}

TEST_F(CapacityTest, ConsumptionDoesNotReleaseCapacityUntilAck) {
    ASSERT_TRUE(declare(2));
    ASSERT_TRUE(publish("one"));
    ASSERT_TRUE(publish("two"));
    EXPECT_FALSE(publish("three"));
    auto first = host->basicConsume("q");
    ASSERT_NE(first, nullptr);
    EXPECT_EQ(first->payload().properties().id(), "one");
    EXPECT_FALSE(publish("three"));
    auto snapshot = stats();
    EXPECT_EQ(snapshot.ready, 1u);
    EXPECT_EQ(snapshot.unacked, 1u);
    EXPECT_EQ(snapshot.total, 2u);
    EXPECT_EQ(snapshot.rejected, 2u);
    EXPECT_FALSE(host->basicAck("q", "two")); // A ready message cannot be acknowledged.
    EXPECT_FALSE(host->basicAck("q", "missing"));
    ASSERT_TRUE(host->basicAck("q", "one"));
    EXPECT_FALSE(host->basicAck("q", "one"));
    ASSERT_TRUE(publish("three"));
    EXPECT_EQ(stats().total, 2u);
    EXPECT_EQ(stats().rejected, 2u);
}

TEST_F(CapacityTest, ExplicitZeroAndMissingLimitAreUnlimited) {
    ASSERT_TRUE(declare(0));
    ASSERT_TRUE(host->declareQueue("default", false, false, false, Args{}));
    for (int i = 0; i < 100; ++i) {
        ASSERT_TRUE(publish(std::to_string(i)));
        ASSERT_TRUE(publish(std::to_string(i), false, "default"));
    }
    EXPECT_EQ(stats().capacity, 0u);
    EXPECT_EQ(stats().total, 100u);
    EXPECT_EQ(stats("default").total, 100u);
    EXPECT_EQ(stats("default").rejected, 0u);
}

TEST_F(CapacityTest, RejectsInvalidAndOverflowingLimitsWithoutCreatingQueue) {
    const std::vector<std::string> invalid = {
        "", "-1", "+1", " 1", "1 ", "1.0", "1x", "0x10", "one", "\n1",
        "184467440737095516160000000000", std::string("1\0", 2),
        std::to_string(std::numeric_limits<size_t>::max()) + "0"
    };
    for (const auto &value : invalid) {
        Args args;
        args["x-max-length"] = value;
        EXPECT_FALSE(host->declareQueue("invalid", true, false, false, args)) << value;
        EXPECT_FALSE(host->existsQueue("invalid"));
        bitmq::QueueStats snapshot;
        EXPECT_FALSE(host->queueStats("invalid", snapshot));
        EXPECT_FALSE(fs::exists(directory / "messages" / "invalid.mqd"));
    }
}

TEST_F(CapacityTest, AcceptsLeadingZerosAndLargestRepresentableLimit) {
    Args args;
    args["x-max-length"] = "0001";
    ASSERT_TRUE(host->declareQueue("q", false, false, false, args));
    EXPECT_EQ(stats().capacity, 1u);
    args["x-max-length"] = std::to_string(std::numeric_limits<size_t>::max());
    ASSERT_TRUE(host->declareQueue("max", false, false, false, args));
    EXPECT_EQ(stats("max").capacity, std::numeric_limits<size_t>::max());
}

TEST_F(CapacityTest, RedeclarationRequiresTheSameCompleteDefinition) {
    Args args;
    args["x-max-length"] = "2";
    args["label"] = "sample";
    ASSERT_TRUE(host->declareQueue("q", true, false, false, args));
    ASSERT_TRUE(publish("one", true));
    EXPECT_TRUE(host->declareQueue("q", true, false, false, args));
    EXPECT_FALSE(host->declareQueue("q", false, false, false, args));
    EXPECT_FALSE(host->declareQueue("q", true, true, false, args));
    EXPECT_FALSE(host->declareQueue("q", true, false, true, args));
    args["x-max-length"] = "3";
    EXPECT_FALSE(host->declareQueue("q", true, false, false, args));
    args["x-max-length"] = "2";
    args["label"] = "changed";
    EXPECT_FALSE(host->declareQueue("q", true, false, false, args));
    EXPECT_EQ(stats().capacity, 2u);
    EXPECT_EQ(stats().total, 1u);
}

TEST_F(CapacityTest, ActiveIdsMustBeUniqueButCanBeReusedAfterAck) {
    ASSERT_TRUE(declare(3));
    ASSERT_TRUE(publish("same"));
    EXPECT_FALSE(publish("same"));
    ASSERT_NE(host->basicConsume("q"), nullptr);
    EXPECT_FALSE(publish("same"));
    EXPECT_EQ(stats().total, 1u);
    EXPECT_EQ(stats().rejected, 0u); // This counter reports only capacity rejections.
    ASSERT_TRUE(host->basicAck("q", "same"));
    EXPECT_TRUE(publish("same"));
    EXPECT_EQ(stats().total, 1u);
}

TEST_F(CapacityTest, MissingAndEmptyPropertiesGenerateDistinctMessageIds) {
    ASSERT_TRUE(declare(3));
    ASSERT_TRUE(publish(""));
    ASSERT_TRUE(publish(""));
    ASSERT_TRUE(host->basicPublish("q", nullptr, "no-properties"));
    std::unordered_set<std::string> ids;
    for (int i = 0; i < 3; ++i) {
        auto msg = host->basicConsume("q");
        ASSERT_NE(msg, nullptr);
        EXPECT_FALSE(msg->payload().properties().id().empty());
        EXPECT_TRUE(ids.insert(msg->payload().properties().id()).second);
    }
    EXPECT_EQ(stats().unacked, 3u);
    EXPECT_EQ(stats().total, 3u);
}

TEST_F(CapacityTest, DurabilityCountIncludesReadyAndUnackedPersistentMessages) {
    ASSERT_TRUE(declare(3, true));
    ASSERT_TRUE(publish("persistent", true));
    ASSERT_TRUE(publish("transient"));
    ASSERT_TRUE(host->basicPublish("q", nullptr, "default-durable"));
    EXPECT_EQ(stats().durable, 2u);
    ASSERT_NE(host->basicConsume("q"), nullptr);
    EXPECT_EQ(stats().durable, 2u);
    EXPECT_EQ(stats().unacked, 1u);
    ASSERT_TRUE(host->basicAck("q", "persistent"));
    EXPECT_EQ(stats().durable, 1u);
    EXPECT_EQ(stats().total, 2u);
}

TEST_F(CapacityTest, NonDurableQueueDowngradesPersistentMessages) {
    ASSERT_TRUE(declare(1));
    ASSERT_TRUE(publish("one", true));
    EXPECT_EQ(stats().durable, 0u);
    auto msg = host->basicConsume("q");
    ASSERT_NE(msg, nullptr);
    EXPECT_EQ(msg->payload().properties().delivery_mode(), bitmq::UNDURABLE);
}

TEST_F(CapacityTest, ConcurrentPublishersNeverExceedCapacity) {
    constexpr size_t capacity = 37;
    constexpr int workers = 8;
    constexpr int attempts = 100;
    ASSERT_TRUE(declare(capacity));
    std::atomic<size_t> accepted{0};
    std::vector<std::thread> threads;
    for (int worker = 0; worker < workers; ++worker) {
        threads.emplace_back([&, worker] {
            for (int i = 0; i < attempts; ++i) {
                if (publish(std::to_string(worker) + ":" + std::to_string(i))) ++accepted;
            }
        });
    }
    for (auto &thread : threads) thread.join();
    EXPECT_EQ(accepted.load(), capacity);
    const auto snapshot = stats();
    EXPECT_EQ(snapshot.total, capacity);
    EXPECT_EQ(snapshot.ready, capacity);
    EXPECT_EQ(snapshot.rejected, workers * attempts - capacity);
}

TEST_F(CapacityTest, ConcurrentSnapshotsRemainConsistentDuringConsumeAndAck) {
    ASSERT_TRUE(declare(1000));
    for (int i = 0; i < 1000; ++i) ASSERT_TRUE(publish(std::to_string(i)));
    std::atomic<bool> done{false};
    std::atomic<bool> consumer_ok{true};
    std::thread consumer([&] {
        while (auto msg = host->basicConsume("q")) {
            if (!host->basicAck("q", msg->payload().properties().id())) consumer_ok = false;
            std::this_thread::yield();
        }
        done = true;
    });
    do {
        const auto snapshot = stats();
        EXPECT_LE(snapshot.total, snapshot.capacity);
        EXPECT_LE(snapshot.unacked, 1u);
    } while (!done.load());
    consumer.join();
    EXPECT_TRUE(consumer_ok.load());
    EXPECT_EQ(stats().total, 0u);
}

TEST_F(CapacityTest, DurableRecoveryRestoresLimitAndRedeliversUnackedMessages) {
    ASSERT_TRUE(declare(2, true));
    ASSERT_TRUE(publish("one", true));
    ASSERT_TRUE(publish("two", true));
    ASSERT_NE(host->basicConsume("q"), nullptr);
    EXPECT_FALSE(publish("three", true));
    restart();
    const auto snapshot = stats();
    EXPECT_EQ(snapshot.capacity, 2u);
    EXPECT_EQ(snapshot.total, 2u);
    EXPECT_EQ(snapshot.ready, 2u);
    EXPECT_EQ(snapshot.unacked, 0u);
    EXPECT_EQ(snapshot.durable, 2u);
    EXPECT_EQ(snapshot.rejected, 0u);
    EXPECT_FALSE(publish("three", true));
    auto msg = host->basicConsume("q");
    ASSERT_NE(msg, nullptr);
    EXPECT_EQ(msg->payload().properties().id(), "one");
    ASSERT_TRUE(host->basicAck("q", "one"));
    EXPECT_TRUE(publish("three", true));
    restart();
    EXPECT_EQ(stats().total, 2u);
    EXPECT_EQ(host->basicConsume("q")->payload().properties().id(), "two");
    EXPECT_EQ(host->basicConsume("q")->payload().properties().id(), "three");
}

TEST_F(CapacityTest, RecoveryKeepsExistingMessagesAboveTheLimit) {
    ASSERT_TRUE(declare(0, true));
    for (int i = 0; i < 3; ++i) ASSERT_TRUE(publish(std::to_string(i), true));
    host.reset();
    // Simulate a migrated database with a newly configured lower limit.
    bitmq::SqliteHelper database((directory / "metadata.db").string());
    ASSERT_TRUE(database.open());
    ASSERT_TRUE(database.exec("UPDATE queue_table SET args='x-max-length=2&' WHERE name='q';", nullptr, nullptr));
    database.close();
    restart();
    EXPECT_EQ(stats().capacity, 2u);
    EXPECT_EQ(stats().total, 3u);
    EXPECT_FALSE(publish("new", true));
    ASSERT_NE(host->basicConsume("q"), nullptr);
    ASSERT_TRUE(host->basicAck("q", "0"));
    EXPECT_FALSE(publish("new", true)); // Exactly at the limit is still full.
    ASSERT_NE(host->basicConsume("q"), nullptr);
    ASSERT_TRUE(host->basicAck("q", "1"));
    EXPECT_TRUE(publish("new", true));
}

TEST_F(CapacityTest, FailedDurableAckKeepsTheMessageAndCapacityForRetry) {
    ASSERT_TRUE(declare(1, true));
    ASSERT_TRUE(publish("one", true));
    auto msg = host->basicConsume("q");
    ASSERT_NE(msg, nullptr);
    const auto file = directory / "messages" / "q.mqd";
    const auto saved = directory / "messages" / "q.saved";
    fs::rename(file, saved); // A deterministic I/O error, including when run as root.
    EXPECT_FALSE(host->basicAck("q", "one"));
    EXPECT_EQ(msg->payload().valid(), "1");
    EXPECT_EQ(stats().unacked, 1u);
    EXPECT_EQ(stats().durable, 1u);
    EXPECT_EQ(stats().total, 1u);
    EXPECT_FALSE(publish("two", true));
    fs::rename(saved, file);
    ASSERT_TRUE(host->basicAck("q", "one"));
    EXPECT_EQ(stats().total, 0u);
    EXPECT_TRUE(publish("two", true));
}

TEST_F(CapacityTest, MissingAndDeletedQueuesReportFailureAndCanBeRecreated) {
    bitmq::QueueStats snapshot;
    snapshot.capacity = 99;
    EXPECT_FALSE(host->queueStats("missing", snapshot));
    EXPECT_EQ(snapshot.capacity, 99u);
    EXPECT_FALSE(publish("one", false, "missing"));
    EXPECT_FALSE(host->basicAck("missing", "one"));
    EXPECT_EQ(host->basicConsume("missing"), nullptr);
    ASSERT_TRUE(declare(1));
    ASSERT_TRUE(publish("one"));
    EXPECT_FALSE(publish("two"));
    host->deleteQueue("q");
    EXPECT_FALSE(host->queueStats("q", snapshot));
    ASSERT_TRUE(declare(2));
    EXPECT_EQ(stats().capacity, 2u);
    EXPECT_EQ(stats().total, 0u);
    EXPECT_EQ(stats().rejected, 0u);
}

TEST_F(CapacityTest, RecoveryRejectsTruncatedLogWithoutReplacingIt) {
    ASSERT_TRUE(declare(2, true));
    ASSERT_TRUE(publish("one", true));
    host.reset();
    const auto file = directory / "messages" / "q.mqd";
    {
        std::ofstream stream(file, std::ios::binary | std::ios::app);
        stream.put('x'); // An incomplete native-size record header.
    }
    const auto size = fs::file_size(file);
    EXPECT_THROW(restart(), std::runtime_error);
    EXPECT_EQ(fs::file_size(file), size);
}

TEST_F(CapacityTest, FailedCompactionPreservesTheOriginalFile) {
    ASSERT_TRUE(declare(2, true));
    ASSERT_TRUE(publish("one", true));
    host.reset();
    const auto file = directory / "messages" / "q.mqd";
    const auto original_size = fs::file_size(file);
    const auto temporary = directory / "messages" / "q.mqd.tmp";
    fs::create_directory(temporary); // The temporary output cannot be opened as a file.
    EXPECT_THROW(restart(), std::runtime_error);
    EXPECT_EQ(fs::file_size(file), original_size);
    fs::remove(temporary);
    restart();
    EXPECT_EQ(stats().total, 1u);
    EXPECT_EQ(host->basicConsume("q")->payload().properties().id(), "one");
}

TEST_F(CapacityTest, RuntimeCompactionUpdatesOffsetsForSubsequentAcks) {
    ASSERT_TRUE(declare(2002, true));
    for (int i = 0; i < 2002; ++i) ASSERT_TRUE(publish(std::to_string(i), true));
    const auto file = directory / "messages" / "q.mqd";
    const auto original_size = fs::file_size(file);
    // Removing more than half of > 2000 records triggers compaction.
    for (int i = 0; i < 1002; ++i) {
        auto msg = host->basicConsume("q");
        ASSERT_NE(msg, nullptr);
        ASSERT_EQ(msg->payload().properties().id(), std::to_string(i));
        ASSERT_TRUE(host->basicAck("q", std::to_string(i)));
    }
    EXPECT_LT(fs::file_size(file), original_size);
    EXPECT_EQ(stats().total, 1000u);
    auto msg = host->basicConsume("q");
    ASSERT_NE(msg, nullptr);
    ASSERT_EQ(msg->payload().properties().id(), "1002");
    ASSERT_TRUE(host->basicAck("q", "1002"));
    restart();
    EXPECT_EQ(stats().total, 999u);
    EXPECT_EQ(stats().durable, 999u);
    EXPECT_EQ(host->basicConsume("q")->payload().properties().id(), "1003");
}

TEST_F(CapacityTest, InitializationAndPublicationCannotOverwriteEachOther) {
    const auto path = (directory / "isolated-messages").string();
    {
        bitmq::MessageManager manager(path);
        ASSERT_TRUE(manager.initQueueMessage("race", 1000));
        for (int i = 0; i < 100; ++i) ASSERT_TRUE(manager.insert("race", nullptr, "old", true));
    }
    bitmq::MessageManager manager(path);
    std::atomic<bool> start{false};
    std::atomic<bool> recovered{false};
    std::atomic<size_t> accepted{0};
    std::thread initialize([&] {
        while (!start.load()) std::this_thread::yield();
        recovered = manager.initQueueMessage("race", 1000);
    });
    std::thread producer([&] {
        start = true;
        for (int i = 0; i < 300; ++i) {
            if (manager.insert("race", nullptr, "new", false)) ++accepted;
            std::this_thread::yield();
        }
    });
    initialize.join();
    producer.join();
    ASSERT_TRUE(recovered.load());
    bitmq::QueueStats snapshot;
    ASSERT_TRUE(manager.queueStats("race", snapshot));
    EXPECT_EQ(snapshot.total, 100u + accepted.load());
    EXPECT_EQ(snapshot.durable, 100u);
}
} // namespace

int main(int argc, char *argv[]) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
