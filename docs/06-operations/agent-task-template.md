# DKVStore Agent Development Task Template

| 项目 | 内容 |
|---|---|
| Project | DKVStore |
| Task ID | DKV-XXX |
| Task Name | [任务名称] |
| Priority | [P0 / P1 / P2] |
| Status | Pending |
| Language | C++17 |
| Platform | Linux |

---

## 1. Task Objective

**任务目标：**

[说明本任务需要实现什么，以及为什么需要实现。]

**预期结果：**

[描述任务完成后，系统应具备的能力。]

## 2. Reference Documents

Agent 必须阅读：

- `AGENTS.md`
- `docs/06-operations/agent-development-playbook.md`
- `docs/01-project/project-charter.md`
- `docs/02-requirements/PRD.md`
- `docs/03-architecture/system-architecture.md`
- `docs/03-architecture/technical-baseline.md`

其他相关设计文档：

- [填写具体文档路径；没有则填写 N/A]

## 3. Scope

### 3.1 Included

本任务允许实施：

- [功能或模块 1]
- [功能或模块 2]
- [相关测试]

### 3.2 Excluded

本任务不允许实施：

- [明确不属于本任务的功能]
- 未经批准的架构调整
- 与当前任务无关的代码重构

## 4. Functional Requirements

| ID | Requirement | Expected Behavior |
|---|---|---|
| FR-01 | [需求名称] | [预期行为] |
| FR-02 | [需求名称] | [预期行为] |

## 5. Technical Constraints

- 必须遵循项目已批准的技术基线。
- 使用 C++17。
- 遵循现有代码风格和目录结构。
- 不得擅自引入新的第三方依赖。
- 不得擅自修改公共接口和其他模块。
- 需要调整架构时，先提交 ADR 并等待批准。

## 6. Expected File Changes

预期新增文件：

- `[文件路径]`

预期修改文件：

- `[文件路径]`

如果 Agent 发现必须修改其他文件，必须在实施计划中说明原因，并等待批准。

## 7. Implementation Plan

Agent 在编写代码前必须提交实施计划，至少包含：

1. 对任务目标的理解。
2. 现有代码分析结果。
3. 设计方案和关键接口。
4. 预计新增及修改的文件。
5. 实施步骤。
6. 单元测试和集成测试方案。
7. 风险及待确认问题。

**未经用户明确批准，不得开始实施。**

## 8. Acceptance Criteria

任务必须满足以下验收条件：

- [ ] 功能符合需求。
- [ ] 接口与设计文档一致。
- [ ] 代码符合项目规范。
- [ ] 新增逻辑具有必要的测试。
- [ ] 项目构建通过。
- [ ] 相关单元测试通过。
- [ ] 相关集成测试通过（如适用）。
- [ ] 没有引入已知回归问题。
- [ ] 提交完整的开发完成报告。

## 9. Build and Test Commands

构建命令：

```bash
[填写构建命令]
```

单元测试命令：

```bash
[填写测试命令]
```

集成测试命令：

```bash
[填写测试命令；不适用时注明原因]
```

Agent 必须报告实际执行的命令和结果，不得伪造测试结果。

## 10. Deliverables

Agent 最终必须交付：

1. 完成的源代码。
2. 必要的测试代码。
3. 必要的文档更新。
4. 实际构建和测试结果。
5. 开发完成报告。
6. 未完成事项及已知问题。

## 11. Completion Report

Agent 完成实施后，按照以下结构汇报：

- **Task ID：**
- **Implementation Summary：**
- **Files Added：**
- **Files Modified：**
- **Build Result：**
- **Unit Test Result：**
- **Integration Test Result：**
- **Known Issues：**
- **Remaining Work：**
- **Acceptance Criteria Status：**

## 12. Approval Record

| 项目 | 内容 |
|---|---|
| Implementation Plan | Pending |
| User Approval | Pending |
| Implementation | Pending |
| Final Acceptance | Pending |

**注意：任务完成不等于任务验收通过。最终验收由用户确认。**

