#ifndef __M_MSG_H__
#define __M_MSG_H__
#include "../mqcommon/mq_logger.hpp"
#include "../mqcommon/mq_helper.hpp"
#include "mq_msg.pb.h"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <unordered_map>
#include <unordered_set>
#include <mutex>
#include <memory>
#include <list>
#include <stdexcept>

namespace bitmq {
    #define DATAFILE_SUBFIX ".mqd"
    #define TMPFILE_SUBFIX ".mqd.tmp"
    using MessagePtr = std::shared_ptr<bitmq::Message>;

    struct QueueStats {
        size_t ready = 0;
        size_t unacked = 0;
        size_t durable = 0;
        size_t total = 0;       // Current ready + unacked, not historical disk records.
        size_t capacity = 0;    // 0 means unlimited.
        uint64_t rejected = 0;  // Capacity rejections since queue creation/recovery.
    };

    class MessageMapper {
        public:
            MessageMapper(const std::string &basedir, const std::string &qname):
                _qname(qname) {
                std::string directory = basedir.empty() ? "./" : basedir;
                if (directory.back() != '/') directory.push_back('/');
                _datafile = directory + qname + DATAFILE_SUBFIX;
                _tmpfile = directory + qname + TMPFILE_SUBFIX;
                if (!FileHelper(directory).exists()) {
                    const bool created = FileHelper::createDirectory(directory);
                    if (!created) throw std::runtime_error("Cannot create queue directory: " + directory);
                }
                if (!createMsgFile()) throw std::runtime_error("Cannot create message file: " + _datafile);
            }
            bool createMsgFile() {
                if (FileHelper(_datafile).exists()) return true;
                return FileHelper::createFile(_datafile);
            }
            void removeMsgFile() {
                FileHelper::removeFile(_datafile);
                FileHelper::removeFile(_tmpfile);
            }
            bool insert(MessagePtr &msg) {
                return insert(_datafile, msg);
            }
            bool remove(MessagePtr &msg) {
                // Keep the in-memory payload unchanged until the disk write succeeds.
                Message::Payload deleted = msg->payload();
                deleted.set_valid("0");
                const std::string body = deleted.SerializeAsString();
                if (body.size() != msg->length()) {
                    DLOG("删除消息失败：序列化长度发生变化！");
                    return false;
                }
                if (!FileHelper(_datafile).write(body.c_str(), msg->offset(), body.size())) {
                    DLOG("向队列数据文件写入删除标记失败！");
                    return false;
                }
                msg->mutable_payload()->set_valid("0");
                return true;
            }
            bool gc(std::list<MessagePtr> &result) {
                std::list<MessagePtr> loaded;
                if (!load(loaded)) return false;
                if (!FileHelper::createFile(_tmpfile)) return false;
                for (auto &msg : loaded) {
                    if (!insert(_tmpfile, msg)) {
                        FileHelper::removeFile(_tmpfile);
                        return false;
                    }
                }
                // POSIX rename replaces the old file atomically. Never delete it first.
                if (!FileHelper(_tmpfile).rename(_datafile)) return false;
                result.swap(loaded);
                return true;
            }
            std::list<MessagePtr> gc() {
                std::list<MessagePtr> result;
                gc(result);
                return result;
            }
        private:
            bool load(std::list<MessagePtr> &result) {
                FileHelper helper(_datafile);
                if (!helper.exists()) return false;
                size_t offset = 0;
                const size_t fsize = helper.size();
                std::unordered_set<std::string> ids;
                while (offset < fsize) {
                    size_t msg_size = 0;
                    if (fsize - offset < sizeof(size_t) ||
                        !helper.read(reinterpret_cast<char *>(&msg_size), offset, sizeof(size_t))) {
                        return false;
                    }
                    offset += sizeof(size_t);
                    if (msg_size == 0 || msg_size > fsize - offset ||
                        msg_size > std::numeric_limits<uint32_t>::max() ||
                        offset > std::numeric_limits<uint32_t>::max()) {
                        return false;
                    }
                    std::string body(msg_size, '\0');
                    if (!helper.read(&body[0], offset, msg_size)) return false;
                    MessagePtr msg = std::make_shared<Message>();
                    if (!msg->mutable_payload()->ParseFromString(body)) return false;
                    msg->set_offset(static_cast<uint32_t>(offset));
                    msg->set_length(static_cast<uint32_t>(msg_size));
                    offset += msg_size;
                    if (msg->payload().valid() == "0") continue;
                    const auto &id = msg->payload().properties().id();
                    // Refuse ambiguous/corrupt logs before replacing the original file.
                    if (msg->payload().valid() != "1" || id.empty() || !ids.insert(id).second) {
                        return false;
                    }
                    result.push_back(msg);
                }
                return true;
            }
            bool insert(const std::string &filename, MessagePtr &msg) {
                const std::string body = msg->payload().SerializeAsString();
                FileHelper helper(filename);
                const size_t fsize = helper.size();
                const size_t msg_size = body.size();
                if (msg_size > std::numeric_limits<uint32_t>::max() ||
                    fsize > std::numeric_limits<uint32_t>::max() - sizeof(size_t)) return false;
                if (!helper.write(reinterpret_cast<const char *>(&msg_size), fsize, sizeof(size_t))) {
                    return false;
                }
                if (!helper.write(body.c_str(), fsize + sizeof(size_t), body.size())) return false;
                msg->set_offset(static_cast<uint32_t>(fsize + sizeof(size_t)));
                msg->set_length(static_cast<uint32_t>(body.size()));
                return true;
            }
        private:
            std::string _qname;
            std::string _datafile;
            std::string _tmpfile;
    };

    class QueueMessage {
        public:
            using ptr = std::shared_ptr<QueueMessage>;
            QueueMessage(const std::string &basedir, const std::string &qname, size_t capacity = 0):
                _qname(qname), _capacity(capacity), _mapper(basedir, qname) {}
            bool recovery() {
                std::unique_lock<std::mutex> lock(_mutex);
                std::list<MessagePtr> recovered;
                if (_deleted || !_mapper.gc(recovered)) return false;
                _msgs.swap(recovered);
                _durable_msgs.clear();
                _waitack_msgs.clear();
                _active_ids.clear();
                for (auto &msg : _msgs) {
                    const auto &id = msg->payload().properties().id();
                    _durable_msgs.emplace(id, msg);
                    _active_ids.insert(id);
                }
                // Preserve every recovered message even if the configured limit is lower.
                _valid_count = _total_count = _msgs.size();
                _rejected = 0;
                return true;
            }
            bool insert(const BasicProperties *bp, const std::string &body, bool queue_is_durable) {
                MessagePtr msg = std::make_shared<Message>();
                msg->mutable_payload()->set_body(body);
                auto *properties = msg->mutable_payload()->mutable_properties();
                if (bp != nullptr) {
                    *properties = *bp;
                    if (!queue_is_durable) properties->set_delivery_mode(DeliveryMode::UNDURABLE);
                } else {
                    properties->set_delivery_mode(queue_is_durable ? DeliveryMode::DURABLE : DeliveryMode::UNDURABLE);
                }
                std::unique_lock<std::mutex> lock(_mutex);
                if (_deleted) return false;
                if (properties->id().empty()) {
                    do {
                        properties->set_id(UUIDHelper::uuid());
                    } while (_active_ids.count(properties->id()));
                }
                const std::string &id = properties->id();
                if (_active_ids.count(id)) return false;
                if (_capacity != 0 && _active_ids.size() >= _capacity) {
                    if (_rejected != std::numeric_limits<uint64_t>::max()) ++_rejected;
                    return false;
                }
                if (properties->delivery_mode() == DeliveryMode::DURABLE) {
                    msg->mutable_payload()->set_valid("1");
                    if (!_mapper.insert(msg)) return false;
                    ++_valid_count;
                    ++_total_count;
                    _durable_msgs.emplace(id, msg);
                }
                _active_ids.insert(id);
                _msgs.push_back(msg);
                return true;
            }
            MessagePtr front() {
                std::unique_lock<std::mutex> lock(_mutex);
                if (_deleted || _msgs.empty()) return MessagePtr();
                MessagePtr msg = _msgs.front();
                _msgs.pop_front();
                _waitack_msgs.emplace(msg->payload().properties().id(), msg);
                return msg;
            }
            bool remove(const std::string &msg_id) {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _waitack_msgs.find(msg_id);
                if (_deleted || it == _waitack_msgs.end()) return false;
                if (it->second->payload().properties().delivery_mode() == DeliveryMode::DURABLE) {
                    if (!_mapper.remove(it->second)) return false;
                    _durable_msgs.erase(msg_id);
                    --_valid_count;
                }
                _waitack_msgs.erase(it);
                _active_ids.erase(msg_id);
                gc();
                return true;
            }
            QueueStats stats() {
                std::unique_lock<std::mutex> lock(_mutex);
                QueueStats result;
                result.ready = _msgs.size();
                result.unacked = _waitack_msgs.size();
                result.durable = _durable_msgs.size();
                result.total = result.ready + result.unacked;
                result.capacity = _capacity;
                result.rejected = _rejected;
                return result;
            }
            size_t getable_count() { return stats().ready; }
            size_t durable_count() { return stats().durable; }
            size_t waitack_count() { return stats().unacked; }
            size_t total_count() {
                std::unique_lock<std::mutex> lock(_mutex);
                return _total_count;  // Retain the historical disk-record API for compatibility.
            }
            void clear() {
                std::unique_lock<std::mutex> lock(_mutex);
                _deleted = true; // Invalidate handles obtained before queue deletion.
                _mapper.removeMsgFile();
                _msgs.clear();
                _durable_msgs.clear();
                _waitack_msgs.clear();
                _active_ids.clear();
                _valid_count = _total_count = 0;
                _rejected = 0;
            }
        private:
            void gc() {
                if (_total_count <= 2000 || _valid_count >= (_total_count + 1) / 2) return;
                std::list<MessagePtr> msgs;
                if (!_mapper.gc(msgs)) return;
                for (auto &msg : msgs) {
                    auto it = _durable_msgs.find(msg->payload().properties().id());
                    if (it != _durable_msgs.end()) {
                        it->second->set_offset(msg->offset());
                        it->second->set_length(msg->length());
                    }
                }
                _valid_count = _total_count = msgs.size();
            }
        private:
            std::mutex _mutex;
            std::string _qname;
            const size_t _capacity;
            uint64_t _rejected = 0;
            size_t _valid_count = 0;
            size_t _total_count = 0;
            bool _deleted = false;
            MessageMapper _mapper;
            std::list<MessagePtr> _msgs;
            std::unordered_map<std::string, MessagePtr> _durable_msgs;
            std::unordered_map<std::string, MessagePtr> _waitack_msgs;
            std::unordered_set<std::string> _active_ids;
    };

    class MessageManager {
        public:
            using ptr = std::shared_ptr<MessageManager>;
            MessageManager(const std::string &basedir): _basedir(basedir) {}
            void clear() {
                std::unique_lock<std::mutex> lock(_mutex);
                for (auto &qmsg : _queue_msgs) qmsg.second->clear();
                _queue_msgs.clear();
            }
            bool initQueueMessage(const std::string &qname, size_t capacity = 0) {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _queue_msgs.find(qname);
                if (it != _queue_msgs.end()) return it->second->stats().capacity == capacity;
                auto qmp = std::make_shared<QueueMessage>(_basedir, qname, capacity);
                // Do not expose a handle whose recovery could overwrite newly published data.
                if (!qmp->recovery()) return false;
                _queue_msgs.emplace(qname, qmp);
                return true;
            }
            void destroyQueueMessage(const std::string &qname) {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _queue_msgs.find(qname);
                if (it == _queue_msgs.end()) return;
                // Finish file deletion before a new queue with this name can be initialized.
                it->second->clear();
                _queue_msgs.erase(it);
            }
            bool insert(const std::string &qname, BasicProperties *bp, const std::string &body, bool queue_is_durable) {
                auto qmp = find(qname);
                return qmp && qmp->insert(bp, body, queue_is_durable);
            }
            MessagePtr front(const std::string &qname) {
                auto qmp = find(qname);
                return qmp ? qmp->front() : MessagePtr();
            }
            bool ack(const std::string &qname, const std::string &msg_id) {
                auto qmp = find(qname);
                return qmp && qmp->remove(msg_id);
            }
            bool queueStats(const std::string &qname, QueueStats &result) {
                // Keep the manager lock until the snapshot is taken, making deletion atomic here.
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _queue_msgs.find(qname);
                if (it == _queue_msgs.end()) return false;
                result = it->second->stats();
                return true;
            }
            size_t getable_count(const std::string &qname) {
                auto qmp = find(qname);
                return qmp ? qmp->getable_count() : 0;
            }
            size_t total_count(const std::string &qname) {
                auto qmp = find(qname);
                return qmp ? qmp->total_count() : 0;
            }
            size_t durable_count(const std::string &qname) {
                auto qmp = find(qname);
                return qmp ? qmp->durable_count() : 0;
            }
            size_t waitack_count(const std::string &qname) {
                auto qmp = find(qname);
                return qmp ? qmp->waitack_count() : 0;
            }
        private:
            QueueMessage::ptr find(const std::string &qname) {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _queue_msgs.find(qname);
                return it == _queue_msgs.end() ? QueueMessage::ptr() : it->second;
            }
            std::mutex _mutex;
            std::string _basedir;
            std::unordered_map<std::string, QueueMessage::ptr> _queue_msgs;
    };
}
#endif
