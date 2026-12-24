# План: упрощение и оптимизация кодовой базы без потери надёжности

**Дата:** 2026-12-23
**Исходная точка:** HEAD `f15889e` + незакоммиченные изменения после
`!docs/plans/2026-12-23-algorithm-alignment.md` и обмена порядка `--dev` в S11.
**Статус:** выполнен (Tasks 1–6, 2026-12-23); фактические метрики — в `!docs/LT8619C_project_audit.md` §8.9.
**Ограничения:** не коммитить и не пушить; не деплоить и не трогать плату без
явного запроса. Документы и ответы — на русском.

## Цель

Уменьшить случайную сложность и дублирование, не меняя наблюдаемое поведение
драйвера, health-движка, recoverer'а, CLI и скриптов. Надёжность сохраняется не
«в среднем», а поштучно: каждая регистровая последовательность, задержка,
порог, severity, частота debounce, порядок проверок, порядок чипов, rate-limit,
heartbeat и текст диагностики остаются прежними.

### Базовая линия (2026-12-23)

| Область | Строк |
|---|---:|
| `Source/` + `Include/` | 7 224 |
| `Source/LontiumDevice.cpp` | 1 511 |
| `Source/LontiumRecoverer.cpp` | 996 |
| `Source/LontiumHealth.cpp` | 958 |
| `Source/App.cpp` | 794 |
| `Include/LontiumDevice.h` | 606 |
| `Include/Lt8619c.h` | 630 |
| `Tests/` | 1 650 |
| `Scripts/` | 768 |

Цель — не «сократить любой ценой», а убрать повторения и разнести
ответственности. Ожидаемый эффект: `LontiumRecoverer::Run()` становится
обозримым (решения — в чистых функциях, исполнение — в одном месте), из
`LontiumDevice.cpp` уходят повторяющиеся хвосты и циклы чтения, resident-цикл
health перестаёт считать диагностические проверки, а `App.cpp` избавляется от
двух копий трёхпопыточного чтения timing. Ориентир по объёму — минус
300–500 строк в `Source/`+`Include/` без удаления проверок и обработки сбоев;
если задача не даёт выигрыша или повышает риск — она не делается.

## Что НЕ меняем

Это не переписывание и не возврат к минимализму MCU-прошивки:

- **Не трогаем регистровые последовательности и тайминги:** `RxReset`,
  `KickPllsCore`, `StableGate` (`StableConsec = 4`, `StablePollMs = 100`),
  `TxFixSettleMs = 300`, `LvdsInitTolerant`, `LockDetect`, `LvdsSoftReset`,
  `HPD/EDID`, `ColorConfig`, `ClearEventLatches`.
- **Не меняем решения recovery:** пороги `ReNegotiateAfter = 5`,
  `HardResetAfter = 3`, `HardResetGapSec = 30`, `MaxSoftRelocks = 2`,
  `LvdsStallCycles = 30`, `LvdsStallGiveUp = 3`, `ChronicCap = 20`,
  `ChronicHardResetCycles = 100`, `UnreachableResetCycles = 10`,
  `MinRecoverGapSec = 5`.
- **Не удаляем лестницы и защитные механизмы:** stall-, degradation- и
  loss-latch-пути, `CleanSourceRelock`, `PulseResetAndReinitAll` (две фазы),
  `SoftRelock`, `Recover(true)` на source-appeared, `DeviceLock`, tiered-снимки,
  `2-of-3`, rate-limit, heartbeat и watchdog.
- **Не удаляем health-проверки:** все 26 проверок остаются в полном
  `Evaluate()` для `--check`, `--dump`, `--test` и тестов. В resident-цикле
  отключаются только те, что физически не могут повлиять на recovery.
- **Не меняем CLI, exit-коды, формат вывода, имена режимов и S11/`weston-watchdog`.**
- **Не добавляем зависимости, не переписываем CMake, не делаем `--tx-ref`
  (Task 6 прошлого плана остаётся опциональным).**
- **`I2cDevice` не мокаем.** Для тестируемых решений используем чистые функции
  и ядра с callbacks, как в `KickPllsCore`/`StableGate`/`WaitFor`.

## Инварианты, которые должны остаться доказуемо прежними

1. **Порядок в S11:** `--dev /dev/i2c-4 --dev /dev/i2c-2` во всех вызовах;
   `wait_for_lock` и `weston-watchdog --check` не ломаются.
2. **Порядок `WorkInit`:** общий reset GPIO 154, затем `Init` в порядке `--dev`;
   `Init(i2c-4)` первым выполняет HPD/EDID-цикл, `Init(i2c-2)` — вторым.
3. **Порядок `PulseResetAndReinitAll`:** фаза 1 `RenegotiateHpd` на всех,
   фаза 2 `RebuildVideoPath` на всех, отдельный try/catch и bookkeeping на чип,
   `lastRecoverAttempt`/`lastHardReset` обновляются для всех.
4. **Heartbeat:** пишется до/после цикла и перед каждой долгой per-chip
   операцией (снимок, recovery, reset); при исключении логика не прерывает
   обработку второго чипа.
5. **Health:** те же severity, debounce-пороги, приоритет `kFindingPriority`,
   baseline/format-change, `C40`/`C41` edge-семантика, `2-of-3` и поведение на
   partial NACK.
6. **Устройство:** на всех failure-путях bank возвращается в `Default`;
   `RecoverLink`/`RebuildVideoPath` при провале строгого `LvdsInitTolerant`
   возвращают `false` до хвоста; `Recover(true)` при провале гейта пишет
   warning и всё равно конфигурирует TX.
7. **CLI:** справка/версия, разбор аргументов, exit-коды 0/1/2 и текст
   `--check` не меняются.

---

## Task 1. Заморозить поведение тестами (guardrails)

**Файлы:**
- `Tests/test_recoverer.cpp` — дополнить граничные случаи
- `Tests/test_device_sequences.cpp` — при необходимости дополнить
- `Tests/test_health_engine.cpp` — characterization-тесты после Task 5

**Шаг 1.** Зафиксировать базовую линию: полная debug/release сборка и все
наборы тестов; сохранить вывод (число cases/assertions) в отчёте сессии.

**Шаг 2 (характеризация, зелёная на текущем коде).** Добавить тесты на
существующие чистые решения, чтобы рефакторинг не мог незаметно изменить их:

- `DecideStallAction`: границы `escalation` 0, 1, 2, 3 и `rateLimited`.
- `DecideStallCountUpdate`: `Increment` / `Freeze` / `Reset`.
- `DecideLossEdgeAction`: свежий edge, уже виденный edge, rate-limited,
  link не locked.
- `RecoverFailsAfterReinit`: locked → 0, no-lock → `recoverFails + 1`.
- `StableGate`/`KickPllsCore`: уже покрыты; проверить, что тесты остаются
  независимыми от I2C.

**Шаг 3.** Прогнать все наборы; регрессия зелёная. Коммит не делать.

**Критерий готовности:** новые тесты падали бы при изменении границ/порядка
решений; текущий код их проходит.

---

## Task 2. `LontiumDevice`: убрать дублирование хвоста recovery и чтения снимков

**Файлы:**
- `Source/LontiumDevice.cpp`
- `Include/LontiumDevice.h` (только private-объявления/комментарии)

### 2.1. Единый хвост video-path

Сейчас `Init`, `Recover`, `RebuildVideoPath`, `RecoverLink` повторяют один и
тот же блок:

```cpp
const bool locked = LockDetect();
LvdsSoftReset();
AdjustSyncPolarity();
ColorConfig();
ClearEventLatches();
return locked;
```

Вынести private-метод (имя условное, главное — один смысл):

```cpp
bool CompleteVideoPath(); // LockDetect -> LvdsSoftReset -> AdjustSyncPolarity
                          // -> ColorConfig -> ClearEventLatches; возвращает locked
```

**Обязательно сохранить различия вызывающих:**

- `Init`: `CheckChipId` → `RenegotiateHpd` → `RxReset` → строгий `LvdsInit`
  → если `!locked`, warning «LVDS PLL lock not detected» → `CompleteVideoPath`
  → вернуть `locked`.
- `Recover(rebuildOnGateFail)`: `RxReset` → `LvdsInitTolerant` → при провале
  строгого режима throw, при warning продолжить → `CompleteVideoPath`.
- `RebuildVideoPath(failure)`: `RxReset` → `LvdsInitTolerant(failure, true)`;
  если `false` — вернуть `false` **без** `LockDetect`/хвоста → иначе
  `CompleteVideoPath`.
- `RecoverLink(edid)`: `RenegotiateHpd` → `RxReset` → `LvdsInitTolerant` строго;
  если `false` — warning с `" (waiting for source)"` и `return false` без хвоста
  → иначе `CompleteVideoPath`.

`LvdsInitTolerant` остаётся линейной последовательностью записей и sleep'ов:
**не** превращать её в таблицу регистров и **не** менять порядок/задержки.
`DeviceLock` остаётся на внешних методах; вложенный lock в `CompleteVideoPath`
не добавлять (достаточно lock'а вызывающего, если не понадобится отдельный
публичный вызов).

### 2.2. Единый цикл чтения health-регистров

`GetHealthSnapshot()` и `GetHealthSnapshotTier()` повторяют выбор bank,
цикл `TolerantRead`/`TolerantReadVerified`, подсчёт `failedReads`,
`corruptReads`, `totalReads` и возврат в `Default`. Вынести private helper,
принимающий наборы регистров и флаг `verified`:

- полный снимок: `kRxtxRegs` + `kHdmiRegs`, `totalReads = 65`;
- tier: соответствующие массивы, `totalReads = размер tier`.

Сохранить точную семантику:

- при `verified=false` `corruptReads` не растёт;
- при `corrupt=true` `failedReads` не растёт;
- при неудачном `TolerantSelect` `failedReads += размер соответствующей группы`;
- в конце всегда best-effort `TolerantSelect(Bank::Default)`;
- `readsValid = failedReads == 0 && corruptReads == 0`.

### 2.3. Проверка

- Полная debug/release сборка.
- Все тесты (`sequence`, `wait`, `recoverer`, `health`, `log`, `app_parse`).
- Ручная сверка `git diff`: ни одна запись регистра/задержка/порог не
  изменилась; изменилась только факторизация.
- Ожидаемый выигрыш: около 80–120 строк, меньше мест для расхождения
  поведения между `Init`/`Recover`/`RebuildVideoPath`/`RecoverLink`.

---

## Task 3. `LontiumRecoverer`: чистые решения и один исполнитель попыток

**Файлы:**
- `Include/LontiumRecoverer.h`
- `Source/LontiumRecoverer.cpp`
- `Tests/test_recoverer.cpp`

### 3.1. Чистая функция выбора degraded-действия

Вынести условие из ветки degraded в public static pure-функцию (рядом с уже
существующими `DecideStallAction` и др.):

```cpp
enum class DegradedAction
{
    SoftRelock, // lock loss + TMDS present + есть попытки soft relock
    Recover,    // обычный chip-side re-init
    RecoverLink // HPD/EDID re-negotiation после ReNegotiateAfter
};

struct DegradedDecisionInput
{
    bool lockLossFinding;
    bool tmdsPresent;
    int  softRelockFails;
    int  maxSoftRelocks;
    bool reNegotiating;
};

static DegradedAction DecideDegradedAction (const DegradedDecisionInput &in);
```

Правило должно быть **дословно** текущим: `SoftRelock`, если
`lockLossFinding && tmdsPresent && softRelockFails < maxSoftRelocks`; иначе
`RecoverLink`, если `reNegotiating`; иначе `Recover`.

**TDD:** сначала добавить тесты в `test_recoverer.cpp` (красный — функции нет),
затем реализовать и заменить условие в `Run()` (зелёный). Отдельно проверить,
что `softRelockFails == maxSoftRelocks` уводит в `Recover`/`RecoverLink`, а
`lockLossFinding == false` не даёт `SoftRelock`.

### 3.2. Один исполнитель device-действий

Сейчас в `Run()` четыре почти одинаковых блока `try { _devices[i].Recover... }
catch (...) { ++recoverFails; ... }`: source-appeared, stall, loss-latch,
degraded. Ввести private-структуру результата и метод, который только
выполняет действие, логирует его и перехватывает исключение:

```cpp
enum class AttemptAction
{
    Recover,          // Recover(false)
    RecoverForced,    // Recover(true) — source appeared
    RecoverLink,      // RecoverLink(_edid)
    SoftRelock,       // SoftRelock(SoftRelockTimeoutMs)
    CleanSourceRelock // CleanSourceRelock()
    // HardReset остаётся отдельным путём: он сбрасывает все чипы
};

struct AttemptResult
{
    bool        ok = false;         // действие не бросило исключение
    bool        locked = false;     // вердикт device-метода
    bool        needVerify = false; // вызывать ли VerifyAfterReinit
    std::string error;
};

AttemptResult ExecuteAttempt (size_t i, AttemptAction action, const char *logText);
```

Требования к `ExecuteAttempt`:

- пишет heartbeat перед долгой операцией, как сейчас;
- логирует начало действия тем же текстом/уровнем, что текущий код;
- при исключении логирует `Error` и возвращает `ok=false` (не глотает);
- **не** меняет счётчики `recoverFails`, `renegFails`, `softRelockFails`,
  `awaitingHeal`, `persistCycles`, `recoverWindowCount`, `lastRecoverAttempt` —
  это остаётся явным в вызывающем коде, потому что у путей разные правила
  (см. таблицу ниже).

Таблица побочных эффектов, которую нельзя «унифицировать» случайно:

| Путь | Действие | После успеха | При исключении |
|---|---|---|---|
| source-appeared | `Recover(true)` | `recoverFails = RecoverFailsAfterReinit`; `renegFails=0`; `lastAttemptWasReneg=false`; `VerifyAfterReinit`; сброс stall-полей; `persist=0`; `awaitingHeal=true` | `++recoverFails`; лог; `persist=0`; `awaitingHeal=true`; `forceFull=true` (как сейчас) |
| stall | `Recover`/`RecoverLink`/`HardReset` | `escalation=min(+1,3)`; для не-HardReset `recoverFails = RecoverFailsAfterReinit`; `soft=0`; `persist=0`; `awaitingHeal=true`; `VerifyAfterReinit` | `++recoverFails`; если `RecoverLink` — `++renegFails`; `awaitingHeal=false` |
| loss-latch | `CleanSourceRelock` | `soft=0`; `persist=0`; `forceFull=true` (внутри reset все чипы получают `awaitingHeal=true`) | `++recoverFails`; `awaitingHeal=false` |
| degraded | `SoftRelock` | `soft=0`; `recover=0`; `reneg=0`; `persist=0`; `awaitingHeal=false`; re-seed monitor; `forceFull=true` | `++softRelockFails`; лог; переходим к полному re-init в этом же опросе |
| degraded | `Recover`/`RecoverLink` | `soft=0`; `recoverFails = RecoverFailsAfterReinit`; `persist=0`; `awaitingHeal=true`; `VerifyAfterReinit` | `++recoverFails`; если reneg — `++renegFails`; `awaitingHeal=false`; `soft=0` |
| unreachable | `HardReset` | отдельный путь `PulseResetAndReinitAll`; не входит в `ExecuteAttempt` | — |

Если после выноса таблица становится неочевидной, разрешено оставить
bookkeeping в вызывающих методах, но **не** дублировать `try/catch` и вызовы
`_devices[i].*`.

### 3.3. Разбить `Run()` на шаги без изменения порядка

`Run()` сейчас ~560 строк. Разбить тело цикла на private-методы с тем же
порядком вызовов:

1. `RefreshSnapshot(i)` — tiered/full снимок, merge, обработка NACK/исключения.
2. `HandleUnreachable(i, snap, fastOrFull)` — all-NACK, reset после 10 poll.
3. `HandleSourcePresence(i, shown)` — TMDS debounce, `Recover(true)`.
4. `HandleFormatChange(i, shown)` — `FormatChangePending` → `ColorConfig` →
   `AcceptFormat`.
5. `HandleStall(i, snap, shown)` — счётчики stall + `DecideStallAction`.
6. `HandleLossLatch(i, snap, shown)` — edge + `CleanSourceRelock`.
7. `HandleDegraded(i, finding, snap)` — chronic, persist, hard reset,
   soft relock, `Recover`/`RecoverLink`.

Каждый метод возвращает явный признак «этот опрос уже обработан» (`bool` или
enum), чтобы `continue` не терялся. **Порядок проверок и `continue` должен
совпадать с текущим**; `WriteHeartbeat` остаётся в тех же точках. Это
упрощение структуры, не переписывание state machine.

### 3.4. Проверка

- Новые тесты `DecideDegradedAction` + существующие тесты recoverer.
- Сборка debug/release, все тесты.
- `Run()` должен читаться как последовательность шагов; число строк в нём
  заметно меньше, а решения, ранее зашитые в `if`, вынесены в тестируемые
  функции.
- Особое внимание при review: source-appeared, stall-exception, loss-latch
  window-full, chronic-hard-reset и heartbeat не изменили поведение.

---

## Task 4. `LontiumHealth`: разделить полный и resident-набор, сохранить все проверки

**Файлы:**
- `Include/LontiumHealth.h`
- `Source/LontiumHealth.cpp`
- `Source/LontiumRecoverer.cpp` (вызов resident-режима)
- `Tests/test_health_engine.cpp`

### 4.1. Режим вычисления

Добавить в `HealthMonitor`:

```cpp
enum class EvaluationScope
{
    Full,      // все 26 проверок: --check, --dump, --test, тесты
    Resident   // только проверки, способные повлиять на recovery
};

std::vector<Finding> Evaluate (const HealthSnapshot &snap,
                               EvaluationScope scope = EvaluationScope::Full);
```

`Recoverer::DegradationFinding()` вызывает `Evaluate(snap, Resident)`.
`WorkCheck`/`WorkDump`/`WorkTest` и тесты оставляют default `Full`.

**Resident-набор (обоснование):**

- проверки, дающие `Severity::Degraded` или `Severity::Recover`:
  `C01`, `C04`, `C10`, `C11`, `C13`, `C16`, `C17`, `C20`, `C22`, `C23`,
  `C30`, `C32`, `C40`, `C50`;
- проверки, выставляющие `_formatChangePending`:
  `C31`, `C41` (они `Warn`, но нужны recoverer'у для `ColorConfig`).

**Пропускаются только в resident-режиме:** `C12`, `C14`, `C15`, `C21`,
`C24`, `C33`, `C34`, `C42`, `C60`, `C61`. Это `Warn`/`Log`-проверки, которые
нигде в recovery не читаются; `C21` не является триггером stall-пути (тот
сам читает `PllLock`), а `C40`/`C41` остаются включёнными.

Важно: `Resident` не должен менять baseline, `_streaks` пропущенных проверок
и `FormatChangePending` иначе, чем `Full` для включённых проверок. На
partial NACK и `AllFailed` поведение остаётся прежним.

**TDD:**

- Добавить тест: для снапшота, где активна только пропускаемая проверка
  (например, `C14`/`C42`), `Full` возвращает `Warn`, `Resident` — пусто.
- Добавить тест: для каждого actionable-снимка (`C01`, `C04`, `C10`, `C20`,
  `C50`, `C31`/`C41` pending и т. д.) `Resident` даёт тот же
  `WorstDegraded`/`FormatChangePending`, что и `Full`.
- Существующие 70 health-тестов не меняют ожиданий.

### 4.2. Мелкая чистка без удаления проверок

- Вынести повторяющийся `if (bump(...)) active[...] = ...` в приватный helper
  только там, где он не скрывает специфичные гейты и сбросы streak'ов.
- Добавить compile-time/статическую защиту полноты `kFindingPriority`:
  `static_assert` по списку известных ID или тест, что каждый `Cxx` из
  проверок присутствует в приоритете. Сейчас новый ID может тихо выпасть из
  вывода — это исправление, а не упрощение «в минус».
- `ExpectedInvariants` при желании считать один раз на `Evaluate` и передавать
  в `checkC50`, но только если это не раздувает интерфейс. Это опционально.

**Критерий готовности:** все 26 проверок доступны в `Full`; resident-цикл
исполняет 16 проверок вместо 26; результаты recovery и диагностики не
изменились; тесты зелёные.

---

## Task 5. `App.cpp`: один трёхпопыточный sample для `--check` и `--test`

**Файлы:**
- `Source/App.cpp`
- при необходимости `Include/App.h`

Сейчас `WorkCheck::readResolution` и `WorkTest` (live timing) независимо
реализуют почти один и тот же цикл из 3 попыток: первая
`GetStatusInfoSettled(5000/по умолчанию)`, две следующие `GetStatusInfo(true)`,
проверки `readsValid`, `clockStable`, `TimingPlausible`,
`TimingMatchesSnapshot`, накопление `plausible`/`failed`/`corrupt`/`error`.

Вынести в анонимный namespace `App.cpp`:

```cpp
struct TimingSample
{
    bool        matched = false;
    bool        sawValid = false;
    bool        sawStable = false;
    bool        havePlausible = false;
    StatusInfo  plausible {};
    size_t      lastFailed = 0;
    size_t      lastCorrupt = 0;
    std::string lastError;
};

TimingSample SampleSettledTiming (const LontiumDevice &dev,
                                  const HealthSnapshot &snap,
                                  int attempts,
                                  int settleTimeoutMs);
```

- `WorkCheck`: `attempts=3`, `settleTimeoutMs=5000`; форматирование строки
  `resolution`/ошибки остаётся **символьно прежним**.
- `WorkTest`: `attempts=3`, `settleTimeoutMs=SettleWaitMs`; `PASS`/`WARN`/`FAIL`
  и тексты остаются прежними.
- Не менять режим `ProbeMode` устройств и не трогать `WorkInfo`/`WorkDump`.

**Проверка:** сборка debug/release, все тесты; `--check`/`--test` на хосте не
запускаются (нет устройств), поэтому поведение вывода сверяется по diff и
проверяется на плате только по отдельному запросу.

---

## Task 6. Документация, финальная верификация и опциональные follow-up

**Файлы:**
- `!docs/LT8619C_code_analysis.md`
- `!docs/LT8619C_project_audit.md`
- `!docs/plans/2026-12-23-code-simplification.md` (статус)

**Шаг 1.** Обновить описание архитектуры в `LT8619C_code_analysis.md`:
- новые private-хелперы `LontiumDevice` (хвост video-path, чтение снимков);
- `DegradedAction`/`ExecuteAttempt` и разбиение `Run()` на шаги;
- `EvaluationScope::Resident` и список пропускаемых диагностических проверок;
- общий `SampleSettledTiming` в `App.cpp`.

**Шаг 2.** В `LT8619C_project_audit.md` добавить раздел 8.9 с фактическими
результатами: что вынесено, какие тесты добавлены, сколько строк ушло, что
осталось без изменений, что требует проверки на плате.

**Шаг 3.** Финальная проверка:

- `cmake --build cmake-build-debug` и `cmake --build cmake-build-release`;
- все host-тесты из `Tests/` (включая новые);
- `sh -n Scripts/S11lontium-config` и `sh -n Scripts/weston-watchdog.sh`
  (если скрипты не менялись — всё равно прогнать синтаксис);
- `git diff --check`; убедиться, что нет случайных изменений в
  `Scripts/`, `README.md`, регистровых константах и таймингах.

**Шаг 4.** Не коммитить, не деплоить. Проверка на плате — отдельный шаг
только по явному запросу. При запросе минимальный чек-лист:

1. Холодный boot S11: ведущий `i2c-4` инициализируется первым, HPD-цикл
   завершается до `i2c-2`, оба чипа `OK`.
2. `--check`/`--test quick`/`--test deep` — вывод и exit-коды совпадают с
   прежними (кроме ожидаемого отсутствия диагностических warning'ов в
   resident-логе, если они не логировались и раньше).
3. Recovery-сценарии: потеря источника, stall (TMDS+RX lock, нет LVDS),
   loss-latch edge, unreachable 5 с; heartbeat свежий mid-recovery.
4. 10–20 циклов питания: ведомый `i2c-2` не остаётся без запуска.

## Опционально (не входит в обязательные Tasks 1–6)

- **Разнести `LontiumDevice` по файлам реализации** (`LontiumDevice.cpp`,
  `LontiumDeviceHealth.cpp`, `LontiumDeviceDiag.cpp`) без изменения публичного
  API. Это улучшает навигацию, но не уменьшает код; делать только после
  Tasks 1–5 и отдельной оценки, не ломая host-команды сборки тестов.
- **Разгрузить `weston-watchdog.sh`** (430 строк) — только если появится
  реальная эксплуатационная потребность; сейчас скрипт проверен в поле и
  трогать его ради сокращения строк не стоит.
- **`--tx-ref` (Task 6 прошлого плана)** — не делать без явного запроса и
  артефактов на плате.

## Порядок и критерии остановки

1. Task 1 → Task 2 → Task 3 → Task 4 → Task 5 → Task 6.
2. После каждого task — полная сборка и все тесты; регрессия обязательна.
3. Если task увеличивает сложность отладки, размывает поведение или не даёт
   измеримого выигрыша — откатить его локально и не тащить дальше.
4. Главный критерий приёмки: **поведение сохранено, тесты зелёные, новых
   «страховочных» обходов не появилось, а код стало проще читать и менять**.
