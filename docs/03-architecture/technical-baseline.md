# DKVStore 技术基线

| 项目 | 内容 |
|---|---|
| Document ID | DKV-ARCH-002 |
| Version | 1.0 |
| Status | Approved |
| Project | DKVStore |
| Based on | DKV-PM-001、DKV-REQ-001、DKV-ARCH-001 |
| Language | C++17 |
| Platform | Linux |

## 1. 文档目的

本文档定义 DKVStore 项目的统一技术选型、工程规范和实现约束。

所有开发人员和 AI Agent 在开始开发前，必须阅读本文档以及项目相关需求和架构文档。

本文档用于：

- 统一开发环境和工具链。
- 统一编程语言和标准。
- 统一模块实现方式。
- 明确核心技术决策。
- 约束 Agent 的自主修改范围。
- 为代码评审和技术决策提供依据。

本文档中的核心技术决策未经批准不得擅自变更。

## 2. 开发环境

### 2.1 目标平台

- 操作系统：Linux。
- 架构：x86_64。
- 开发环境：WSL2 Ubuntu。
- 编程语言：C++17。

项目以 Linux 环境为主要开发和运行环境，不以 Windows 原生环境作为第一阶段目标平台。

### 2.2 工具链

| 工具 | 用途 |
|---|---|
| GCC / G++ | C++ 编译器 |
| CMake | 构建系统 |
| Ninja | 构建工具 |
| Git | 版本控制 |
| GDB | 调试 |
| clang-format | 代码格式化 |
| GoogleTest | 单元测试 |
| Google Benchmark | 性能测试 |

具体工具版本以项目实际开发环境为准。

## 3. 编程语言与标准

### 3.1 C++ 标准

统一使用 C++17。

CMake 中必须明确指定：

- CMAKE_CXX_STANDARD 为 17。
- CMAKE_CXX_STANDARD_REQUIRED 为 ON。
- CMAKE_CXX_EXTENSIONS 为 OFF。

不得为了使用某个新特性而擅自将项目升级到 C++20 或更高版本。

### 3.2 编程原则

1. 优先使用标准库提供的成熟能力。
2. 明确对象所有权和生命周期。
3. 优先使用 RAII 管理资源。
4. 避免不必要的裸指针所有权转移。
5. 避免未定义行为。
6. 处理所有可能失败的系统调用。
7. 接口应明确参数、返回值和错误语义。
8. 避免全局可变状态。
9. 不得通过忽略错误来简化实现。
10. 不得为了减少代码量牺牲正确性。

## 4. 构建系统

统一使用 CMake。

### 4.1 目录规范

- 公共头文件放在 `include/dkvstore/`。
- 实现文件放在 `src/`。
- 单元测试放在 `tests/unit/`。
- 集成测试放在 `tests/integration/`。
- 性能测试放在 `benchmarks/`。
- 示例程序放在 `examples/`。
- 辅助脚本放在 `scripts/`。

### 4.2 构建要求

构建必须支持 Debug 和 Release 两种配置。

推荐使用 Ninja 作为生成器。

开发阶段必须优先验证 Debug 构建。

构建系统必须能够分别构建：

- 核心库。
- 服务端程序。
- 客户端或测试客户端。
- 单元测试。
- 集成测试。
- Benchmark。

具体 Target 名称由 Bootstrap 阶段统一定义。

### 4.3 编译警告

开发阶段启用合理的编译警告。

至少关注：

- `-Wall`
- `-Wextra`
- `-Wpedantic`

不得通过全局关闭警告来掩盖实现问题。

## 5. 网络技术基线

### 5.1 网络 API

使用 Linux POSIX Socket API。

主要接口包括：

- socket
- bind
- listen
- accept / accept4
- connect
- recv
- send
- shutdown
- close

必须正确处理系统调用返回值和 errno。

### 5.2 IO 模型

统一使用：

- Non-blocking Socket。
- epoll。
- Level Triggered（LT，水平触发）。

V1.0 不使用：

- EPOLLET。
- EPOLLONESHOT。

### 5.3 线程模型

使用一个 Acceptor 加固定数量 Reactor Worker。

- Acceptor 负责监听和接受连接。
- Worker 负责处理分配给自己的连接。
- 一个连接只允许由一个 Worker 独占管理。
- Worker 数量通过配置控制。

不得在没有 ADR 批准的情况下改成其他线程模型。

### 5.4 IO 正确性

必须正确处理：

- partial recv。
- partial send。
- EINTR。
- EAGAIN。
- EWOULDBLOCK。
- 对端关闭连接。
- 异常连接。
- 不完整协议帧。
- 多帧连续到达。

不得假设一次 recv 就能读取完整请求，也不得假设一次 send 就能发送完整响应。

## 6. 协议与数据表示

### 6.1 二进制安全

Key 和 Value 均作为字节序列处理。

禁止依赖 C 字符串终止符处理业务数据。

不得使用以下方式处理可能包含任意二进制内容的 Key 或 Value：

- strlen。
- strcpy。
- strcmp。

应使用明确长度的字符串或字节缓冲区接口。

### 6.2 长度限制

遵循 PRD：

| 数据 | 限制 |
|---|---:|
| Key | 最大 1 MiB |
| Value | 最大 16 MiB |
| Request | 最大 17 MiB + 协议头 |

所有外部输入长度必须先校验，再执行内存分配和数据访问。

### 6.3 协议字段

协议字段宽度、字节序、Opcode、Request ID、错误响应格式等具体内容，由 Protocol Design 文档定义。

不得自行发明与已批准协议设计冲突的字段格式。

## 7. 存储技术基线

### 7.1 默认数据结构

V1.0 使用：

`std::unordered_map<std::string, std::string>`

作为核心内存 KV 容器。

优先保证正确性和可维护性，不在第一版核心请求路径中强制引入自定义容器。

### 7.2 并发控制

统一使用：

`std::shared_mutex`

采用全局读写锁策略：

| 操作 | 锁类型 |
|---|---|
| GET | shared lock |
| EXISTS | shared lock |
| SET | unique lock |
| DEL | unique lock |

### 7.3 锁边界

SET 和 DEL 的独占锁必须覆盖：

1. WAL 记录追加。
2. `fdatasync()`。
3. 内存 Hash Table 更新。

不得在 WAL 持久化尚未完成时提前更新内存并返回成功。

GET 和 EXISTS 在访问共享数据期间必须持有共享锁。

不得在释放锁之后继续访问已经失效的容器内部引用或指针。

### 7.4 第一版不强制接入的结构

以下数据结构允许独立实现、测试和 Benchmark，但不强制接入 V1.0 核心请求路径：

- 自定义 HashTable。
- SkipList。
- RBTree。
- LRU。
- Memory Pool。

## 8. 持久化技术基线

### 8.1 持久化方式

V1.0 使用 Write-Ahead Log（WAL）。

不使用数据库作为核心持久化实现。

### 8.2 写入顺序

统一采用：

1. 校验请求。
2. 获取 Storage 独占锁。
3. 追加 WAL 记录。
4. 调用 `fdatasync()`。
5. 更新内存数据。
6. 释放锁。
7. 返回成功。

任何写操作都不得违反该顺序。

### 8.3 Group Commit

V1.0 不实现 Group Commit。

每次写操作单独执行 `fdatasync()`。

### 8.4 WAL 完整性

WAL 记录必须具有明确长度和完整性校验机制。

架构建议使用 CRC32C。

具体 WAL 文件格式、记录格式、校验计算范围和恢复细节由 Persistence Design 文档定义。

### 8.5 恢复规则

- 服务启动时必须先恢复 WAL。
- 恢复完成之前不得开放网络服务。
- 尾部不完整记录按照详细设计规定的规则安全截断。
- 中间记录 checksum 损坏必须 fail-fast。
- 不得静默跳过损坏记录。
- 恢复失败不得以空数据库状态继续提供服务。

### 8.6 持久化失败

必须处理部分写入、系统调用中断、磁盘空间不足和 `fdatasync()` 失败。

对于无法确定 WAL 状态的写入或同步失败，必须阻止后续可能破坏数据一致性的写操作。

具体错误状态和服务处理策略由 Persistence Design 确定。

## 9. 代码规范

### 9.1 命名规范

统一使用以下命名风格：

| 类型 | 命名风格 | 示例 |
|---|---|---|
| 类和结构体 | PascalCase | StorageEngine |
| 函数和方法 | snake_case | get_value |
| 普通变量 | snake_case | request_size |
| 成员变量 | snake_case_ | data_map_ |
| 常量 | kPascalCase | kMaxKeySize |
| 枚举类型 | PascalCase | ErrorCode |
| 命名空间 | lowercase | dkvstore |

具体格式通过 `.clang-format` 统一约束。

### 9.2 头文件

- 头文件使用 `#pragma once`。
- 头文件只包含必要依赖。
- 优先使用前置声明减少编译依赖。
- 不得在头文件中引入不必要的实现细节。
- 公共接口应有必要注释。

### 9.3 资源管理

文件描述符、Socket、线程和互斥锁等资源必须具有明确的所有权。

优先通过 RAII 封装资源生命周期。

禁止出现：

- 重复 close。
- 资源泄漏。
- 对已关闭文件描述符继续操作。
- 线程尚未退出就销毁其依赖对象。
- 未定义的对象生命周期。

### 9.4 错误处理

统一使用项目定义的 ErrorCode 和 Status。

不得：

- 忽略关键错误。
- 用成功状态表示失败。
- 随意吞掉异常。
- 在错误发生后继续使用不确定状态的数据。

## 10. 测试规范

### 10.1 单元测试

使用 GoogleTest。

每个核心模块必须具有对应单元测试。

至少覆盖：

- 正常输入。
- 边界输入。
- 非法输入。
- 错误返回。
- 资源生命周期。
- 并发访问。

### 10.2 集成测试

验证完整系统行为：

- TCP Client/Server 通信。
- 四种 KV 操作。
- 多客户端并发。
- 二进制数据。
- 不完整网络数据。
- WAL 持久化。
- 服务重启恢复。
- 异常恢复场景。

### 10.3 性能测试

使用 Google Benchmark 或独立 Benchmark 程序。

性能优化必须有可复现的测试数据作为依据。

不得只凭主观判断声称某项实现性能更好。

### 10.4 测试要求

Agent 提交代码前必须：

1. 执行相关单元测试。
2. 执行相关集成测试（如果涉及）。
3. 执行构建。
4. 检查新增编译警告。
5. 汇报真实执行结果。

不得伪造测试结果，也不得将未执行的测试描述为通过。

## 11. Git 与版本控制规范

### 11.1 分支策略

当前阶段采用简化分支策略：

- `main`：稳定、可验证的版本。
- `feature/*`：功能开发分支。
- `bugfix/*`：缺陷修复分支。

开发任务原则上通过独立分支完成，验收后再合并到 main。

### 11.2 Commit Message

统一使用以下前缀：

| 类型 | 用途 |
|---|---|
| feat | 新功能 |
| fix | 缺陷修复 |
| test | 测试 |
| docs | 文档 |
| refactor | 重构 |
| build | 构建系统 |
| chore | 工程维护 |

示例：

`feat: implement in-memory storage engine`

`test: add storage unit tests`

`docs: add persistence design document`

### 11.3 提交要求

每次提交应：

- 只包含相关变更。
- 保持提交内容可理解。
- 不提交构建产物。
- 不提交临时调试文件。
- 不提交本地数据文件或敏感信息。

## 12. Agent 开发约束

所有 AI Agent 必须遵循以下规则。

### 12.1 开发前

必须先阅读：

1. `docs/01-project/project-charter.md`
2. `docs/02-requirements/PRD.md`
3. `docs/03-architecture/system-architecture.md`
4. `docs/03-architecture/technical-baseline.md`

还必须阅读当前任务对应的详细设计文档。

### 12.2 任务执行

Agent 必须：

1. 先理解任务目标。
2. 检查相关现有代码和接口。
3. 先提交实现计划。
4. 等待任务批准后开始修改。
5. 按任务范围实现。
6. 执行真实构建和测试。
7. 汇报文件变更和测试结果。

### 12.3 禁止事项

未经批准，Agent 不得：

- 改变核心架构。
- 改变网络线程模型。
- 改变协议格式。
- 改变 WAL 格式。
- 改变持久化顺序。
- 改变并发锁策略。
- 擅自升级 C++ 标准。
- 擅自增加第三方依赖。
- 删除已有测试以规避失败。
- 修改任务范围之外的模块。
- 伪造构建或测试结果。

### 12.4 发现设计问题

如果 Agent 发现现有设计存在问题，必须：

1. 停止相关实现。
2. 描述发现的问题。
3. 说明影响范围。
4. 提出替代方案。
5. 等待批准。

不得直接以个人判断替换已经批准的技术方案。

## 13. 技术决策变更管理

以下属于核心技术决策：

- C++17。
- Linux 平台。
- Acceptor + 固定 Worker。
- Non-blocking Socket + epoll LT。
- 每连接由一个 Worker 独占管理。
- 全局 `std::shared_mutex`。
- `std::unordered_map` 作为默认内存 KV 容器。
- WAL 先持久化、后更新内存。
- 每次写操作执行 `fdatasync()`。
- WAL 恢复成功后开放服务。

改变上述决策必须创建 ADR（Architecture Decision Record）。

ADR 至少包括：

- ADR 编号。
- 决策标题。
- 状态。
- 背景。
- 当前方案。
- 替代方案。
- 决策理由。
- 对系统的影响。
- 批准记录。

未经批准的 ADR 不得作为已生效的技术基线。

## 14. 参考文档

- `docs/01-project/project-charter.md`
- `docs/02-requirements/PRD.md`
- `docs/03-architecture/system-architecture.md`

后续详细设计文档包括：

- Protocol Design。
- Storage Design。
- Persistence Design。
- Network Design。
- Common Module Design。
- Testing Strategy。

## 15. 文档维护

本文档是项目技术基线。

当技术决策发生批准变更时，必须同步更新本文档和相关架构文档。

每次更新必须经过 Git 版本控制，保留变更历史。

