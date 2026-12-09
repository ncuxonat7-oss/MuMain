# Стартовый текст AGENTS.md до 09.12.2026 (архив)

Вынесено из AGENTS.md 09.12.2026: описывает этап S6 baseline (октябрь 2026), маршрутизацию WORK/CODEX и тесты в alpha. Текущий курс проекта другой (только DEV, Alpha заморожена). Сохранено как история; docs/current-state.md относится к этому же этапу.

---

# Project bootstrap / task router

Canonical repository:ncuxonat7-oss/MuMain. Start with docs/current-state.md (exact next unfinished step). Do not replay successful tests. Work is disposable; commit/push useful atomic checkpoints; never commit secrets or DB dumps. No broad research, stack replacement, paid services or production changes without owner authorization. Credit balance is not visible; explain costly work before starting. After two identical failures reassess. Standard baseline before major customization.

Owner routing: before substantial work classify WORK (uncertain root cause/cross-system/runtime/reference investigation), CODEX PREFERRED (localized repository implementation/refactoring/tests/review with clear scope and acceptance), or mixed WORK→CODEX after investigation. Read docs/work-codex-routing.md for responsibilities and concise handoff. Use Codex proactively, not only after Work gets stuck; do not duplicate the same task. After two similar implementation attempts without meaningful progress reconsider routing. Tiny edits need no ceremony. Useful discoveries from either agent return to GitHub memory; do not assume shared session context. Future client optimization remains DEFERRED in docs/deferred-client-optimization.md and must be assessed by the future Client Modifiability / Extensibility Audit, not executed during S6 baseline work.

Read only documents relevant to the task:

|Task|Read next|
|---|---|
|Resume/checkpoint|docs/current-state.md; docs/test-history.md for contradictory results|
|Maps/NPC/spawns/shop/items/drop/skill/quest bug|docs/navigation.md; relevant rows of docs/baseline-content-audit.md; query saved export with scripts/query-baseline.py|
|Client/build/resource issue|docs/architecture.md; docs/resource-registry.md; relevant client checker findings|
|Database/persistence|docs/architecture.md; newest snapshot in docs/resource-registry.md; relevant test-history row|
|Score/mass validation|docs/baseline-content-audit.md; docs/baseline-readiness.json; scripts/score-baseline.py; existing bulk-config-validation.md|
|Owner intent/scope/architecture decision|docs/product-vision.md; docs/decisions.md|
|Blocked operation/repeated failure|Relevant entries in docs/lessons-learned.md; no repeat CI/build just to inspect state|

Owner-defined model1.1 preserves model1.0 weights and original checklist; see docs/baseline-scope.md and archived ledger. Illusion Temple is OUT OF SCOPE; Crywolf is DEFERRED late stage. Neither is a current RED blocker or readiness penalty. Preserve findings; no fixes/runtime work on them now. Trade baseline is sufficiently validated; no deeper trade tests. Continue bulk local configuration/client validation and confirmed local fixes; external import only proven missing S6 records. Source/config/assets present alone earns no readiness credit. Update evidence limits and score only after uncertainty materially reduces or defects are fixed; preserve comparison/history. Distinguish static/automatic/runtime/inferred/unknown. Two native connections do not prove party/trade.

No complex agent orchestration. Reuse validated artifacts/cache/DB; smallest targeted validation then owner alpha testing. See docs/navigation.md for bug report format. Read the original coding rules below before code changes; preserve existing source structure. This bootstrap adds project memory and does not override original repository rules.

---
