# LT8619C Audit Fixes Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Устранить Critical/Important находки аудита `cppLontium`, реализовать L1 `.scl`-логирование и разумные Minor-исправления без нарушения работы платы.

**Architecture:** Сначала добавляется мини-логгер `.scl` (JSON Lines) и перевод stderr-логов приложения/recoverer'а/S11. Затем чинятся блокировки и health-движок, recoverer, App, драйвер, скрипты и документация. Каждая задача сопровождается host-тестами там, где логика тестируема без I2C.

**Tech Stack:** C++17, POSIX/Linux, Catch2 (header in `ThirdParty/catch.hpp`), CMake/Ninja, POSIX shell.

**Spec:** `!docs/LT8619C_project_audit.md` (разделы 1–7), `!docs/LT8619C_dead_screen_investigation.md`, `!docs/LT8619C_wait_alignment_plan.md`, `Include/Lt8619c.h`.

## Global Constraints

- Не коммитить, не пушить, не деплоить на плату и не гасить экран без явного запроса.
- Не трогать git-индекс ради исправлений; рабочее дерево уже грязное.
- Один C++-лог на строку в `stderr`: `{ "Logger": "...", "Time": "YYYY-MM-DD HH:MM:SS.ffff", "Level": "...", "Message": "..." }`.
- stdout one-shot команд (`--check`/`--info`/`--dump`/`--test`) сохраняет человеческий формат.
- Host-тесты должны компилироваться и проходить без CMake (как в комментариях `Tests/*.cpp`).

## Review Focus

- Часы платы в 2017 году: время `.scl` остаётся wall-clock, порядок строк монотонен.
- Некорректные/пустые поля JSON-сообщения: кавычки, backslash, переводы строк.
- Конкурентный доступ к bank-регистрам: `GetStatusInfoSettled` и `DeviceLock`.
- Ложные format-change/эскалации при отключённом входе или нестабильном clock.
- Потеря edge/вердикта recovery при rate-limit и stall/loss-latch путях.

---

### Task 1: L1 `.scl` logger

**Files:**
- Create: `Include/Log.h`, `Source/Log.cpp`
- Test: `Tests/test_log.cpp`

**Interfaces:**
- `enum class LogLevel { Trace, Debug, Info, Warn, Error };`
- `std::string SclLogLine(LogLevel level, const std::string &logger, const std::string &message);`
- `void SclLog(LogLevel level, const std::string &logger, const std::string &message);`

- [ ] **Step 1: Write failing tests** for JSON fields, `Time` shape, escaping (`"`, `\`, `\n`, control byte), level mapping.
- [ ] **Step 2: Run** `g++ -std=c++17 -Wall -Wextra -I Include -I ThirdParty Tests/catch_main.cpp Tests/test_log.cpp Source/Log.cpp -o /tmp/opencode/log_tests && /tmp/opencode/log_tests` — expect failure (missing files).
- [ ] **Step 3: Implement** `Log.h`/`Log.cpp`: localtime wall-clock with 4 fractional digits, JSON escaping, level string, thread-safe `std::cerr` write.
- [ ] **Step 4: Run** the log test command — expect all pass.

### Task 2: Critical/Important device fixes

**Files:**
- Modify: `Source/LontiumDevice.cpp`, `Source/I2cDevice.cpp`, `Source/GpioDevice.cpp`, `Include/LontiumDevice.h`, `Include/Lt8619c.h`
- Test: `Tests/test_device_wait.cpp`

- [ ] **Step 1:** Fix trailing-backslash `-Wcomment` in `Tests/test_device_wait.cpp`; add test for `WaitFor` throwing condition bounded if useful.
- [ ] **Step 2:** Implement recursive locked `GetStatusInfoSettled`: acquire `DeviceLock` before settle polling and keep through `GetStatusInfo(true)`.
- [ ] **Step 3:** Add bounded `DeviceLock` acquisition (5 s, `LOCK_NB` polling), `O_NOFOLLOW`, log open/flock/timeout failures via `SclLog`; add `O_CLOEXEC` to I2C fd.
- [ ] **Step 4:** Fix `LockDetect` extra final kick; fix `SweepEq` to read original lane value, restore on flat score, log/use actual kept index, and return `-1` when final `LockDetect` fails.
- [ ] **Step 5:** Restore default bank on `LvdsInitTolerant` failure paths; make `GpioDevice` constructor unexport on mid-init failure; convert Device `std::cerr` to `SclLog`.
- [ ] **Step 6:** Update header comments: `KickPlls`/`SoftResetPlls` actually reset LVDS PLL only, `LvdsSoftReset` resets TX clock generator/LVDS TX controller (not LVDS PLL), 10 s waits, `LockDetect` 3×1 s, `EqLane` RW default 0x02, existing-bank contract.

### Task 3: Health engine fixes

**Files:**
- Modify: `Source/LontiumHealth.cpp`, `Include/LontiumHealth.h`
- Test: `Tests/test_health_engine.cpp`

- [ ] **Step 1: Write failing tests:** C31 stays silent when signal/lock/clock unstable; baseline not seeded and `AcceptFormat`/`ResetAfterReinit` ignore pre-lock/unstable snapshots; 4K60 passes `TimingPlausible` and snapshot consistency; relative clock tolerance; per-latch C40 edge; `WorstDegraded` picks max severity.
- [ ] **Step 2: Implement** gates (`signalPresent && rxLocked && clockStable`) for baseline/C31/AcceptFormat/ResetAfterReinit; cap 600000 kHz; relative `max(4, 0.5%)` tolerance; per-bit C40 edge mask with non-misleading message; max-severity `WorstDegraded`; fix 0xE2 comment.
- [ ] **Step 3:** Run health tests — expect all pass.

### Task 4: Recoverer fixes

**Files:**
- Modify: `Source/LontiumRecoverer.cpp`, `Include/LontiumRecoverer.h`
- Test: `Tests/test_recoverer.cpp`

- [ ] **Step 1: Write failing tests** for loss-edge consumption helper and update pure decision test comments.
- [ ] **Step 2:** Align `_devPaths` with actually opened devices; add `HardResetGapSec` gate to unreachable reset; write heartbeat before long work/per-device (and in reset pulse); use bool verdicts in stall/loss-latch and reset paths; do not consume loss edge when window full; aggregate `VerifyAfterReinit` invariant warnings; convert all stderr to `SclLog`.
- [ ] **Step 3:** Run recoverer tests — expect all pass.

### Task 5: App fixes

**Files:**
- Modify: `Source/App.cpp`, `Include/App.h`, `Tests/test_app_parse.cpp`

- [ ] **Step 1:** Add per-device try/catch in `WorkInfo`/`WorkDump`/`WorkTest` (construction errors in Test report unreachable exit 2 and continue); check `Recover()` bool in `--recover-once`; implement 3-attempt/WARN live timing in deep test; add `WorkMode` default; `--help` exit 0; convert stderr to `SclLog`.
- [ ] **Step 2:** Add/update parse tests as needed; run app parse tests.

### Task 6: Scripts and CMake/README/tools

**Files:**
- Modify: `Scripts/S11lontium-config`, `Scripts/weston-watchdog.sh`, `Scripts/S99weston-watchdog`, `CMakeLists.txt`, `README.md`, `Tools/hdmi-switch.cpp`
- Create: `Toolchains/aarch64-toolchain.cmake` (local ignored toolchain file, as README documents)

- [ ] **Step 1:** S11: D-state wait_for_init does not start recoverer until init exits; `.scl` JSON logging helper replacing dated plain lines; quote explicit device args; timeout 25 s (and deadline-aware remaining time); `exit 0` after start.
- [ ] **Step 2:** Watchdog: add missing recoverer/supervisor trigger with debounce and S11 restart; numeric hb validation; robust `/proc/pid/stat` parsing; `mkdir -p /opt/log`; escape pgrep patterns; explicit args in check.
- [ ] **Step 3:** S99: reduce start TOCTOU with atomic lock dir/pid check.
- [ ] **Step 4:** CMake: move aarch64 compilers to documented toolchain file before `project()`, remove unconditional `if(TRUE)`/`if(FALSE)`, update hdmi-switch comment; README: fix toolchain/test paths/host-build statement/exit codes/add recover-once; hdmi-switch short-write check.
- [ ] **Step 5:** Remove dead `Tools/probe-drm.cpp` or leave with explicit note; prefer removal per audit.
- [ ] **Step 6:** Configure host and aarch64 builds in `/tmp/opencode` (not touching repo build dirs) and run all host tests.

### Task 7: Audit document and verification

**Files:**
- Modify: `!docs/LT8619C_project_audit.md`

- [ ] **Step 1:** Append status section mapping each fixed finding to file/change/test; do not delete history.
- [ ] **Step 2:** Run full host-test suite and builds; inspect `git diff --stat`/status; report exact results and any unaddressed/board-only items.
