# BitMQ / message-queue

一个用于学习与面试展示的 C++ 消息队列项目：使用 Muduo 处理 TCP 连接，Protobuf 定义自有协议，SQLite 保存交换机、队列和绑定关系，每个队列使用 `.mqd` 文件保存持久化消息。支持 direct / fanout / topic 路由、轮询消费者、自动确认与手动 ACK。

它不是 RabbitMQ，也不兼容 AMQP；当前是单进程、单虚拟主机的教学实现。

**详细面试资料：[`docs/INTERVIEW_GUIDE.md`](docs/INTERVIEW_GUIDE.md)**，包含题目、答案、源码对应位置和追问。

## 这次扩展了什么

### 1. 队列容量限制与发布背压

声明队列时通过 `args["x-max-length"]` 指定容量，达到容量后拒绝新消息，保留已有消息。

- 参数只接受非空的十进制数字串；负数、空白、浮点数、非数字以及超过本机 `size_t` 的值都被拒绝。
- 缺省或 `"0"` 表示不限制；`"0002"` 可以解析为 2。
- **容量占用 = ready + unacked**。消息投递给消费者后仍占容量，ACK 成功才释放。
- 容量判断与插入使用同一把队列锁，多线程发布不能绕过上限。
- 同名队列重复声明时必须使用完全相同的定义，包括参数字符串；不能靠重复声明在线修改容量。即使 `"2"` 和 `"02"` 数值相同，也不算相同声明。
- 持久化队列的容量随 SQLite 参数恢复。恢复出来的消息即使超过容量也会保留，直到消费后低于上限才允许新发布。
- 空消息 ID 会自动生成；同队列中尚未 ACK 的活动 ID 不允许重复。ACK 后该 ID 可以再次使用，因此这不是业务幂等或历史去重。

客户端 `basicPublish(...)` 现在返回 `bool`，满队列、交换机不存在、没有路由命中、活动 ID 重复、落盘失败等情况可返回 `false`；原来不接收返回值的调用仍然可以编译。

一次发布可能命中多个队列：每个队列独立接收，只要一个队列失败，整体返回 `false`，已经成功的队列不会回滚。返回值没有细分失败原因。请求超时或连接中断也会返回 `false`，此时服务端是否已执行是未知的；不能把 `false` 当作可以无条件重试的承诺。

### 2. 队列状态查询

新增 `queueStatsRequest` 和 `basicCommonResponse.queue_stats` 字段；客户端使用 `channel->queueStats(name, stats)` 获取服务端在同一队列锁内读取的快照。

| 字段 | 含义 |
| --- | --- |
| `ready` | 等待投递的消息数 |
| `unacked` | 已取出、等待 ACK 的消息数 |
| `total` | 当前存活消息数，等于 `ready + unacked` |
| `durable` | 当前存活且持久化的消息数，包括 ready 和 unacked 中的持久化消息 |
| `capacity` | 配置容量，0 表示无限制 |
| `rejected` | 此队列本次运行期间因容量已满而拒绝的发布次数；重建/重启后归零，不包含重复 ID 或 I/O 失败 |

`QueueStats.total` 与历史内部接口 `MessageManager::total_count()` 的意义不同：后者仍表示当前文件中的历史持久化记录数，包含尚未压缩的删除记录。

### 3. 支持扩展所需的链路与存储修复

- 无消费者时先保留 ready 消息；订阅成功后按 ready 快照投递积压。
- 投递任务捕获 Host / ConsumerManager，推送回调捕获连接、codec 和 channel ID，避免依赖发布 Channel 的裸 `this` 生命周期。
- 客户端在发起订阅前安装回调，防止积压消息先到而找不到本地消费者。
- 客户端请求有 5 秒响应等待期限，断连唤醒等待者，丢弃超时后的迟到响应；首次建立 TCP 连接的等待仍没有期限。订阅或取消订阅超时时会保留本地回调，因为服务端结果未知；调用者应显式取消或关闭该信道来收束状态，不能立即假定订阅不存在。
- 队列声明参数改为复制，避免 `swap` 意外清空调用者参数；Channel 析构不再进行阻塞网络请求，显式关闭会先取消订阅。
- 持久化 ACK 失败时保留内存记录，不错误释放容量。
- 恢复检查记录长度、Protobuf 解析结果、有效标志和活动 ID；损坏记录会导致恢复失败，而不是作为空队列覆盖。
- 文件压缩使用临时文件成功写入后 `rename` 替换源文件，移除了“先删除源文件”的窗口。没有增加 `fsync`，不能宣称断电安全。
- 修复 Release 构建中把数据库初始化放在 `assert(...)` 内、从而被 `NDEBUG` 删除的问题。

## 目录与数据流

```text
mqclient/   SDK、发布/消费示例、queue_stats_client
mqserver/   Broker、Channel、VirtualHost、各类 Manager、路由与投递
mqcommon/   .proto 协议、日志、文件/SQLite 工具、线程池
mqtest/     核心测试、容量与投递回归、Linux TCP 冒烟测试
mqthird/    打包的 Protobuf 源码、Muduo 头文件/源码压缩包/历史静态库
cmake/      离线依赖构建、网络目标、隔离测试工作目录
scripts/    TCP 冒烟测试启动器
mqdemo/     各依赖的学习示例
mqtestlittle/ 算法及零散练习，不纳入正式构建
```

```mermaid
flowchart LR
    P[Producer SDK] --> C[TCP / Protobuf codec]
    C --> B[Broker / Channel]
    B --> R[Exchange + Binding + Router]
    R --> Q[QueueMessage: capacity check]
    Q --> M[ready messages]
    Q --> D[durable .mqd file]
    M --> S[DeliveryDispatcher]
    S --> U[unacked messages]
    S --> K[Consumer SDK]
    K --> A[ACK]
    A --> U
    A --> D
```

## 构建与测试

推荐使用新增的 CMake 构建入口，需要 CMake 3.20+、支持 C++17 的编译器、SQLite3 开发文件和线程库。默认从仓库自带的 `protobuf-all-3.20.2.tar.gz` 编译 Protobuf 和其中附带的 GoogleTest，不需要在线拉取这两个依赖；首次构建会花几分钟。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j4
ctest --test-dir build --output-on-failure
```

构建会在 `build/generated/` 同时生成两个 `.proto` 的 C++ 文件，确保 protoc 与运行库版本一致；不使用仓库历史遗留的 `mqcommon/mq_msg.pb.*`。如使用系统 Protobuf，可指定 `-DBITMQ_USE_BUNDLED_PROTOBUF=OFF`，需要系统提供匹配版本的 protoc 与 Protobuf C++ 库；GoogleTest 缺失时仍自动使用本地归档中的源码。

测试各自在 `build/test-runs/<测试名>/` 中运行，测试启动器会清理该专属目录。不会使用真实服务的数据目录。原有测试中依赖遗留 SQLite 数据和始终返回 0 的问题已整理；`mq_msgtest` 仍按整套用例顺序执行，其余新增测试不依赖历史运行结果。

### 本次验证记录

2026-09-30，在 macOS / AppleClang 16 环境验证：

- Debug、Release（业务代码 `-O3 -DNDEBUG`）均通过 **10 套、45 项 GoogleTest 用例**。
- 容量专项 20 项，覆盖并发发布、统计一致性、重启恢复、非法配置、重复 ID、ACK I/O 失败和运行中 GC 后的偏移更新。
- 服务端、3 个示例客户端、TCP 测试客户端及 codec，共 6 个网络编译检查目标通过。
- Linux/Muduo TCP 冒烟测试已实现并接入 CTest，但本机没有运行 Linux 网络服务，**尚未执行真实 TCP 集成验证**。

### Linux 服务端与客户端

网络部分需要 **Linux、Boost 头文件、zlib、适配当前架构的 Muduo 库**。仓库中的历史 `.a` 为 Linux 构建产物，不能直接在 macOS 链接；在不同 Linux 架构或工具链上也可能需要从 `mqthird/muduo-master.zip` 重新构建 Muduo。

```bash
cmake -S . -B build-linux -DCMAKE_BUILD_TYPE=Debug \
  -DBITMQ_BUILD_NETWORK=ON \
  -DBITMQ_MUDUO_ROOT=/path/to/muduo-prefix
cmake --build build-linux -j4
ctest --test-dir build-linux --output-on-failure
```

`muduo-prefix` 需要包含 `include/muduo/` 和 `lib/libmuduo_net.a`、`lib/libmuduo_base.a`。配置网络目标后，CTest 会增加 `mq_networktest`，通过 Python3 启动一个独立临时 Broker，验证真实 TCP 链路上的容量拒绝、状态查询、晚订阅积压投递、手动 ACK 释放容量及不存在队列响应。

分别在终端中运行：

```bash
./build-linux/mq_server                         # 默认 8085，数据目录 ./data/
./build-linux/publish_client
./build-linux/queue_stats_client queue2
./build-linux/consume_client queue2
```

Broker 也支持 `./build-linux/mq_server 8086 ./data-test`；现有示例客户端和状态查询 CLI 固定连接 `127.0.0.1:8085`，使用其他端口时可通过 SDK 的 `Connection(host, port, worker)` 自行配置。

macOS 可执行全部核心测试。额外配置 `-DBITMQ_CHECK_NETWORK_SYNTAX=ON` 并提供 Boost 头文件，可对服务端、客户端和 codec 进行编译检查；它不链接或运行 Muduo，不等价于 TCP 集成测试。

## 容量与查询使用示例

以下代码在已创建 `bitmq::Channel::ptr channel` 后执行：

```cpp
google::protobuf::Map<std::string, std::string> exchangeArgs;
if (!channel->declareExchange("orders", bitmq::DIRECT, true, false, exchangeArgs)) {
    throw std::runtime_error("declare exchange failed");
}

google::protobuf::Map<std::string, std::string> queueArgs;
queueArgs["x-max-length"] = "1000";
if (!channel->declareQueue("orders.worker", true, false, false, queueArgs) ||
    !channel->queueBind("orders", "orders.worker", "created")) {
    throw std::runtime_error("declare or bind queue failed");
}

bitmq::BasicProperties properties;
properties.set_id(bitmq::UUIDHelper::uuid());
properties.set_delivery_mode(bitmq::DURABLE);
properties.set_routing_key("created");
bool accepted = channel->basicPublish("orders", &properties, "order-1001");
if (!accepted) {
    // 告知上层失败；结合业务幂等处理，不要忙循环无条件重试。
}

bitmq::QueueStatsInfo stats;
if (channel->queueStats("orders.worker", stats)) {
    std::cout << "ready=" << stats.ready()
              << " unacked=" << stats.unacked()
              << " rejected=" << stats.rejected() << '\n';
}
```

为了观察满队列，可将容量改为 2，先不启动消费者，连续发布三条不同 ID 的消息；前两条成功，第三条失败，快照应为 `ready=2, unacked=0, total=2, rejected=1`。手动 ACK 消费者收取消息后，容量仍被占用；处理并 ACK 后才能继续发布。

## 扩展优先级与目前边界

| 后续方向 | 要解决的问题 | 设计重点 |
| --- | --- | --- |
| NACK、连接断开重投、消费者归属 | 消费者崩溃后 unacked 长期滞留 | delivery tag、owner、状态机、重投次数、重复处理 |
| 消费预取与字节限额 | 消息条数上限不能严格限制内存，快队列可能淹没慢消费者 | per-consumer prefetch、单消息大小、累计字节、任务队列限额 |
| 重试队列 / TTL / 死信队列 | 毒消息、延时与失败隔离 | 过期时钟、退避、持久化重试信息、死信路由 |
| 更可靠的磁盘日志 | 部分写、断电、文件超大与格式兼容 | 固定端序长度、校验和、64位偏移、分段、fsync策略与WAL |
| 结构化发布结果 | fanout部分成功只能返回bool | 每队列结果、错误码、幂等键与重试协议 |
| 参数化SQL与输入校验 | 目前元数据SQL是字符串拼接，队列名还用于文件路径 | prepared statement、名称/路径校验、鉴权与隔离 |
| 多节点高可用 | 单机故障、机器容量限制 | 分片、复制、一致性、主从切换、重平衡 |

目前没有端到端 exactly-once、事务性多队列发布、完整的断线自动重投、鉴权/TLS、集群复制和性能基准。`exclusive` / `auto_delete` 只是保存的配置字段，尚无完整生命周期语义。文件格式仍使用本机 `size_t` 记录长度和 Protobuf 的 `uint32` 偏移，跨架构与超大日志仍有限制。面试中应结合文档讲清楚这些取舍，不应把教学实现描述为生产级 MQ。
