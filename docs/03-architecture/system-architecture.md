# DKVStore 系统架构设计

| 项目 | 内容 |
|---|---|
| Document ID | DKV-ARCH-001 |
| Version | 1.0 |
| Status | Draft |
| Project | DKVStore |
| Based on | DKV-PM-001、DKV-REQ-001 |
| Language | C++17 |
| Platform | Linux |

## 1. 文档目的

本文档定义 DKVStore V1.0 的整体系统架构、模块职责、线程模型、请求处理流程、存储并发策略和持久化方案。

本文档是后续详细设计、接口设计、开发任务拆分和代码评审的架构依据。

如果实现过程中需要改变本文档确定的核心技术决策，必须先提出架构决策记录（ADR），经批准后再实施。

## 2. 系统概述

DKVStore 是一个基于 C++17 和 Linux 的单机 Key-Value 存储服务。

V1.0 采用 Client/Server 架构，通过 TCP 提供 KV 操作接口，支持：

- SET：写入或覆盖 Key-Value。
- GET：读取 Value。
- DEL：删除 Key。
- EXISTS：检查 Key 是否存在。

系统需要支持二进制安全的数据读写、并发客户端访问、WAL 持久化以及服务重启后的数据恢复。

### 2.1 V1.0 架构原则

1. 优先保证数据正确性和持久化语义。
2. 模块职责清晰，降低模块之间的耦合。
3. 网络 IO 不得阻塞 Reactor Worker。
4. 所有协议和存储数据均使用明确长度，不依赖 C 字符串终止符。
5. 关键资源具有明确的所有权和生命周期。
6. 先建立可测试、可验证的基础实现，再进行性能优化。
7. 不为未经验证的性能指标提前引入复杂机制。

## 3. 总体架构

系统采用分层模块化架构。

```text
              +----------------------+
              |        Client        |
              +----------+-----------+
                         |
                      TCP Socket
                         |
              +----------v-----------+
              |      Network         |
              | Acceptor + Workers   |
              | epoll LT / TCP IO    |
              +----------+-----------+
                         |
              +----------v-----------+
              |       Protocol       |
              | Framing / Encoding   |
              | Decoding / Validation|
              +----------+-----------+
                         |
              +----------v-----------+
              |        Service       |
              | Request Dispatch     |
              | Response Generation  |
              +----------+-----------+
                         |
              +----------v-----------+
              |       Command        |
              | SET / GET / DEL      |
              | EXISTS               |
              +----------+-----------+
                         |
              +----------v-----------+
              |        Storage       |
              | In-memory KV Engine |
              | Concurrent Access    |
              +----------+-----------+
                         |
              +----------v-----------+
              |      Persistence     |
              | WAL / Recovery       |
              +----------------------+
```

Common 模块为其他模块提供公共基础能力，包括错误码、状态类型、日志、配置和 Buffer 等。

### 3.1 模块依赖方向

模块之间遵循单向依赖，避免循环依赖。

- Common：提供基础类型和公共工具。
- Protocol：依赖 Common。
- Persistence：依赖 Common。
- Storage：依赖 Common 和 Persistence。
- Command：依赖 Common 和 Storage。
- Service：负责请求调度，依赖 Protocol、Command 和 Common。
- Network：负责连接管理和数据收发，依赖 Protocol、Service 和 Common。

具体接口以各模块详细设计文档为准。

## 4. 模块职责

### 4.1 Common

负责公共基础设施：

- ErrorCode 和 Status。
- 日志接口。
- 配置读取。
- Buffer 和字节序处理。
- 公共工具函数。

要求：

- 不包含业务逻辑。
- 不依赖其他业务模块。
- 公共接口明确内存所有权和生命周期。

### 4.2 Protocol

负责网络协议的编码、解码和校验。

主要职责：

- 请求帧解析。
- 响应帧编码。
- 操作类型识别。
- 长度字段校验。
- 非法协议检测。
- 二进制数据处理。

Protocol 不负责执行 KV 操作，也不直接访问 Storage。

### 4.3 Storage

负责内存 KV 数据管理。

V1.0 默认使用：

`std::unordered_map<std::string, std::string>`

主要职责：

- SET、GET、DEL、EXISTS。
- 并发访问控制。
- 与 Persistence 协作完成写入持久化。
- 管理 Key 和 Value 的生命周期。

Storage 不负责 TCP 连接管理和网络协议解析。

### 4.4 Persistence

负责数据持久化和恢复。

V1.0 使用 Write-Ahead Log（WAL）。

主要职责：

- WAL 文件创建和打开。
- WAL 记录追加。
- 持久化同步。
- WAL 记录校验。
- 服务启动时的数据恢复。
- 异常记录处理。

Persistence 不负责网络请求和客户端连接。

### 4.5 Command

负责将操作请求映射为 Storage 操作。

支持：

- SET
- GET
- DEL
- EXISTS

Command 不负责网络 IO 和协议帧解析。

### 4.6 Service

负责请求处理调度。

主要职责：

- 接收已解析的请求。
- 调用对应 Command。
- 组织响应。
- 处理业务层错误。
- 保持请求和响应之间的关联关系。

### 4.7 Network

负责 TCP Server 的网络通信。

主要职责：

- 创建监听 Socket。
- 接收客户端连接。
- 管理客户端连接。
- 接收和发送数据。
- 处理非阻塞 IO。
- 将完整请求交给上层处理。

Network 不直接操作底层 KV 容器和 WAL 文件。

## 5. 网络架构

### 5.1 线程模型

V1.0 采用：

**一个 Acceptor + 固定数量 Reactor Worker。**

Acceptor 负责监听连接和接受新客户端连接。

Worker 负责管理分配给自己的客户端连接，并处理对应连接的网络 IO。

Worker 数量由配置决定，必须具有明确的默认值。

### 5.2 IO 模型

使用：

- Non-blocking Socket。
- epoll。
- Level Triggered（LT，水平触发）。

V1.0 不使用 EPOLLET 和 EPOLLONESHOT。

选择 LT 的原因是降低事件驱动网络模型的实现复杂度，优先保证正确性。

### 5.3 连接所有权

每个客户端连接在分配后，由一个 Worker 独占管理。

该 Worker 负责：

- 该连接的 epoll 事件。
- 接收缓冲区。
- 发送缓冲区。
- 请求帧解析状态。
- 连接关闭和资源释放。

其他 Worker 不得同时操作该连接的 IO 状态。

### 5.4 IO 处理要求

必须正确处理：

- 部分接收（partial recv）。
- 部分发送（partial send）。
- EAGAIN 和 EWOULDBLOCK。
- EINTR。
- 客户端主动断开。
- 异常连接关闭。
- 不完整协议帧。
- 多个协议帧连续到达。

Reactor Worker 不得执行可能无限期阻塞的网络 IO。

存储写操作涉及 `fdatasync()`，可能产生磁盘等待。V1.0 暂不引入独立存储线程池，但必须明确记录该操作可能影响 Worker 响应延迟，并在后续性能测试中评估。

## 6. 请求协议架构

### 6.1 基本要求

V1.0 使用自定义二进制 TCP 协议。

协议必须包含明确的帧边界信息，使接收端能够从 TCP 字节流中识别完整请求。

协议设计必须支持：

- 二进制 Key。
- 二进制 Value。
- Value 为空。
- Key 和 Value 中包含 `\0`。
- 部分帧接收。
- 多帧连续接收。
- 非法长度检测。

### 6.2 长度限制

遵循 PRD 中的限制：

| 项目 | 最大长度 |
|---|---:|
| Key | 1 MiB |
| Value | 16 MiB |
| 请求数据 | 17 MiB + 协议头 |

具体字段宽度、字节序、Magic、Version、Opcode、Request ID 和响应格式，在 Protocol Design 文档中确定。

### 6.3 协议校验

收到请求后，必须依次检查：

1. 协议头是否完整。
2. Magic 和 Version 是否合法。
3. Opcode 是否支持。
4. 长度字段是否合法。
5. Key 和 Value 是否超过限制。
6. 请求帧是否完整。

不得在完成长度合法性检查前，根据不可信长度字段分配大块内存。

非法请求应返回明确错误或按照协议设计关闭连接，不得导致越界访问或未定义行为。

## 7. 请求处理流程

一次完整请求的处理过程：

1. Client 通过 TCP 发送请求。
2. Acceptor 接受连接，并将连接分配给 Worker。
3. Worker 通过 epoll 获取连接可读事件。
4. Worker 从 Socket 接收数据。
5. Protocol 解析字节流并检查协议合法性。
6. 完整请求交给 Service。
7. Service 根据 Opcode 调用对应 Command。
8. Command 调用 Storage。
9. Storage 执行数据操作，必要时调用 Persistence。
10. Service 生成响应。
11. Worker 将响应写入发送缓冲区。
12. Worker 通过非阻塞 Socket 发送响应。
13. Client 接收并解析响应。

网络层必须保证不完整请求不会被提前交给业务层。

## 8. KV 操作与并发控制

### 8.1 内存数据结构

V1.0 使用：

`std::unordered_map<std::string, std::string>`

Key 和 Value 均使用 `std::string` 保存字节序列，不得使用 `strlen`、`strcpy` 等依赖字符串终止符的方式处理业务数据。

### 8.2 并发控制

V1.0 使用一个全局：

`std::shared_mutex`

锁策略：

| 操作 | 锁类型 |
|---|---|
| GET | shared lock |
| EXISTS | shared lock |
| SET | unique lock |
| DEL | unique lock |

写操作持有独占锁期间，完成 WAL 追加、持久化同步和内存数据更新。

该策略保证 V1.0 的内存状态与持久化操作具有明确的串行化顺序。

其代价是写操作同步刷盘期间，其他读写操作可能等待。

V1.0 接受这一性能取舍，后续根据 Benchmark 结果决定是否引入分片锁或其他并发结构。

### 8.3 SET 流程

1. 校验 Key 和 Value。
2. 获取全局独占锁。
3. 向 WAL 追加 SET 记录。
4. 调用 `fdatasync()`。
5. 更新内存 Hash Table。
6. 释放锁。
7. 返回成功响应。

必须遵守先持久化、后更新内存、最后返回成功的顺序。

### 8.4 GET 流程

1. 校验 Key。
2. 获取共享锁。
3. 查询 Hash Table。
4. 如果不存在，返回 NOT_FOUND。
5. 如果存在，复制或安全取得 Value。
6. 释放锁。
7. 返回结果。

不得在释放锁后继续访问可能已经失效的容器内部引用。

### 8.5 DEL 流程

1. 校验 Key。
2. 获取全局独占锁。
3. 检查 Key 是否存在。
4. 如果不存在，返回 NOT_FOUND。
5. 向 WAL 追加 DELETE 记录。
6. 调用 `fdatasync()`。
7. 从内存 Hash Table 删除 Key。
8. 释放锁。
9. 返回成功响应。

该行为遵循 PRD 中 DEL 的语义。

### 8.6 EXISTS 流程

1. 校验 Key。
2. 获取共享锁。
3. 查询 Hash Table。
4. 返回存在或不存在的结果。
5. 释放锁。

## 9. WAL 持久化架构

### 9.1 基本原则

WAL（Write-Ahead Log）是 V1.0 的持久化基础。

所有成功的写操作必须先写入 WAL 并完成持久化同步，然后才能更新内存状态并向客户端返回成功。

### 9.2 写入流程

```text
Client Request
      |
      v
Storage Operation
      |
      v
Acquire Exclusive Lock
      |
      v
Append WAL Record
      |
      v
fdatasync()
      |
      v
Update In-memory Hash Table
      |
      v
Release Lock
      |
      v
Return Success
```

V1.0 不使用 Group Commit，每次写操作单独执行 `fdatasync()`。

### 9.3 WAL 记录

WAL 至少需要支持：

- SET 记录。
- DELETE 记录。

记录格式必须具有明确的长度字段和完整性校验机制。

具体记录头、字段布局、版本号、序列化方式和校验算法由 Persistence Design 文档确定。

架构建议使用 CRC32C 进行记录完整性校验。

### 9.4 WAL 写入异常

详细设计必须覆盖：

- `write()` 部分写入。
- `write()` 返回 EINTR。
- 磁盘空间不足。
- 文件写入失败。
- `fdatasync()` 失败。
- WAL 文件打开失败。

持久化失败时，不得向客户端返回写入成功。

对于无法确定 WAL 状态的写入或同步失败，Storage 必须进入明确的错误状态，避免继续执行可能破坏数据一致性的写操作。

具体错误状态、服务是否停止接收请求以及恢复方式，在 Persistence Design 中定义。

### 9.5 WAL 恢复

服务启动时：

1. 打开 WAL 文件。
2. 从文件起始位置顺序读取。
3. 解析记录。
4. 校验记录长度和完整性。
5. 按顺序重放合法记录。
6. 重建内存 Hash Table。
7. 恢复完成后才开放网络服务。

恢复规则：

- 文件尾部存在不完整记录时，允许按照详细设计定义的安全规则截断到最后一条完整记录。
- WAL 中间记录出现 checksum 损坏时，必须 fail-fast，不得静默跳过。
- 不得在恢复失败时以空数据库状态继续提供服务。

## 10. 启动与关闭生命周期

### 10.1 启动顺序

```text
Process Start
     |
     v
Load Configuration
     |
     v
Initialize Logger
     |
     v
Initialize Persistence
     |
     v
Recover WAL
     |
     v
Initialize Storage
     |
     v
Initialize Network
     |
     v
Start Acceptor and Workers
     |
     v
Service Ready
```

服务必须在 WAL 恢复成功之后才开始接受客户端请求。

### 10.2 关闭顺序

1. 停止接受新连接。
2. 通知 Worker 停止处理新请求。
3. 处理或关闭已有连接。
4. 等待 Worker 退出。
5. 释放网络资源。
6. 关闭持久化文件。
7. 释放其他公共资源。
8. 进程退出。

关闭过程必须避免线程仍在访问已经释放的对象。

具体信号处理、超时和未完成请求的处理策略由 Operations 和详细设计文档补充。

## 11. 错误处理与日志

系统必须使用统一错误码和状态类型。

至少支持：

- OK
- INVALID_ARGUMENT
- INVALID_PROTOCOL
- NOT_FOUND
- KEY_TOO_LARGE
- VALUE_TOO_LARGE
- REQUEST_TOO_LARGE
- IO_ERROR
- STORAGE_ERROR
- INTERNAL_ERROR

错误处理原则：

1. 错误必须具有明确的来源和语义。
2. 不得吞掉关键 IO 错误。
3. 不得将持久化失败包装成成功。
4. 网络错误、协议错误、存储错误应能够区分。
5. 关键生命周期和持久化事件必须记录日志。
6. 日志不得输出完整的敏感业务数据。

## 12. 测试架构

测试分为三个层次。

### 12.1 单元测试

覆盖：

- Common 基础类型。
- Buffer。
- Protocol 编码和解码。
- 协议边界和非法输入。
- Storage 基础操作。
- 并发读写。
- WAL 编码、写入和读取。
- WAL 恢复。

### 12.2 集成测试

覆盖：

- TCP Client/Server 通信。
- SET、GET、DEL、EXISTS 完整流程。
- 多客户端并发访问。
- 部分接收和部分发送。
- 非法协议请求。
- 服务重启后的数据恢复。
- WAL 尾部不完整记录。
- WAL 中间损坏。
- 持久化失败场景。

### 12.3 性能测试

使用 Google Benchmark 或独立 Benchmark 程序测量：

- SET 延迟和吞吐量。
- GET 延迟和吞吐量。
- DEL 延迟和吞吐量。
- 不同数据规模下的性能。
- 并发客户端下的性能。
- WAL 持久化对写操作的影响。

性能数据必须记录测试环境、数据规模、并发数和测试方法。

## 13. 技术选型

| 领域 | 技术 |
|---|---|
| 编程语言 | C++17 |
| 操作系统 | Linux |
| 构建系统 | CMake |
| 构建工具 | Ninja |
| 网络 API | POSIX Socket |
| IO 多路复用 | epoll LT |
| 并发 | std::thread |
| 读写锁 | std::shared_mutex |
| 内存 KV 容器 | std::unordered_map |
| 持久化 | WAL |
| 持久化同步 | fdatasync |
| 单元测试 | GoogleTest |
| 性能测试 | Google Benchmark |
| 代码格式 | clang-format |

## 14. V1.0 非目标

以下能力不属于 V1.0 必须交付范围：

- 分布式集群。
- 数据分片和副本复制。
- 事务。
- TTL。
- Pub/Sub。
- Lua 脚本。
- 多数据库。
- Snapshot 和 Checkpoint。
- Group Commit。
- 向量检索。
- Semantic Cache。
- RAG。
- 自定义 HashTable 强制接入核心请求路径。
- 自定义 SkipList、RBTree 强制接入核心请求路径。
- LRU 强制接入核心请求路径。
- 内存池强制接入核心请求路径。

这些能力可以在后续阶段独立设计和实现，不得影响 V1.0 的基本正确性和交付范围。

## 15. 后续演进方向

V1.0 完成后，可以根据测试和性能数据逐步演进：

1. 引入 Snapshot / Checkpoint，缩短恢复时间。
2. 引入 Group Commit，提高写入吞吐量。
3. 优化锁粒度，降低全局锁竞争。
4. 研究内存池和内存分配优化。
5. 实现独立的 HashTable、SkipList、RBTree。
6. 实现 LRU 缓存。
7. 引入分布式复制和数据分片。
8. 扩展向量检索和 Semantic Cache 等能力。

所有演进必须通过独立需求、设计和测试验证，不得直接改变 V1.0 的既定语义。

## 16. 架构约束与变更管理

以下内容属于核心架构决策：

- C++17 和 Linux 平台。
- Acceptor + 固定 Worker 线程模型。
- Non-blocking Socket + epoll LT。
- 每个连接由一个 Worker 独占管理。
- 全局 std::shared_mutex 并发策略。
- WAL 先持久化、后更新内存。
- 每次写操作执行 fdatasync。
- WAL 恢复成功后才开放服务。

如果需要改变上述决策，必须：

1. 说明当前方案存在的问题。
2. 提出替代方案。
3. 分析正确性、复杂度和性能影响。
4. 创建 ADR。
5. 获得批准后再修改实现和相关文档。

未经批准，Agent 不得擅自改变核心架构。

## 17. 文档状态

当前版本定义 V1.0 的总体架构。

后续需要补充的详细设计文档：

- Protocol Design
- Storage Design
- Persistence Design
- Network Design
- Common Module Design
- Testing Strategy

这些文档应在对应模块开始实现前完成必要设计。
