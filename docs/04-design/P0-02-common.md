# P0-02 Common 基础模块

| 项目 | 内容 |
|---|---|
| Project | DKVStore |
| Task ID | P0-02 |
| Task Name | Common 基础模块 |
| Priority | P0 |
| Status | 已实现，待项目负责人验收 |
| Language | C++17 |
| Platform | Linux |

## 1. Task Objective

实现 DKVStore 第一阶段可复用的 Common 基础模块：

- 统一的错误码与状态对象。
- 同步、线程安全的日志接口。
- 以字符串保存、支持逐项校验的配置容器。
- 拥有内存、二进制安全的基本缓冲区。

本任务只实现上述基础能力，不引入业务模块、网络、持久化或协议逻辑。

## 2. Scope

### 2.1 Included

- `ErrorCode` 与 `Status`。
- `Logger`，含默认 stderr sink 与自定义 Sink 扩展点。
- `Configuration`，含默认值、覆盖值与逐项校验。
- `Buffer`，含自有存储、追加、扩容与二进制安全语义。
- 公共头文件、实现、CMake 目标与单元测试。
- 本设计文档。

### 2.2 Excluded

- Protocol、Storage、Network、Command、Service、Persistence、WAL。
- 字节序工具、通用字符串/时间工具等扩展。
- Configuration 的文件、环境变量、CLI 读取、热加载或类型化配置项。
- Logger 的文件 Sink、异步日志、轮转、时间戳、线程 ID、颜色或全局日志宏。
- Buffer 的读写游标、环形缓冲、零拷贝、内存池、小对象优化或网络收发集成。
- `Result<T>`、`Expected<T>`、异常包装框架、错误分类体系。
- 替换 Storage 现有的 `std::unordered_map<std::string, std::string>` 基线。
- Benchmark、集成测试、第三方日志/配置库，以及既有 bootstrap 代码与测试的重构。

## 3. ErrorCode / Status

### 3.1 ErrorCode

```cpp
enum class ErrorCode : std::uint16_t {
    kOk = 0,
    kInvalidArgument = 1,
    kInvalidProtocol = 2,
    kNotFound = 3,
    kKeyTooLarge = 4,
    kValueTooLarge = 5,
    kRequestTooLarge = 6,
    kIoError = 7,
    kStorageError = 8,
    kInternalError = 9,
};

std::string_view error_code_to_string(ErrorCode code) noexcept;
```

- 只保留 PRD 要求的 10 个错误码，数值稳定。
- `error_code_to_string` 返回大写下划线名称，例如 `INVALID_ARGUMENT`；未知数值返回 `UNKNOWN`。
- 枚举数值不是协议线格式；协议层后续必须显式定义映射。

### 3.2 Status

```cpp
class Status {
public:
    Status() = delete;

    static Status success() noexcept;
    static Status error(ErrorCode code, std::string_view message = {});

    bool ok() const noexcept;
    explicit operator bool() const noexcept;

    ErrorCode code() const noexcept;
    const std::string& message() const noexcept;
    std::string to_string() const;
};
```

- `ok()` 严格定义为 `code() == ErrorCode::kOk`。
- 不提供公开默认构造函数；通过 `success()` 或 `error()` 创建。
- `Status::error()` 将 `ErrorCode::kOk` 和未知枚举数值（例如 `static_cast<ErrorCode>(10)`、`0xFFFF`）归一化为 `kInternalError`，保留 `message`，返回失败状态；合法错误码保持原值。不会产生 `code == kOk` 且 `ok() == false` 的状态。
- `Status` 拥有消息副本；`message()` 返回借用引用，生命周期不超过 `Status` 对象。
- `to_string()` 返回 `CODE` 或 `CODE: message`。
- `Status` 不提供成员级修改接口；非 `const` 的 `Status` 对象仍可通过整体赋值改变其值。对同一个 `const Status` 的并发读取是安全的。

## 4. Logger

### 4.1 Interface

```cpp
enum class LogLevel {
    kDebug,
    kInfo,
    kWarn,
    kError,
};

class Logger {
public:
    using Sink = std::function<void(std::string_view line)>;

    explicit Logger(LogLevel min_level = LogLevel::kInfo,
                    Sink sink = {});

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    Logger(Logger&&) = delete;
    Logger& operator=(Logger&&) = delete;

    void set_min_level(LogLevel level);
    LogLevel min_level() const;

    void log(LogLevel level, std::string_view message) noexcept;
    void debug(std::string_view message) noexcept;
    void info(std::string_view message) noexcept;
    void warn(std::string_view message) noexcept;
    void error(std::string_view message) noexcept;
};
```

- 默认最低级别为 `LogLevel::kInfo`。
- 未传入 Sink（或传入空 Sink）时使用默认 stderr sink。
- 输出格式为 `[LEVEL] message\n`；每条记录一次 Sink 调用。
- 同步输出；不创建后台线程，不批量缓冲，不添加时间戳或线程 ID。
- 不提供全局单例或全局宏；由 composition root 持有并注入实例。
- Logger 不可复制、不可移动。

### 4.2 同步与写入

Logger 使用两层同步：

1. 实例级 mutex 保护 `min_level_`，并串行化同一实例的日志记录与级别设置；自定义 Sink 在该 mutex 内同步调用。
2. 默认 stderr sink 使用实现文件中的进程级共享 mutex。所有默认 sink 的 Logger 实例在写入单条完整记录并刷新时持有该 mutex，因此不同实例的记录不会交错。该保证仅覆盖 Logger 默认 sink，不覆盖进程内其他直接写 stderr 的代码。

默认 sink 由实现文件中的 `detail::write_stream_best_effort(FILE*, string_view)` 完成：在进程级 mutex 内用 `std::fwrite` 写入当前完整记录并检查返回值，只有完整写入后才调用 `std::fflush` 并检查其返回值。任一检查失败即放弃当前记录：不重试、不调用 `std::clearerr`、不切换到 stdout、不抛出异常。已经写入的前缀无法撤销，失败后可能留下截断记录；默认 sink 为 best-effort，不保证日志完整或持久。

默认 stderr sink 的写入是同步的。`std::fwrite` 与 `std::fflush` 在 stderr 由阻塞型流或设备承载时可能阻塞当前线程；Logger 不提供非阻塞写入保证。写入或刷新失败后，stderr 可能保留错误指示（error indicator）；Logger 不调用 `std::clearerr`，也不负责恢复或清理 stream 状态。后续日志调用是否成功以及如何失败，由底层 `FILE` stream 的状态、缓冲模式和 libc 行为决定。

该共享写入函数由生产默认 sink 与单元测试共同调用，声明在非公共内部头文件 `src/common/logger_internal.h` 中，不替代公共 Logger API，也不复制另一套 test-only 实现。

所有日志入口均声明为 `noexcept`，并在内部捕获格式化、加锁和 Sink 异常；日志失败只丢弃当前记录，不向业务调用方传播，也不改变业务操作结果或返回的 `Status`。

### 4.3 自定义 Sink 的线程安全语义

- 同一 Logger 实例的自定义 Sink 由实例 mutex 串行调用。
- 不同 Logger 实例共享同一个自定义 Sink 对象时，Logger 不识别该共享关系，不提供跨实例锁；Sink 必须自行保证线程安全。
- 默认 stderr sink 的进程级 mutex 不用于自定义 Sink。
- Sink 收到的 `string_view` 仅在本次回调期间有效，不能保存视图本身。
- 多个 Logger 实例一起使用时，Sink 内部若需同步，必须避免形成跨实例锁顺序环。

### 4.4 Sink 重入与跨实例调用限制

**硬性约束：自定义 Logger Sink 不得同步调用任何 Logger 实例的接口。**

该限制同时覆盖：

- 当前正在执行 Sink 的 Logger 实例；
- 其他任意 Logger 实例；
- `log`、`debug`、`info`、`warn`、`error`、`set_min_level`、`min_level`，以及任何未来新增的 Logger 接口；
- 直接调用，以及通过其他函数或代码路径间接同步调用。

这样要求的原因是：Sink 执行时当前 Logger 的实例 mutex 已被持有。若 Sink 调用当前实例，会立即发生非递归 mutex 的未定义行为或死锁；若 Sink 调用另一个 Logger 实例，则两个线程可能分别持有 A、B 的实例锁并互相等待，形成跨实例锁顺序反转死锁。日志组件无法在运行时检测这种重入，必须由 Sink 实现遵守该 API 前置条件。默认 stderr sink 不调用任何 Logger 接口。

Logger 的使用方还必须保证：Logger 及其 Sink 捕获状态的生命周期覆盖所有使用它的线程；所有日志线程退出后再销毁 Logger。

## 5. Configuration

### 5.1 Interface

```cpp
class Config {
public:
    using Validator = std::function<Status(std::string_view)>;

    Status define(std::string key,
                  std::string default_value,
                  Validator validator = {});

    Status set(const std::string& key, std::string value);
    Status get(const std::string& key, std::string& value) const;
};
```

### 5.2 数据模型与校验

- 使用有序容器保存 `key` 到当前字符串值及可选 Validator 的映射。
- 值统一为字符串；空字符串是否合法由 Validator 决定。
- 配置 key 不得为空；配置值允许为空，除非 Validator 拒绝。
- Config 自身错误（空 key、未定义 key、重复定义）使用 `kInvalidArgument`；Validator 返回的错误 `Status` 原样传播。
- `define` 先检查空 key 和重复 key，再调用 Validator 校验默认值；校验失败不注册。重复 key 不调用 Validator。
- `set` 先检查 key 存在，再调用 Validator；失败时保留旧值。即使新值与旧值相同，也调用 Validator。
- `get` 不调用 Validator，只读取并复制当前值；失败时输出参数保持不变。
- Validator 接收的 `std::string_view` 仅在本次回调期间有效；需要保留时必须复制到 `std::string` 或其他自有存储，Config 不延长视图所引用数据的生命周期。
- Validator 由 Config 按值保存。`define` 对默认值调用 Validator 后，将该 Validator 对象移入保存；对按值捕获的可变状态所做的修改会随保存的 Validator 保留。
- `set` 在调用 Validator 前复制已保存的 Validator，并调用该局部副本；本次调用对副本中按值捕获可变状态的修改不会回写到 Config 保存的 Validator。每次 `set` 都从保存的 Validator 状态开始。
- Validator 返回错误 `Status` 时原样传播；Validator 抛出的异常从 `define` 或 `set` 向调用方传播，不转换为错误状态。
- `Config` 拷贝在无并发修改时复制当前值和保存的 Validator。上述按值捕获行为只描述当前实现，不构成对引用捕获、共享指针捕获或其他任意 `std::function` 目标类型的统一语义承诺。

### 5.3 重入、回滚与生命周期

- **Validator 不允许重入同一个 Config 实例**，不得在 Validator 中调用该 Config 的 `define`、`set` 或 `get`。实现不跨 Validator 调用持有内部容器迭代器、引用或节点指针。
- 该限制属于 API 前置条件，不提供运行时锁或重入检测；违反会导致未定义行为。
- `define` 失败或 Validator 抛异常时不得留下半注册状态；`set` 失败或 Validator 抛异常时旧值保持不变。
- `get` 使用临时副本，成功后再写入输出参数；key 不存在时输出参数不被修改。
- 初始化阶段允许 `define` 与 `set`；初始化完成后模块只接收 `const Config&` 并调用 `get`。在没有任何线程修改同一个 Config 的前提下，多个线程可以并发调用 `const get`，但每个线程必须使用各自的输出字符串；与 `define`/`set` 并发仍是不支持的数据竞争。
- 本版本不内置 mutex/shared_mutex，不提供并发读写保证，也不提供 `freeze()` 或运行时只读检查；Config 拷贝也必须在无并发修改时进行。
- 本版本不读取文件、环境变量或命令行；外部配置加载任务可在启动阶段解析后通过 `set` 注入。

## 6. Buffer

### 6.1 Interface

```cpp
class Buffer {
public:
    Buffer() = default;
    Buffer(const void* data, std::size_t size);

    Buffer(const Buffer&) = default;
    Buffer(Buffer&&) noexcept = default;
    Buffer& operator=(const Buffer&) = default;
    Buffer& operator=(Buffer&&) noexcept = default;
    ~Buffer() = default;

    void append(const void* data, std::size_t size);
    void append(const Buffer& other);

    void resize(std::size_t new_size);
    void reserve(std::size_t new_capacity);
    void clear() noexcept;

    const std::uint8_t* data() const noexcept;
    std::uint8_t* data() noexcept;
    std::size_t size() const noexcept;
    std::size_t capacity() const noexcept;
    bool empty() const noexcept;
};
```

### 6.2 所有权与数据语义

- 唯一存储为 `std::vector<std::uint8_t>`，Buffer 拥有堆内存。
- `size()` 为有效字节数；`capacity()` 为不重新分配时可容纳的最大字节数；`data()` 返回借用指针，在析构或可能重新分配后失效。
- 空 Buffer 的 `data()` 可以为空指针；`size() == 0` 时不得解引用。
- 拷贝构造产生独立副本；移动构造转移所有权。被移动后的对象仍合法，但内容状态未指定，只能重新赋值、清空或销毁。
- 所有接口显式使用长度，不提供仅接收 `const char*` 的构造或 append；不依赖 NUL 终止符，完整保存包含 `0x00` 的字节序列。
- `resize` 增大时新增字节初始化为 0，缩小时只改变有效长度；`clear()` 保留 capacity；不提供 `shrink_to_fit()`。普通 append 的容量增长复用 `std::vector` 机制，不承诺增长倍数。

### 6.3 自追加与裸指针约束

- `append(const Buffer& other)` 在 `&other == this` 时先检查长度溢出（`other.size() > data_.max_size() - data_.size()`），再复制当前内容到临时 Buffer，并从临时 Buffer 的独立存储追加；禁止使用自身迭代器范围插入。
- `append(const void* data, std::size_t size)` 的输入范围不得与当前 Buffer 的有效存储重叠；自追加必须使用 `append(const Buffer&)` 重载。该约束为 API 前置条件，不做运行时重叠检测。
- `append(data, 0)` 不论 `data` 是否为空都立即返回。
- `append(nullptr, size)` 且 `size > 0` 时抛出 `std::invalid_argument`。
- 在修改 Buffer 前检查 `size > data_.max_size() - data_.size()`，成立时抛出 `std::length_error`，避免无符号溢出。
- `Buffer(const void* data, std::size_t size)` 在 `size > 0` 且 `data == nullptr` 时抛出 `std::invalid_argument`；`size == 0` 时忽略 `data`。
- `resize`、`reserve` 的不可行容量由 `std::vector` 的标准异常语义报告。Buffer 本身不提供线程同步，也不承担业务长度上限校验。

## 7. Component Dependencies

```text
ErrorCode <- Status <- Config

Logger    （标准库 + 系统线程支持）
Buffer    （标准库）
```

- `Status` 依赖 `ErrorCode`；`Config` 依赖 `Status`；`Logger` 不依赖其他 Common 组件；`Buffer` 不依赖其他 Common 组件。
- Common 不依赖任何业务模块。Buffer 不替代 Storage 现有内存容器；Logger 不成为全局单例。

## 8. CMake Targets

| Target | 类型 | 内容 |
|---|---|---|
| `dkvstore_bootstrap` | 现有可执行文件 | 保持不变 |
| `dkvstore_bootstrap_tests` | 现有测试可执行文件 | 保持不变 |
| `dkvstore_common` | 新增静态库 | `src/common/*.cpp` |
| `dkvstore_common_tests` | 新增测试可执行文件 | 四个 Common 测试源文件 |

- 根 `CMakeLists.txt` 增加 `find_package(Threads REQUIRED)`。
- `dkvstore_common` 以 `PUBLIC` 暴露 `${PROJECT_SOURCE_DIR}/include`，以 `PUBLIC` 链接 `Threads::Threads`。
- `dkvstore_common_tests` 链接 `dkvstore_common`、`GTest::gtest_main` 和 `Threads::Threads`，并通过 `gtest_discover_tests` 注册。
- `dkvstore_common_tests` 通过私有 include 路径访问 `src/common/logger_internal.h` 中的共享写入函数声明；该头文件不是公共头文件，不替代公共 API。
- 新目标使用 `-Wall -Wextra -Wpedantic`，不启用 `-Werror`；不新增三方依赖。
- `BUILD_TESTING=OFF` 时仍查找 Threads 并构建 `dkvstore_common`，但不进入 `tests/`，不要求 GoogleTest 存在。

## 9. Unit Tests

- **Status / ErrorCode**：成功/失败判断、10 个错误码名称、未知数值、消息所有权、`error(kOk)` 与未知枚举数值归一化为 `kInternalError`、`ok() == (code()==kOk)` 不变量。
- **Logger**：级别过滤与动态修改、格式、默认 stderr 输出、跨 Logger 实例 stderr 非交错、同一实例自定义 Sink 串行化、Sink 异常不传播且 Logger 继续可用、真实 `/dev/full` 与正数短写失败路径、并发调用。
- **Configuration**：默认值、Validator 在 define/set 中的调用时机、无效默认值、重复/未定义 key、非法 set 保留旧值、Validator 异常传播与回滚、get 失败不修改输出、get 成功复制、按值捕获状态在 define/set 中的差异行为、Config 拷贝、初始化后并发 `const get`。
- **Buffer**：空数据、二进制/NUL、构造复制、拷贝/移动、resize/reserve/clear、容量增长、自追加并触发扩容、空指针、长度溢出、自追加内容正确。
- 既有 bootstrap smoke test 与 `dkvstore_bootstrap_tests` 保持不修改。

### 9.1 Logger 失败路径与 fopencookie 结论

- Logger 失败路径测试直接调用生产共享函数 `detail::write_stream_best_effort`，不使用 test-only writer，也不使用 `fopencookie`。
- 已采用的真实 libc/内核路径：`/dev/full` 无缓冲 `fwrite` 失败（`StderrUnbufferedWriteToFullDeviceFails`）；`/dev/full` 全缓冲 `fwrite` 成功但 `fflush` 失败并保留错误指示（`StderrBufferedFlushFailureKeepsErrorFlag`）；`/dev/null` 完整写入成功（`CompleteWriteToStderrSinkReturnsSuccess`）；非阻塞 pipe 在释放一个 4096 字节页面后触发正数短写（`NonblockingPipeShortWriteIsReported`）。
- 非阻塞 pipe 测试以实际结果为准：初始仅释放 8 字节不足以让 `fwrite` 获得环节点，测试未触发短写；改为释放 4096 字节后稳定返回正数短写。测试检查返回 false，并读回已写入前缀，确认前缀未被撤销。
- 测试不统计或伪造 libc 内部重试次数；“不重试”由共享写入函数的线性控制流和实现审查保证。
- fopencookie 调研结论：libio 对 cookie write 回调要求写入全部 N 字节或返回错误，不能假定可靠支持正数短写；公开缺陷 glibc Bug 13975 也记录了短写语义不一致。因此不采用 `fopencookie` 作为失败路径测试机制。参考：<https://sourceware.org/bugzilla/show_bug.cgi?id=13975>、<https://sourceware.org/legacy-ml/glibc-bugs/2016-03/msg00229.html>、<https://manpages.ubuntu.com/manpages/resolute/man3/fopencookie.3.html>。

## 10. Risks and Constraints

- 默认 stderr 日志在进程级 mutex 上串行，高频率日志存在锁竞争；本版本不引入异步日志。
- 自定义 Sink 的跨实例调用限制是本设计的关键前置条件；Sink 实现必须避免调用任何 Logger 实例，并避免形成跨实例锁环。
- 日志异常被有意吞掉，不能依赖日志异常报告业务错误。
- Config 初始化后只读是调用约定，不是运行时强制；并发读写会产生数据竞争。
- Validator 重入同一 Config 被禁止，违反时不保证状态一致。
- Buffer 裸指针重叠与自追加误用属于前置条件违背；自追加必须使用 Buffer 重载。
- ErrorCode 数值不是协议线格式；协议层需显式映射。
- 测试重定向 fd 2 时必须串行执行并严格恢复，所有日志线程 join 后才能恢复。
- 默认 stderr sink 写入失败会丢弃当前记录，但已经写入的前缀无法撤销，且不调用 `std::clearerr`；日志失败不得改变业务结果或返回的 `Status`。
- 生产默认 sink 与测试共同调用 `detail::write_stream_best_effort`；该声明位于非公共内部头文件，不形成公共 API 或第三方依赖。
- fopencookie 不作为短写测试机制：libio 回调契约不保证正数短写，测试只使用实际触发的 `/dev/full` 和非阻塞 pipe 场景。
- Config 的按值捕获契约只覆盖当前实现；引用捕获或共享状态的生命周期由调用方负责，不能据此推断其他 `std::function` 目标类型的统一语义。
- 并发 `const get` 只在初始化完成且无并发修改时安全；与 `define`/`set` 并发仍是数据竞争。
- Buffer 自追加先检查溢出再创建快照；该分配顺序无法用不制造溢出的黑盒测试稳定覆盖，由实现审查和保留测试共同保证。
- ASan/UBSan 与 TSan 使用独立构建；TSan 可能受运行环境限制，未运行或运行失败不得视为通过。

## 11. Approval Record

| 项目 | 内容 |
|---|---|
| Implementation Plan | Approved (revised plan) |
| User Approval | 2026-12-23 |
| Implementation | Completed |
| Final Acceptance | Pending |

本设计遵循获批的 P0-02 Common 修订版实施计划；项目负责人补充要求自定义 Logger Sink 不得同步调用任何 Logger 实例的接口，该约束已记录于本文档第 4.4 节和公共头文件注释。

## 12. Implementation Record

| 项目 | 内容 |
|---|---|
| Public headers | `include/dkvstore/common/{error_code,status,logger,config,buffer}.h` |
| Implementation | `src/common/{error_code,status,logger,config,buffer}.cpp` |
| Internal helper | `src/common/logger_internal.h`（非公共；声明生产与测试共用的 `detail::write_stream_best_effort`） |
| Tests | `tests/unit/{status,logger,config,buffer}_test.cpp` |
| Build integration | `dkvstore_common`、`dkvstore_common_tests` 及根级 `Threads::Threads` |
| Environment | Ubuntu 26.04.1 LTS（WSL2，Linux 6.18.58.1-microsoft-standard-WSL2 x86_64）；g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0；CMake 4.2.3；Ninja 1.13.2；CTest 4.2.3 |
| Debug | 构建成功；CTest 46/46 通过（含既有 2 项 bootstrap 测试） |
| Release | 构建成功；CTest 46/46 通过（含既有 2 项 bootstrap 测试） |
| BUILD_TESTING=OFF | 配置和构建成功；未生成测试可执行文件 |
| ASan/UBSan | 构建成功；CTest 46/46 通过 |
| TSan | 构建成功；`TSAN_OPTIONS=halt_on_error=1` 下 CTest 46/46 通过 |
| Diff check | `git diff --check` 通过，无输出（本轮修订后复核；该命令仅覆盖 Git 已跟踪修改）。本轮修改的 `include/dkvstore/common/logger.h` 与 `docs/04-design/P0-02-common.md` 当前未跟踪，另行确认无尾随空白且以换行结束 |
| Review | 已完成独立 Review；本轮按审查意见修订 M1、M2、M4 |
| Git | 未执行 commit / push，等待项目负责人处理 |

### 12.1 Executed Validation Commands

以下配置、构建和测试命令从开发会话的终端工具记录恢复，均在 WSL2 的 `/home/yusen/DKVStore` 下执行；所列命令退出码均为 `0`。为便于阅读，命令使用反斜杠续行，实际执行时等价地以合并后的单行调用。测试更新后的最终复跑使用相同的构建与 CTest 核心调用，并增加日志重定向和退出码检查，输出位于 `/tmp/build-*.log`、`/tmp/test-*.log`。

Debug：

```bash
cmake -S . -B build/p0-02-debug -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build/p0-02-debug
ctest --test-dir build/p0-02-debug --output-on-failure
```

Release：

```bash
cmake -S . -B build/p0-02-release -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/p0-02-release
ctest --test-dir build/p0-02-release --output-on-failure
```

`BUILD_TESTING=OFF`：

```bash
cmake -S . -B build/p0-02-no-tests -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=OFF
cmake --build build/p0-02-no-tests
```

ASan/UBSan：

```bash
cmake -S . -B build/p0-02-asan-ubsan -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined"
cmake --build build/p0-02-asan-ubsan
ctest --test-dir build/p0-02-asan-ubsan --output-on-failure
```

TSan：

```bash
cmake -S . -B build/p0-02-tsan -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON \
  -DCMAKE_CXX_FLAGS="-fsanitize=thread -fno-omit-frame-pointer" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=thread"
cmake --build build/p0-02-tsan
TSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p0-02-tsan --output-on-failure
```

### 12.2 Verification Notes

- 最终 CTest 汇总均为 `100% tests passed, 0 tests failed out of 46`。
- `BUILD_TESTING=OFF` 构建后确认 `build/p0-02-no-tests/tests` 不存在，`dkvstore_common_tests` 可执行文件不存在。
- `~/.bash_history` 未保存这些非交互式验证命令；命令记录取自开发会话的终端工具记录。

### 12.3 Sanitizer Effective Flags

复核构建目录后，实际生效的标志与会话记录中的 sanitizer 配置调用不一致：

- ASan/UBSan：`build/p0-02-asan-ubsan/CMakeCache.txt` 中 `CMAKE_CXX_FLAGS` 为 `-fsanitize=address,undefined`，`CMAKE_EXE_LINKER_FLAGS` 为空；`build.ninja` 编译标志为 `-fsanitize=address,undefined -g -std=c++17 -Wall -Wextra -Wpedantic`。
- TSan：`build/p0-02-tsan/CMakeCache.txt` 中 `CMAKE_CXX_FLAGS` 为 `-fsanitize=thread`，`CMAKE_EXE_LINKER_FLAGS` 为空；`build.ninja` 编译标志为 `-fsanitize=thread -g -std=c++17 -Wall -Wextra -Wpedantic`。

因此，配置调用中的 `-fno-sanitize-recover=all`、`-fno-omit-frame-pointer` 及 `CMAKE_EXE_LINKER_FLAGS` 中的 sanitizer 参数未出现在生效配置中，不能作为本次验证条件。46/46 的结果对应实际启用的 ASan/UBSan（`address,undefined`）与 TSan（`thread`）构建。

## 13. Follow-up Tasks（未在本修订中实现）

| 后续任务 | 范围 |
|---|---|
| 字节序工具 | Common 字节序转换/检测工具的设计与测试；本次不实现。 |
| 配置读取 | 文件、环境变量、CLI 配置来源、优先级和注入 Config；本次不实现。 |
