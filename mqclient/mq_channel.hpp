#ifndef __M_CHANNEL_H__
#define __M_CHANNEL_H__
#include "muduo/net/TcpConnection.h"
#include "muduo/proto/codec.h"
#include "muduo/proto/dispatcher.h"
#include "../mqcommon/mq_logger.hpp"
#include "../mqcommon/mq_helper.hpp"
#include "mq_msg.pb.h"
#include "mq_proto.pb.h"
#include "mq_consumer.hpp"
#include <iostream>
#include <mutex>
#include <condition_variable>
#include <unordered_map>
#include <unordered_set>
#include <chrono>

namespace bitmq {
    typedef std::shared_ptr<google::protobuf::Message> MessagePtr;
    using ProtobufCodecPtr = std::shared_ptr<ProtobufCodec>;
    using basicConsumeResponsePtr = std::shared_ptr<basicConsumeResponse>;
    using basicCommonResponsePtr = std::shared_ptr<basicCommonResponse>;
    class Channel {
        public:
            using ptr = std::shared_ptr<Channel>;
            Channel(const muduo::net::TcpConnectionPtr& conn, const ProtobufCodecPtr& codec):
                _cid(UUIDHelper::uuid()), _conn(conn), _codec(codec) {}
            ~Channel() = default;
            std::string cid() { return _cid; }
            bool openChannel() {
                std::string rid = UUIDHelper::uuid();
                openChannelRequest req; 
                req.set_rid(rid);
                req.set_cid(_cid);
                sendRequest(req);
                basicCommonResponsePtr resp = waitResponse(rid);
                return resp->ok();
            }
            void closeChannel() {
                basicCancel();
                std::string rid = UUIDHelper::uuid();
                closeChannelRequest req; 
                req.set_rid(rid);
                req.set_cid(_cid);
                sendRequest(req);
                waitResponse(rid);
                return ;
            }
            bool declareExchange(
                const std::string &name,
                ExchangeType type, 
                bool durable, 
                bool auto_delete,
                google::protobuf::Map<std::string, std::string> &args) {
                //构造一个声明虚拟机的请求对象，
                std::string rid = UUIDHelper::uuid();
                declareExchangeRequest req;
                req.set_rid(rid);
                req.set_cid(_cid);
                req.set_exchange_name(name);
                req.set_exchange_type(type);
                req.set_durable(durable);
                req.set_auto_delete(auto_delete);
                *req.mutable_args() = args;
                //然后向服务器发送请求
                sendRequest(req);
                //等待服务器的响应
                basicCommonResponsePtr resp = waitResponse(rid);
                //返回
                return resp->ok();
            }
            void deleteExchange(const std::string &name) {
                std::string rid = UUIDHelper::uuid();
                deleteExchangeRequest req;
                req.set_rid(rid);
                req.set_cid(_cid);
                req.set_exchange_name(name);
                sendRequest(req);
                waitResponse(rid);
                return ;
            }

            bool declareQueue(
                const std::string &qname, 
                bool qdurable, 
                bool qexclusive,
                bool qauto_delete,
                google::protobuf::Map<std::string, std::string> &qargs) {
                std::string rid = UUIDHelper::uuid();
                declareQueueRequest req;
                req.set_rid(rid);
                req.set_cid(_cid);
                req.set_queue_name(qname);
                req.set_durable(qdurable);
                req.set_auto_delete(qauto_delete);
                req.set_exclusive(qexclusive);
                *req.mutable_args() = qargs;
                sendRequest(req);
                basicCommonResponsePtr resp = waitResponse(rid);
                return resp->ok();
            }
            void deleteQueue(const std::string &qname) {
                std::string rid = UUIDHelper::uuid();
                deleteQueueRequest req;
                req.set_rid(rid);
                req.set_cid(_cid);
                req.set_queue_name(qname);
                sendRequest(req);
                waitResponse(rid);
                return ;
            }

            bool queueBind(
                const std::string &ename, 
                const std::string &qname, 
                const std::string &key) {
                std::string rid = UUIDHelper::uuid();
                queueBindRequest req;
                req.set_rid(rid);
                req.set_cid(_cid);
                req.set_exchange_name(ename);
                req.set_queue_name(qname);
                req.set_binding_key(key);
                sendRequest(req);
                basicCommonResponsePtr resp = waitResponse(rid);
                return resp->ok();
            }
            void queueUnBind(const std::string &ename, const std::string &qname) {
                std::string rid = UUIDHelper::uuid();
                queueUnBindRequest req;
                req.set_rid(rid);
                req.set_cid(_cid);
                req.set_exchange_name(ename);
                req.set_queue_name(qname);
                sendRequest(req);
                waitResponse(rid);
                return ;
            }

            bool basicPublish(
                const std::string &ename,
                const BasicProperties *bp,
                const std::string &body) {
                std::string rid = UUIDHelper::uuid();
                basicPublishRequest req;
                req.set_rid(rid);
                req.set_cid(_cid);
                req.set_body(body);
                req.set_exchange_name(ename);
                if (bp != nullptr) {
                    req.mutable_properties()->set_id(bp->id());
                    req.mutable_properties()->set_delivery_mode(bp->delivery_mode());
                    req.mutable_properties()->set_routing_key(bp->routing_key());
                }
                sendRequest(req);
                return waitResponse(rid)->ok();
            }

            bool basicAck(const std::string &msgid) {
                auto consumer = currentConsumer();
                if (!consumer) {
                    DLOG("消息确认时，找不到消费者信息！");
                    return false;
                }
                std::string rid = UUIDHelper::uuid();
                basicAckRequest req;
                req.set_rid(rid);
                req.set_cid(_cid);
                req.set_queue_name(consumer->qname);
                req.set_message_id(msgid);
                sendRequest(req);
                return waitResponse(rid)->ok();
            }
            
            bool basicCancel() {
                std::lock_guard<std::mutex> operation(_subscription_mutex);
                auto consumer = currentConsumer();
                if (!consumer) {
                    return true;
                }
                std::string rid = UUIDHelper::uuid();
                basicCancelRequest req;
                req.set_rid(rid);
                req.set_cid(_cid);
                req.set_queue_name(consumer->qname);
                req.set_consumer_tag(consumer->tag);
                sendRequest(req);
                bool received = false;
                auto response = waitResponse(rid, &received);
                if (!received) return false; // Keep the callback while cancellation is uncertain.
                std::lock_guard<std::mutex> lock(_mutex);
                if (_consumer == consumer) _consumer.reset();
                return response->ok();
            }

            bool basicConsume(
                const std::string &consumer_tag,
                const std::string &queue_name,
                bool auto_ack,
                const ConsumerCallback &cb) {
                std::lock_guard<std::mutex> operation(_subscription_mutex);
                // Install the callback before the request: backlog may arrive
                // immediately after the subscription response on another thread.
                auto consumer = std::make_shared<Consumer>(consumer_tag, queue_name, auto_ack, cb);
                {
                    std::lock_guard<std::mutex> lock(_mutex);
                    if (_consumer) return false;
                    _consumer = consumer;
                }
                std::string rid = UUIDHelper::uuid();
                basicConsumeRequest req;
                req.set_rid(rid);
                req.set_cid(_cid);
                req.set_queue_name(queue_name);
                req.set_consumer_tag(consumer_tag);
                req.set_auto_ack(auto_ack);
                sendRequest(req);
                bool received = false;
                basicCommonResponsePtr resp = waitResponse(rid, &received);
                if (resp->ok() == false) {
                    DLOG("添加订阅失败！");
                    // A timeout does not prove the broker rejected the subscription.
                    // Preserve its callback until an explicit cancel/close resolves it.
                    if (received) {
                        std::lock_guard<std::mutex> lock(_mutex);
                        if (_consumer == consumer) _consumer.reset();
                    }
                    return false;
                }
                return true;
            }
            bool queueStats(const std::string &queue_name, QueueStatsInfo &stats) {
                queueStatsRequest req;
                req.set_rid(UUIDHelper::uuid());
                req.set_cid(_cid);
                req.set_queue_name(queue_name);
                sendRequest(req);
                auto response = waitResponse(req.rid());
                stats.Clear();
                if (!response->ok() || !response->has_queue_stats()) return false;
                stats = response->queue_stats();
                return true;
            }
        public:   
            //连接收到基础响应后，向hash_map中添加响应
            void putBasicResponse(const basicCommonResponsePtr& resp) {
                std::unique_lock<std::mutex> lock(_mutex);
                if (!_pending.count(resp->rid())) return; // Discard late replies.
                _basic_resp.insert(std::make_pair(resp->rid(), resp));
                _cv.notify_all();
            }
            
            //连接收到消息推送后，需要通过信道找到对应的消费者对象，通过回调函数进行消息处理
            void consume(const basicConsumeResponsePtr& resp) {
                auto consumer = currentConsumer();
                if (!consumer) {
                    DLOG("消息处理时，未找到订阅者信息！");
                    return;
                }
                if (consumer->tag != resp->consumer_tag()) {
                    DLOG("收到的推送消息中的消费者标识，与当前信道消费者标识不一致！");
                    return ;
                }
                consumer->callback(resp->consumer_tag(), resp->mutable_properties(), resp->body());
            }
            void disconnected() {
                std::lock_guard<std::mutex> lock(_mutex);
                _disconnected = true;
                _cv.notify_all();
            }
        private:
            Consumer::ptr currentConsumer() {
                std::lock_guard<std::mutex> lock(_mutex);
                return _consumer;
            }
            template <typename Request>
            void sendRequest(const Request &request) {
                {
                    std::lock_guard<std::mutex> lock(_mutex);
                    _pending.insert(request.rid());
                }
                _codec->send(_conn, request);
            }
            basicCommonResponsePtr waitResponse(const std::string &rid, bool *received = nullptr) {
                std::unique_lock<std::mutex> lock(_mutex);
                _cv.wait_for(lock, std::chrono::seconds(5), [&rid, this](){
                    return _disconnected || _basic_resp.find(rid) != _basic_resp.end();
                });
                _pending.erase(rid);
                auto it = _basic_resp.find(rid);
                if (received) *received = it != _basic_resp.end();
                if (it == _basic_resp.end()) {
                    auto failure = std::make_shared<basicCommonResponse>();
                    failure->set_rid(rid);
                    failure->set_cid(_cid);
                    failure->set_ok(false); // A timeout has an unknown server outcome.
                    return failure;
                }
                auto response = it->second;
                _basic_resp.erase(it);
                return response;
            }
        private:
            std::string _cid;
            muduo::net::TcpConnectionPtr _conn;
            ProtobufCodecPtr _codec;
            Consumer::ptr _consumer;
            std::mutex _subscription_mutex;
            std::mutex _mutex;
            std::condition_variable _cv;
            bool _disconnected = false;
            std::unordered_set<std::string> _pending;
            std::unordered_map<std::string, basicCommonResponsePtr> _basic_resp;
    };

    class ChannelManager {
        public:
            using ptr = std::shared_ptr<ChannelManager>;
            ChannelManager(){}
            Channel::ptr create(const muduo::net::TcpConnectionPtr &conn, 
                const ProtobufCodecPtr &codec) {
                std::unique_lock<std::mutex> lock(_mutex);
                auto channel = std::make_shared<Channel>(conn, codec);
                _channels.insert(std::make_pair(channel->cid(), channel));
                return channel;
            }
            void remove(const std::string &cid) {
                std::unique_lock<std::mutex> lock(_mutex);
                _channels.erase(cid);
            }
            Channel::ptr get(const std::string &cid) {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _channels.find(cid);
                if (it == _channels.end()) {
                    return Channel::ptr();
                }
                return it->second;
            }
            void disconnected() {
                std::lock_guard<std::mutex> lock(_mutex);
                for (auto &entry : _channels) entry.second->disconnected();
            }
        private:
            std::mutex _mutex;
            std::unordered_map<std::string, Channel::ptr> _channels;
    };
}


#endif