# Текущее состояние (обновлено 2026-12-09)

Действующие правила и решения проекта лежат в [Equilibrium-Claude](https://github.com/ncuxonat7-oss/Equilibrium-Claude): `AGENTS.md`, `CLAUDE.md`, `docs/DECISIONS.md`, `docs/CANON.md`, `docs/BALANCE.md`. При расхождении верны они.

- Работаем только в личном DEV (`mu_dev`, 55473, вход 44399). Alpha заморожена, QA выводится. Мержит в `main` Рома; агенты мержат сами только доки, скрипты пульта и тесты после ревью второго агента.
- Клиент DEV собирается из `Equilibrium-Claude/Canonical/client-source-v0.1` и оверлеев (`tools/build/Export-DevWsclient.ps1`). Правки клиентского кода DEV делаются там, а не здесь. Этот репозиторий — апстрим-основа MuMain и история.
- Октябрьский роутер задач (WORK/CODEX, readiness model1.1, mix38, `docs/current-state.md` от 10.10.2026) — **архив**. Не брать оттуда «следующий шаг».

Ниже — исходные правила кодирования MuMain, они действуют для правок в этом репозитории.

---

# Agent Instructions

This file is the entry point for AI coding assistants (Claude Code, Cursor, Codex,
etc.) working in this repository. It also applies to human contributors.

## Coding rules — read first

**The coding rules in [`docs/CODING_RULES.md`](docs/CODING_RULES.md) apply to all
code changes in this repository, by humans and by AI agents alike.**

Before writing or modifying code:

1. Read [`docs/CODING_RULES.md`](docs/CODING_RULES.md).
2. Apply the rules to any new or changed code.
3. When reviewing a change (including via `/review` or `/ultrareview`), treat
   `docs/CODING_RULES.md` as the authoritative style and quality baseline.

The rules are not exhaustive — they capture the conventions that matter most for
this codebase. Follow the style of surrounding code where the rules don't speak.

## Build setup

The project uses CMake. Supported build environments and setup steps are
documented in [`docs/build/README.md`](docs/build/README.md).

Quick references:

- Requirements and IDE-specific instructions: [`README.md`](README.md).
- Cross-platform / WSL build details: [`docs/build/README.md`](docs/build/README.md).

## Branch and PR conventions

- Target branch for PRs is `main`.
- Keep changes focused — one concern per commit (see rule 10 in the coding
  rules). Smaller diffs review faster.
- Match the style of existing commit messages in `git log`.
- Reference the related issue in the PR description when applicable.

## Out of scope for AI changes

Don't perform large retroactive cleanups of existing code to fit the rules unless
the user explicitly asks for it. Apply the rules going forward; pre-existing
code can be refactored opportunistically when you're already touching it.


