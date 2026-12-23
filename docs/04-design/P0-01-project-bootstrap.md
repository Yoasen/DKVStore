# P0-01 Project Bootstrap

| 项目 | 内容 |
|---|---|
| Project | DKVStore |
| Task ID | P0-01 |
| Task Name | Project Bootstrap |
| Priority | P0 |
| Status | Pending |
| Language | C++17 |
| Platform | Linux |

## 1. Task Objective

建立 DKVStore 第一版基础工程结构，使项目具备统一的 CMake 构建入口、基本测试组织结构和可重复的构建验证流程。

本任务只负责工程初始化，不实现 KV 存储业务逻辑。

## 2. Reference Documents

必须阅读：

- `AGENTS.md`
- `docs/01-project/project-charter.md`
- `docs/02-requirements/PRD.md`
- `docs/03-architecture/system-architecture.md`
- `docs/03-architecture/technical-baseline.md`
- `docs/06-operations/agent-development-playbook.md`
- `docs/06-operations/agent-task-template.md`

## 3. Scope

### 3.1 Included

- 建立项目顶层 CMake 构建入口。
- 配置 C++17 编译标准。
- 建立基础模块的构建组织方式。
- 建立测试目标和测试目录组织方式。
- 建立最小可运行的项目验证程序。
- 验证 Debug 构建流程。
- 验证 Release 构建流程。
- 提供清晰、可重复的构建和测试命令。

### 3.2 Excluded

- 不实现 KV 存储业务逻辑。
- 不实现网络服务。
- 不实现 WAL 或其他持久化逻辑。
- 不实现 HashTable、SkipList、LRU 等数据结构。
- 不实现线程池或 Reactor。
- 不进行性能优化。
- 不擅自引入未经批准的第三方依赖。

## 4. Functional Requirements

| ID | Requirement | Expected Behavior |
|---|---|---|
| FR-01 | CMake Configuration | 项目能够通过顶层 CMake 配置 |
| FR-02 | C++ Standard | 所有项目目标使用 C++17 |
| FR-03 | Build | 能够生成可执行的最小验证程序 |
| FR-04 | Test Structure | 测试目标能够被 CTest 识别 |
| FR-05 | Build Modes | 支持 Debug 和 Release 构建 |
| FR-06 | Reproducibility | 提供可重复执行的构建和测试命令 |

## 5. Technical Constraints

- 使用 C++17。
- 使用 CMake。
- 遵循项目现有目录结构。
- 优先使用 Ninja 作为构建生成器。
- 测试框架遵循已批准的 GoogleTest 技术基线。
- 不得擅自改变项目目录结构。
- 不得擅自引入其他第三方依赖。
- 如果 GoogleTest 的获取或集成方式尚未明确，先在实施计划中分析并提出方案，不得直接作出未经批准的依赖管理决策。

## 6. Expected File Changes

预期涉及：

- `CMakeLists.txt`
- `src/`
- `include/`
- `tests/`
- `.gitignore`

具体文件清单由 Agent 检查现有仓库后，在实施计划中提出。

## 7. Implementation Plan

Agent 必须先检查当前仓库目录、现有文件、编译器和 CMake 环境。

提交实施计划，至少说明：

1. 当前项目结构分析。
2. CMake 目标组织方案。
3. C++17 配置方案。
4. GoogleTest 集成方案。
5. 最小验证程序设计。
6. 预计新增和修改的文件。
7. Debug 和 Release 构建方案。
8. 测试执行方案。
9. 潜在风险和需要确认的问题。

**提交计划后停止，等待用户明确批准。**

## 8. Acceptance Criteria

- [ ] 顶层 CMake 配置成功。
- [ ] 项目使用 C++17。
- [ ] Debug 构建成功。
- [ ] Release 构建成功。
- [ ] 最小验证程序能够运行。
- [ ] CTest 能够发现测试。
- [ ] 测试执行结果符合预期。
- [ ] 提供可重复执行的构建和测试命令。
- [ ] 没有引入未经批准的依赖。
- [ ] 提交完整开发完成报告。

## 9. Completion Report

按照 Agent Task Template 的 Completion Report 格式提交。

## 10. Approval Record

| 项目 | 内容 |
|---|---|
| Implementation Plan | Pending |
| User Approval | Pending |
| Implementation | Pending |
| Final Acceptance | Pending |

本任务必须遵循先分析、再提交计划、等待批准、最后实施的流程。
