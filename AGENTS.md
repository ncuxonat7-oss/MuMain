# Equilibrium MU — клиент (MuMain)

Клиент проекта «МУ Армагеддон» (Equilibrium MU). Сервер, накат и правила DEV — в репозитории
[Equilibrium-Claude](https://github.com/ncuxonat7-oss/Equilibrium-Claude): его `CLAUDE.md`/`AGENTS.md`,
`docs/CANON.md`, `docs/BALANCE.md`, `docs/DECISIONS.md` главнее этого файла.

- Работаем только в DEV. Alpha заморожена, QA выводится из работы: их клиенты, базы и бэкапы не трогать.
- Где клиентский код: правки клиента (UI, control socket, клавиши и т. п.) идут PR в этот репозиторий. Исходная база,
  из которой собран установленный DEV-клиент 180, и проверенные оверлеи DEV лежат в Equilibrium-Claude
  (`Canonical/client-source-v0.1/base`, `MU_DEV/Source/Client`, правила в его `MU_DEV/Source/Client/AGENTS.md`).
  Полная сборка `Main_DEV.exe` только из репозиториев ещё не доказана (есть внешние `.obj`): не объявлять готовый EXE
  по сборке одного модуля.
- Механики, баланс, награды и UI сверять с CANON/BALANCE; что выходит за них — решает Рома (владелец).
- Клиент на Lenovo запускается и проверяется только через `C:\MuHome\scripts\mu-ctl.ps1 -Env DEV` и пульт
  (control socket, [`docs/control-socket.md`](docs/control-socket.md)); кнопки по экрану не искать.
- Текущее состояние — верх [`docs/current-state.md`](docs/current-state.md). PR, меняющий процесс, курс, пути или состав клиента,
  в том же PR обновляет его (с датой) и этот стартовый текст.
- Ветка и PR в `main`, готовый PR — не черновиком. Секреты, дампы и тяжёлые бинарники не коммитить.
- Документы этапа S6 baseline (октябрь 2026: `docs/current-state.md`, baseline-*, s6-*) — история и справка,
  не текущий план. Прежний стартовый текст: [`docs/history/agents-bootstrap-2026-10.md`](docs/history/agents-bootstrap-2026-10.md).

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


