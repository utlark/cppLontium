# LT8619C boot «locked but dead» Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Убрать двойной reset/re-init чипов на boot (recoverer после S11) и заставить loss-latch-обработчик лечить «locked, но мёртв» чистым source re-lock, даже когда инварианты чистые.

**Architecture:** (1) `--recover` получает флаг `--no-startup-reset`: конструктор recoverer'а не шлёт reset-импульс и не re-init'ит чипы (S11 их уже инициализировал и залокал); пин остаётся открытым для будущих hard reset'ов. (2) Свежий loss-latch edge при текущем локе → сразу `CleanSourceRelock()` (HDMI off/on + reset + re-init всех чипов) без soft re-init и без гейта по инвариантам; само-триггер исключается финальным `ClearEventLatches` на всех чипах и обновлением `lastRecoverAttempt` для всех. (3) S11 (обе ветки CELL) передаёт `--no-startup-reset`. (4) Версия 1.3.6, README, аудит.

**Tech Stack:** C++17, Catch2 (`ThirdParty/catch.hpp`), host g++ без CMake для тестов, CMake/Ninja aarch64 cross-build, POSIX shell.

**Spec:** `!docs/LT8619C_project_audit.md` (§10 — инцидент 7-го включения), `!docs/LT8619C_dead_screen_investigation.md` (§5.5, §7, §9), логи платы 2026-12-22 (boot с чёрным i2c-2).

## Global Constraints

- Не коммитить, не пушить, не деплоить на плату, не перезагружать плату, не гасить экран без явного запроса.
- Host-тесты компилируются и проходят без CMake (команды в заголовках `Tests/*.cpp`).
- `.scl`-лог: одна JSON-строка на событие в `/var/log/lontium-recover.log`.
- aarch64 cross-build — чисто, без warnings.
- Файлы-мишени: `Include/App.h`, `Source/App.cpp`, `Include/LontiumRecoverer.h`, `Source/LontiumRecoverer.cpp`, `Tests/test_app_parse.cpp`, `Tests/test_recoverer.cpp`, `Scripts/S11lontium-config`, `Include/Version.h`, `README.md`, `!docs/LT8619C_project_audit.md`, `!docs/LT8619C_dead_screen_investigation.md`.

## Review Focus

- **Само-триггер CleanSourceRelock:** HPD-ре-переговоры чипа B в `PulseResetAndReinitAll` сбрасывают/перелокируют уже re-init'ленный чип A и заново ставят его loss-latch → немедленный повторный heal. Защита: финальный `ClearEventLatches` на всех чипах после `PulseResetAndReinitAll` + `lastRecoverAttempt = now` для всех чипов (gap 5 s rate-limited-еджит).
- **Loss-latch при сброшенном локе:** тяжёлый source cut при отсутствующем входе не нужен — условие `linkLocked` (rxLock && lvdsLock); деградация без лока лечится обычным degradation-путём, чей re-init чистит latch'и.
- **Supervisor-рестарт recoverer'а (S11-цикл):** `--no-startup-reset` действует и при рестарте после crash — чипы уже сконфигурированы, health-монитор подхватит деградацию; startup-reset там не нужен.
- **Rate limits:** heal по loss-latch расходует окно recoveries (`recoverWindowCount++`) и ставит gap 5 s; полное окно — edge не теряется (правило `lossLatchSeen` не менять).
- **Отсутствие fb0/blank:** `SetFbBlank` best-effort (ofstream не открылся → продолжаем), crash недопустим.

---

### Task 1: `--no-startup-reset` для `--recover`

**Files:**
- Modify: `Include/App.h` (Config), `Source/App.cpp` (Parse, WorkRecover), `Include/LontiumRecoverer.h` (конструктор), `Source/LontiumRecoverer.cpp` (конструктор)
- Test: `Tests/test_app_parse.cpp`

**Interfaces:**
- `App::Config::startupReset` — `bool`, default `true`.
- `LontiumRecoverer` constructor: 8-й позиционный параметр `bool startupReset = true` (после `heartbeatPath`).

- [ ] **Step 1: Failing tests** в `Tests/test_app_parse.cpp`: в кейсе «defaults» добавить `REQUIRE(cfg.startupReset == true);`; новый кейс: `--recover` → `startupReset == true`; `--recover --no-startup-reset` → `startupReset == false`.
- [ ] **Step 2: Run** build+run app_parse-тестов (команда как в заголовке файла, с `Source/App.cpp` и driver TUs) — expect compile failure (нет члена `startupReset`).
- [ ] **Step 3: Implement:** option `("no-startup-reset", "Recover: skip the startup reset pulse and re-init (the boot script has already initialized the chips)")`; `config.startupReset = parse.count("no-startup-reset") == 0;`; передать в конструктор; в конструкторе `if (startupReset) PulseResetAndReinitAll();` (GPIO открывается всегда). Обновить doc-комментарии (`--recover` help и конструктор).
- [ ] **Step 4: Run** — expect pass.

### Task 2: loss-latch edge → clean source re-lock

**Files:**
- Modify: `Include/LontiumRecoverer.h`, `Source/LontiumRecoverer.cpp`
- Test: `Tests/test_recoverer.cpp`

**Interfaces:**
- `static LossEdgeAction DecideLossEdgeAction(bool latchSet, bool seen, bool rateLimited, bool linkLocked);` (4-й параметр).
- Удалить `InvariantsClean` (объявление + определение).
- `CleanSourceRelock()`: blank 4 → 2 s → blank 0 → 2 s → `PulseResetAndReinitAll()` → `ClearEventLatches()` на всех устройствах (try/catch каждое).
- `PulseResetAndReinitAll()`: дополнительно `_state[j].lastRecoverAttempt = now;` для всех `j`.
- Heal-ветка обработчика: лог «loss latched (chip went through a lock loss): clean source re-lock», `lastRecoverAttempt = now`, `++recoverWindowCount`, `CleanSourceRelock()` (он уже делает `VerifyAfterReinit` на все), `softRelockFails = 0`, `persistCycles = 0`, `forceFullSnapshot = true`, `chipStates[i] = "degraded"`, `continue`.

- [ ] **Step 1: Failing tests** в `Tests/test_recoverer.cpp`: заменить кейс `DecideLossEdgeAction` на 4-аргументный: Heal только при `(true,false,false,true)`; None для no-latch / seen / rate-limited / `linkLocked=false`.
- [ ] **Step 2: Run** recoverer-тесты (команда в заголовке) — expect compile failure (4 аргумента).
- [ ] **Step 3: Implement** по Interfaces; вычислить в loss-latch-блоке `rxLockUp`/`lvdsLockUp` из `shown` (тот же `K80(Reg80::PllLock)`), передать `rxLockUp && lvdsLockUp`. Правило обновления `lossLatchSeen` не менять.
- [ ] **Step 4: Run** — expect pass.

### Task 3: S11 передаёт `--no-startup-reset`

**Files:**
- Modify: `Scripts/S11lontium-config` (обе ветки CELL-64/CELL-71: добавить флаг в recoverer-команду; обновить устаревший комментарий про «1.3.5 recoverer constructor pulses the shared reset GPIO»)

- [ ] **Step 1: Edit** обе recoverer-инвокации.
- [ ] **Step 2: Verify** `sh -n Scripts/S11lontium-config` — exit 0.

### Task 4: Version, README, docs

**Files:**
- Modify: `Include/Version.h` (1.3.5 → 1.3.6), `README.md` (таблица опций + строка про loss-latch → clean source re-lock), `!docs/LT8619C_project_audit.md` (новый §10: инцидент 7-го включения, i2c-2 чёрный при чистых инвариантах, причины и фикс — история не удалять), `!docs/LT8619C_dead_screen_investigation.md` (краткое дополнение: второй инцидент, чистые инварианты, эскалация без гейта).

- [ ] **Step 1: Edit** все четыре файла.

### Task 5: Верификация (без деплоя)

- [ ] **Step 1: Run** весь host-тестовый набор (все 5 файлов `Tests/test_*.cpp` по командам из их заголовков) — expect: все pass, 0 failures.
- [ ] **Step 2: Run** aarch64 cross-build (`cmake --build cmake-build-release`) — expect: чисто, без warnings.
- [ ] **Step 3: Report** фактические счётчики тестов и результат сборки; деплой/реboot — только после явного запроса.
