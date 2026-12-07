# Клавиша B: Jewel Bank вместо Gens (07.12.2026)

## Почему банк иногда не открывается

В клиенте с Jewel Bank (`NewUIHotKey.cpp` из
`%USERPROFILE%\Equilibrium-Reference\JewelBank-DEV-Integration-20261125\client-source`)
клавиша B переключается между банком и Gens по переменной окружения `MU_JEWEL_BANK_LAB`:

```cpp
// банк: только если LabEnabled()
if (SEASON3B::IsPress('B') && UI::JewelBank::MayToggleY(..., UI::JewelBank::LabEnabled()))
    if (UI::JewelBank::ToggleBoundPanel()) { ...; return false; }
...
// Gens: если переменной нет
else if (!UI::JewelBank::LabEnabled() && SEASON3B::IsPress('B'))
    { ... Toggle(INTERFACE_GENSRANKING); ... }
```

`LabEnabled()` = `GetEnvironmentVariableW(L"MU_JEWEL_BANK_LAB") == "1"` (`WSclient.cpp`).
Переменную ставит launcher-скрипт. Если клиент запущен другим путём (после наката, напрямую,
другим скриптом), переменной нет: B открывает Gens, а транспорт банка тоже выключен
(`Request()` сразу возвращает false). Это и выглядит как «остался активен Gens».

## Что поменять в клиенте с банком (дерево сборки 180)

1. `NewUIHotKey.cpp`: удалить ветку `else if (!UI::JewelBank::LabEnabled() && SEASON3B::IsPress('B')) { ... INTERFACE_GENSRANKING ... }`.
   Gens остаётся в меню окон, на B больше не попадает.
2. `WSclient.cpp`, `UI::JewelBank::LabEnabled()`: не зависеть от переменной окружения,
   например `return true;`. Тогда банк включён при любом способе запуска; сервер всё равно
   решает, отвечать или нет.

Базовый клиент в этом репозитории (п. 1) исправлен в этом же PR: B больше не открывает Gens.

## Gens целиком

Полное удаление Gens (окно рейтинга, пакеты, влияние в PvP на Strife-картах,
`m_byGensInfluence`) затрагивает много файлов клиента и сервер. Делать отдельной задачей,
после того как Дотик подтвердит, что после п. 1–2 банк стабильно открывается по B.
