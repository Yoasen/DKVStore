# DKVStore Agent Instructions

This file defines the mandatory entry point and development rules for AI coding agents working in this repository.

## 1. Required Reading

Before analyzing or modifying the codebase, read the following documents in order:

1. `docs/01-project/project-charter.md`
2. `docs/02-requirements/PRD.md`
3. `docs/03-architecture/system-architecture.md`
4. `docs/03-architecture/technical-baseline.md`
5. `docs/06-operations/agent-development-playbook.md`

These documents define the project goals, requirements, architecture, technical constraints, and agent workflow.

## 2. Mandatory Development Workflow

Follow `docs/06-operations/agent-development-playbook.md` strictly.

For every development task:

1. Understand the task and inspect relevant existing code.
2. Identify relevant design documents and constraints.
3. Submit an implementation plan.
4. Wait for explicit user approval before implementation.
5. Implement only the approved scope.
6. Build and run relevant tests.
7. Report actual results and remaining issues.

Do not skip approval.

## 3. Technical Constraints

- Use C++17.
- Target Linux.
- Use CMake as the build system.
- Follow the approved architecture and technical baseline.
- Do not independently change core technical decisions.
- Propose an ADR and obtain approval before changing an approved architectural decision.

## 4. Code Quality

- Inspect existing code before creating or modifying modules.
- Keep changes focused and maintainable.
- Write tests for new functionality.
- Do not remove or bypass existing tests to make a task pass.
- Never claim that a build or test passed unless it was actually executed successfully.

## 5. Git Restrictions

Unless explicitly authorized by the user, do not execute:

- `git commit`
- `git push`
- `git merge`
- `git rebase`
- `git reset --hard`
- `git clean -fd`

Do not discard or overwrite user changes.

## 6. Conflict Resolution

If instructions conflict:

1. Follow explicit user-approved decisions.
2. Follow approved project documents.
3. Follow this file and the Agent Development Playbook.
4. Stop and ask for clarification if the conflict cannot be resolved safely.

Never silently invent an architectural decision.
