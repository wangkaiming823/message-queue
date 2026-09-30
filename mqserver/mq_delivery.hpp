#ifndef BITMQ_DELIVERY_HPP
#define BITMQ_DELIVERY_HPP

#include "mq_consumer.hpp"
#include "mq_host.hpp"

namespace bitmq {
// Keep delivery independent of the publisher channel's lifetime. Each task has
// a finite budget so a busy queue cannot occupy the worker indefinitely.
class DeliveryDispatcher {
public:
    static size_t consume(const VirtualHost::ptr& host,
                          const ConsumerManager::ptr& consumers,
                          const std::string& queue, size_t budget = 1) {
        size_t delivered = 0;
        while (delivered < budget) {
            auto consumer = consumers->choose(queue);
            if (!consumer) break;
            // Without a subscriber, messages must remain ready, not unacked.
            auto message = host->basicConsume(queue);
            if (!message) break;
            consumer->callback(consumer->tag, &message->payload().properties(),
                               message->payload().body());
            if (consumer->auto_ack) {
                host->basicAck(queue, message->payload().properties().id());
            }
            ++delivered;
        }
        return delivered;
    }
};
}
#endif
