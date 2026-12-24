# План: выравнивание алгоритмов восстановления с прошивкой коллеги

**Дата:** 2026-12-23
**Спецификация:** сравнительный разбор 2026-12-23 (cppLontium vs `HdmiLvdsSplitter`):
алгоритмы и регистры коллеги — `HdmiLvdsSplitter/docs/ANALYSIS.md`, нашего кода —
`!docs/LT8619C_code_analysis.md` (§6, §7, §16.1).
**Исходная точка:** HEAD `f15889e` + незакоммиченные фиксы 1.3.6.
**Статус:** Tasks 1–5 и 7 выполнены 2026-12-23 (host-сборка и тесты зелёные,
на плате не проверялось); Task 6 не выполнялся.

## Контекст

Аппаратно платы идентичны (TMDS-делитель на оба чипа, DDC+HPD только у мастера,
две панели). Вся разница — в firmware. Прошивка коллеги проверена в поле именно
на нашей конфигурации. Переносим её четыре проверенных паттерна:

1. **Хирургический кик** — в lock-цикле сбрасывается только LVDS PLL
   (`0x0E: 0xFD→0xFF`), RX-сторона (`0x09`/`0x0A`) не трогается.
2. **Сильный гейт** перед TX-конфигурацией — у коллеги `0x44.3` И `0x13.0`
   проверяются в **двух отдельных I2C-транзакциях** в одной итерации опроса,
   успех — на **первой** подходящей итерации (до 200 × 50 мс), без требования
   N последовательных сэмплов; после гейта (даже FAILED) — `delay(300)`.
   Переносим сам гейт + 300 мс settle, но **усиливаем** его: один опрос =
   обе проверки, `StableConsec = 4` последовательных успешных опроса (100 мс),
   затем `TxFixSettleMs = 300`. N-последовательных сэмплов у коллеги **нет** —
   это наше требование (усиление/инференс, не «проверенный паттерн»).
3. **Безусловная пересборка** на TMDS-фронте — даже при провале гейта TX-блок
   дописывается (чип не остаётся «наполовину» настроенным); у коллеги
   `delay(300) → RxReset(chip1/chip2) → configLVDS(chip1/chip2)` выполняется
   безусловно после гейта.
4. **Симметричный порядок + ленивость к источнику** — при общем сбросе: сначала
   handshake на всех чипах, потом video-path на всех; source-косновения (HPD/EDID)
   — только после N повторных chip-side пересборок.

**Не переносим:** слепоту коллеги (наша детекция — loss-latch + health —
остаётся), его 50-мс цикл (наш 500-мс tiered-полл), HPD/EDID «2 раза за жизнь»
(нам нужны source-действия как последнее средство — `CleanSourceRelock`).

**Ограничения:** не коммитить и не пушить (коммиты — только по явному запросу
пользователя); не трогать плату и не деплоить (раздел «Верификация на плате» —
отдельный, только по явному запросу).

**Тестовая инфраструктура:** Catch2 в `Tests/`, сборка без CMake по шаблону
из шапки каждого тест-файла. `I2cDevice` — конкретный класс (не мокать),
поэтому регистровые последовательности извлекаются в **чистые ядра** с
read/write-колбэками (seam) и тестируются так; поведение методов, работающих
через живой I2C, юнит-тестами не покрывается и верифицируется на плате.

---

## Task 1. Хирургический кик: `KickPlls` → только LVDS PLL

**Файлы:**
- `Include/LontiumDevice.h` — aliases + декларация ядра
- `Source/LontiumDevice.cpp` — `KickPlls` (:784)
- `Tests/test_device_sequences.cpp` — **новый** файл

**Шаг 1 (красный).** Создать `Tests/test_device_sequences.cpp`:

```cpp
// Native unit tests for the register-sequence cores (KickPllsCore, StableGate).
//
// Build and run on host x86 without CMake:
//   g++ -std=c++17 -I Include -I ThirdParty
//       Tests/catch_main.cpp Tests/test_device_sequences.cpp
//       Source/LontiumDevice.cpp Source/I2cDevice.cpp Source/GpioDevice.cpp
//       Source/LontiumHealth.cpp Source/Log.cpp -o /tmp/opencode/sequence_tests
//   /tmp/opencode/sequence_tests

#include <catch.hpp>

#include "LontiumDevice.h"

TEST_CASE("KickPllsCore: only the LVDS PLL (0x0E bit1) is pulsed; the RX side is untouched")
{
    std::vector<std::pair<uint8_t, uint8_t>> writes;
    LontiumDevice::KickPllsCore([&] (const uint8_t reg, const uint8_t value) {
        writes.emplace_back(reg, value);
    });
    REQUIRE(writes.size() == 2);
    REQUIRE(writes[0] == std::make_pair(0x0E, 0xFD)); // LVDS PLL in reset
    REQUIRE(writes[1] == std::make_pair(0x0E, 0xFF)); // released
    for (const auto &w : writes)
        REQUIRE(w.first == 0x0E); // no 0x09/0x0A: a kick must not force RX re-acquisition
}
```

Собрать по шапке → **компиляция падает** (`KickPllsCore` не существует) = красный.

**Шаг 2 (зелёный).** В `LontiumDevice.h` — в **public-секции** (до `private:`
:457: `KickPlls` на :501 приватный, а тест обращается к ядру напрямую):

```cpp
    // Testable register-sequence cores (pure: driven by read/write
    // callables; no I2C, no bank selection, no device lock).
    using RegRead  = std::function<uint8_t (uint8_t)>;
    using RegWrite = std::function<void (uint8_t, uint8_t)>;

    // Pulses only the LVDS PLL (0x0E bit1): the field-proven kick from the
    // reference firmware. The RX side (0x09/0x0A) must stay untouched.
    static void KickPllsCore (const RegWrite &write);
```

В `LontiumDevice.cpp` заменить `KickPlls` (:784–801) на:

```cpp
void LontiumDevice::KickPllsCore (const RegWrite &write)
{
    // 0x0E with bit1 (LVDS PLL) cleared: only the LVDS PLL goes into reset
    // and back. The previous version already wrote 0xFD/0xFF for 0x0E, but
    // additionally pulsed the RX HW lock reset (0x09 bit0) and the LVDS
    // lock-detect reset (0x0A bit6) on every kick: each kick could force a
    // full RX re-acquisition at exactly the moment a marginal CDR was
    // re-locking, i.e. the kick could create the crooked re-lock it was
    // meant to cure.
    write(Reg60::PllSoftReset,
          Bits(PllReset::RxCal, PllReset::RxPll, PllReset::RxPi0, PllReset::RxPi1, PllReset::RxPi2, PllReset::Ac, PllReset::ClkGen));
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    write(Reg60::PllSoftReset, 0xFF);
}

void LontiumDevice::KickPlls () const
{
    DeviceLock lock(_lockPath);
    SelectBank(Bank::RxTx);
    KickPllsCore([this] (const uint8_t reg, const uint8_t value) {
        _i2c.WriteReg(reg, value);
    });
}
```

(Проверка значений: `Bits(...без LvdsPll...)` = 0xFD — бит1 сброшен, бит0
ClkGen включён; как у коллеги. `<functional>` в хедере уже есть — `WaitFor`
берёт `std::function`.)

Обновить doc-комментарий `KickPlls` в хедере (:493–501): заменить ошибочное
«0x60:0x0D bit0» на «surgical LVDS-PLL kick only (0x60:0x0E: 0xFD→0xFF);
RX-side pulses (0x09/0x0A) live in RxReset» — старый комментарий неверно
указывал `0x0D` и не описывал `0x0E`.

**Шаг 3.** Прогнать тест → зелёный. Полная сборка (`cmake --build`) + все
существующие тесты (`Tests/`) — регрессия.

**Шаг 4.** Не коммитить.

---

## Task 2. Единый гейт стабилизации + settle перед TX-конфигурацией

**Файлы:**
- `Include/LontiumDevice.h` — константы + `StableGate`
- `Source/LontiumDevice.cpp` — `LvdsInitTolerant` (:905–934)
- `Tests/test_device_sequences.cpp` — дописать тест

**Шаг 1 (красный).** В `test_device_sequences.cpp` добавить:

```cpp
TEST_CASE("StableGate: both flags in the same poll (two reads), N consecutive, one miss resets the streak")
{
    // Scripted register reads: (0x44 value, 0x13 value) per poll; the last
    // entry repeats (timeout case). StableGate reads 0x44 then 0x13 in each
    // poll, so the script index advances once per completed pair.
    auto gate = [] (const std::vector<std::pair<uint8_t, uint8_t>> &script, const int consec, const int timeoutMs) {
        int poll = 0;
        return LontiumDevice::StableGate(
            [&] (const uint8_t reg) -> uint8_t {
                const auto &s = script[std::min(poll, static_cast<int>(script.size()) - 1)];
                if (reg == 0x13)
                    ++poll; // advance after the (0x44, 0x13) pair
                return reg == 0x44 ? s.first : s.second;
            },
            timeoutMs, 1, consec);
    };

    const std::pair<uint8_t, uint8_t> up{0x08, 0x01};   // 0x44.3 set, 0x13.0 set
    const std::pair<uint8_t, uint8_t> down{0x00, 0x00};

    // Four consecutive up polls pass a gate of 4.
    REQUIRE(gate({down, up, up, up, up}, 4, 500));
    // A broken sample in the middle resets the streak: 4 more up polls needed.
    REQUIRE(gate({up, up, down, up, up, up, up}, 4, 500));
    // Only one flag up never passes.
    REQUIRE_FALSE(gate({{0x08, 0x00}}, 2, 500));
    // Neither flag up: bounded timeout, false.
    REQUIRE_FALSE(gate({down}, 2, 500));
}
```

Собрать → **компиляция падает** (`StableGate` не существует) = красный.

**Шаг 2 (зелёный).** В `LontiumDevice.h` (:75–80) заменить:

```cpp
    static constexpr int ClkDetWaitMs    = 10000; ///< TMDS clock present (0x43.7)
    static constexpr int ClkStableWaitMs = 10000; ///< recovered clock stable (0x44.3)
    static constexpr int HsyncWaitMs     = 10000; ///< hsync detected (0x13.0)
```

на:

```cpp
    static constexpr int ClkDetWaitMs    = 10000; ///< TMDS clock present (0x43.7)
    static constexpr int StableGateMs    = 10000; ///< unified stability gate budget (0x44.3 AND 0x13.0 together)
    static constexpr int StableConsec    = 4;     ///< consecutive stable gate polls required
    static constexpr int StablePollMs    = 100;   ///< gate poll interval
    static constexpr int TxFixSettleMs  = 300;   ///< settle after the gate, before the first TX write
```

(Греп подтвердил: `ClkStableWaitMs`/`HsyncWaitMs` используются только в
`LvdsInitTolerant` — удалять безопасно.)

Декларация рядом с `KickPllsCore`:

```cpp
    // Unified stability gate: 0x44.3 (ClkStable) and 0x13.0 (HsyncDet) must
    // both be up in the SAME poll (two separate register reads, 0x44 then
    // 0x13) for `consecutive` polls. One stable sample on a 100 ms poll can
    // be a transient of a still-settling source; the LVDS PLL must not be
    // configured on an unstable pixel clock.
    [[nodiscard]] static bool StableGate (const RegRead &read, const int timeoutMs, const int intervalMs, const int consecutive);
```

В `LontiumDevice.cpp`:

```cpp
bool LontiumDevice::StableGate (const RegRead &read, const int timeoutMs, const int intervalMs, const int consecutive)
{
    int run = 0;
    return WaitFor([&read, &run, consecutive] {
        try
        {
            const bool stable = (read(Reg80::FreqStatus) & Bit(FreqStatus::ClkStable)) != 0;
            const bool hsync  = (read(Reg80::HsyncDet) & Bit(HsyncDet::Detected)) != 0;
            run = (stable && hsync) ? run + 1 : 0; // one broken sample resets the streak
        }
        catch (...)
        {
            run = 0; // a NACK is also a broken sample
            throw;   // WaitFor treats it as "not ready yet" and keeps polling
        }
        return run >= consecutive;
    },
    timeoutMs, intervalMs);
}
```

В `LvdsInitTolerant` (:905–934) — два отдельных `WaitFor` (ClkStable, Hsync)
заменить единым гейтом + settle:

```cpp
    // Unified stability gate (reference-firmware pattern): ClkStable (0x44.3)
    // and HsyncDet (0x13.0) must be up TOGETHER for StableConsec consecutive
    // polls; the previous two separate bounded waits could pass on a single
    // transient sample each.
    if (!StableGate([this] (const uint8_t reg) { return _i2c.ReadReg(reg); },
                    StableGateMs, StablePollMs, StableConsec))
    {
        (void) TolerantSelect(Bank::Default);
        if (failure != nullptr)
            *failure = "input not stable (unified gate)";
        return false;
    }

    // Settle: the gate just passed; give the recovered clock a beat of quiet
    // before the first TX write (reference firmware: 300 ms).
    std::this_thread::sleep_for(std::chrono::milliseconds(TxFixSettleMs));
```

**Doc-комментарии (в том же task).** Task 2 меняет семантику ожиданий —
обновить комментарии в `Include/LontiumDevice.h`:
- `LvdsInit` (:316–331) — вместо «three waits, up to 10 s each» описать
  `ClkDetWaitMs` → `StableGate` (`0x44.3` + `0x13.0`, `StableConsec = 4`,
  `StablePollMs = 100`, `StableGateMs = 10 с`) → `TxFixSettleMs = 300`;
- `Init` (:420–422), `Recover` (:435–436), `LvdsInitTolerant` (:474–475) —
  та же формулировка (единый гейт, а не «stable clock or hsync within 10 s»).

**Шаг 3.** Тесты → зелёный. Полная сборка + все тесты. Не коммитить.

---

## Task 3. Безусловная пересборка на TMDS-фронте

**Файлы:**
- `Include/LontiumDevice.h` — параметры `LvdsInitTolerant` / `Recover`
- `Source/LontiumDevice.cpp` — оба метода
- `Source/LontiumRecoverer.cpp` — source-appeared-ветка (:273)

Юнит-тестов нет (последовательность идёт через живой `I2cDevice`, не мокать);
верификация — сборка + плата. Риск контролируется тем, что гейт по-прежнему
работает: флаг меняет только поведение **при его провале**.

**Шаг 1.** `LvdsInitTolerant (std::string *failure, bool rebuildOnGateFail = false)`:
- провал `ClkDetWaitMs` → **всегда** abort (часов нет — конфигурировать нечего;
  у коллеги триггер — наличие часов, гейт — стабилизация);
- провал единого гейта: при `rebuildOnGateFail == true` —
  `*failure = "input not stable (gate), TX configured anyway (forced rebuild)"`
  и **продолжить** (без `return false`); при `false` — как сейчас.

**Шаг 2.** В `Include/LontiumDevice.h` (:439): `bool Recover () const;` →
`bool Recover (bool rebuildOnGateFail = false) const;` (дефолтный аргумент
сохраняет совместимость с `App.cpp:269` и вызовами `Recover()` в recoverer'е).
В реализации (:1201) вместо бросающего `LvdsInit()` вызвать
`LvdsInitTolerant(&failure, rebuildOnGateFail)` и бросить
`std::runtime_error(failure)` только при abort (ClkDet-ветка); при успешной
настройке с непустым `failure` — лог-предупреждение (гейт провален, но TX
сконфигурирован). Обновить doc-комментарий `Recover` (:433–437): описать
`rebuildOnGateFail` и что провал гейта при `true` не бросает.

**Шаг 3.** В `LontiumRecoverer.cpp` :273 (source appeared):
`_devices[i].Recover(true)` — фронт теперь всегда доводит чип до полного
состояния, как у коллеги после гейта (даже при FAILED: `delay(300) → RxReset →
configLVDS`).

**Шаг 4.** Полная сборка + все тесты. Не коммитить.

---

## Task 4. Симметричный порядок пересборки в `PulseResetAndReinitAll`

**Файлы:**
- `Include/LontiumDevice.h` — новый метод
- `Source/LontiumDevice.cpp` — реализация
- `Source/LontiumRecoverer.cpp` — `PulseResetAndReinitAll` (:744)

Юнит-тестов нет (нужны живые устройства); верификация — плата.

**Шаг 1.** Новый метод в `LontiumDevice` (рядом с `Recover`):

```cpp
    // The video-path rebuild without the source handshake: RxReset ->
    // LvdsInit -> LockDetect -> LvdsSoftReset -> AdjustSyncPolarity ->
    // ColorConfig -> ClearEventLatches. Lets the recoverer rebuild every
    // chip's video path after the shared handshake phase, symmetrically.
    [[nodiscard]] bool RebuildVideoPath (std::string *failure) const;
```

```cpp
bool LontiumDevice::RebuildVideoPath (std::string *failure) const
{
    DeviceLock lock(_lockPath);
    RxReset();
    if (!LvdsInitTolerant(failure, true))
        return false;
    const bool locked = LockDetect();
    LvdsSoftReset();
    AdjustSyncPolarity();
    ColorConfig();
    ClearEventLatches();
    return locked;
}
```

**Видимость.** В `Include/LontiumDevice.h`:
- `RebuildVideoPath` — в **public**-секции (рядом с `Recover` :439);
- `RenegotiateHpd` сейчас **private** (`:457 private`, `:468`) — перенести
  объявление в public (например, сразу после `RecoverLink` :455) или добавить
  публичную обёртку; иначе `_devices[j].RenegotiateHpd(_edid)` из
  `LontiumRecoverer` не скомпилируется. Doc-комментарий (:458–468) перенести
  вместе с объявлением.
- `DeviceLock` рекурсивный (depth-counter, :60–135), поэтому `DeviceLock` в
  `RebuildVideoPath` и вложенные блокировки `RxReset`/`LvdsInitTolerant`/...
  корректны.

**Шаг 2.** `PulseResetAndReinitAll` (:744–786): заменить один цикл
`RecoverLink` на два:

- **Фаза 1** (весь обход): `_devices[j].RenegotiateHpd(_edid)` на каждом
  чипе; NACK-исключение — лог и дальше по чипам (chips независимы на этой фазе).
- **Фаза 2** (весь обход): `_devices[j].RebuildVideoPath(&failure)`; вся
  текущая bookkeeping (`recoverFails` через `RecoverFailsAfterReinit`,
  `lastAttemptWasReneg = true`, lastHardReset, lastRecoverAttempt,
  persistCycles, awaitingHeal, `VerifyAfterReinit(j)`) — во второй фазе, в
  отдельном try/catch на чип (как сейчас в `PulseResetAndReinitAll`; в catch —
  те же lastHardReset/lastRecoverAttempt/renegFails). Heartbeat-записи — в
  обеих фазах. Фаза 2 выполняется для всех чипов даже после исключения фазы 1
  на одном из них (video-path чипов независим).

Комментарий: «симметричный порядок (reference firmware: all RxReset, then all
configLVDS): при общем источнике per-chip `RecoverLink` переплетает полный
ребилд одного чипа с handshake соседа; сосед перелокивается посреди чужого
ребилда и может перелокироваться криво».

**Шаг 3.** Полная сборка + все тесты. Не коммитить.

---

## Task 5. Лестница: source-косновения позже

**Файлы:**
- `Include/LontiumRecoverer.h` — `ReNegotiateAfter` (:209)
- `Source/LontiumRecoverer.cpp` — `DecideStallAction` (:59), cap эскалации (:410)
- `Tests/test_recoverer.cpp` — тест эскалации (:66–72)

**Шаг 1 (красный).** Обновить `test_recoverer.cpp`:

```cpp
TEST_CASE("DecideStallAction: escalation ladder Recover x2 -> RecoverLink -> HardReset")
{
    REQUIRE(LontiumRecoverer::DecideStallAction(true, 30, 30, 0, false) == StallAction::Recover);
    REQUIRE(LontiumRecoverer::DecideStallAction(true, 30, 30, 1, false) == StallAction::Recover);    // new: chip-side repeat
    REQUIRE(LontiumRecoverer::DecideStallAction(true, 30, 30, 2, false) == StallAction::RecoverLink);
    REQUIRE(LontiumRecoverer::DecideStallAction(true, 30, 30, 3, false) == StallAction::HardReset);
    REQUIRE(LontiumRecoverer::DecideStallAction(true, 30, 30, 7, false) == StallAction::HardReset);
}
```

Прогнать → **падает** (сейчас escalation 1 → RecoverLink, 2 → HardReset;
тест ждёт 1 → Recover, 2 → RecoverLink) = красный.

**Шаг 2 (зелёный).**
- `DecideStallAction` (:59–68): `escalation <= 1 → Recover; == 2 → RecoverLink;
  else HardReset` (это отдельная stall-лестница, не путать с
  `RecoverFailsAfterReinit`/`recoverFails`).
- `:410`: `std::min(_state[i].lvdsStallEscalation + 1, 2)` → cap **3**
  (иначе новый уровень 3 недостижим; `grep -n lvdsStallEscalation` — других
  cap'ов нет).
- `Include/LontiumRecoverer.h` :209: `ReNegotiateAfter = 3` → **5**
  (в **degradation**-ветке `recoverFails >= ReNegotiateAfter` :613 — 5
  chip-side `Recover` с хирургическим киком и сильным гейтом до первого
  HPD/EDID-цикла; `HardResetAfter = 3` не меняется — это число неудачных
  HPD-циклов, а не chip-side попыток).
- Комментарии и тест: `LontiumRecoverer.h` :125 (`@param escalation`:
  `0–1 = Recover, 2 = RecoverLink, 3+ = HardReset`), :360
  (`lvdsStallEscalation`), :44–48 (описание лестниц);
  `Tests/test_recoverer.cpp` :66–72 — переименовать кейс в «Recover x2 →
  RecoverLink → HardReset» и обновить ожидания (см. Шаг 1).

**Шаг 3.** Тесты → зелёный. Полная сборка + все тесты. Не коммитить.

---

## Task 6 (опционально). A/B: TX-блок коллеги

**Только если на плате появятся артефакты на уровне панели.** Иначе — не
выполнять (YAGNI; текущий TX-блок работает, это второй референс, а не фикс).

**Файлы:** `Include/LontiumConfig.h`, CLI-парсер (app), `LontiumDevice.cpp`
(`LvdsInitTolerant`, `RxReset`), `Tests/test_app_parse.cpp`.

- Новый флаг `--tx-ref sdk|colleague` → поле `LontiumConfig::txRef`
  (`enum class TxRef : uint8_t { Sdk = 0, Colleague = 1 }` + `strToTxRef`
  по образцу соседних `strTo*`).
- При `TxRef::Colleague` в `LvdsInitTolerant`: `0x06 = 0xE7`, `0x59 = 0x60`
  (**DE-режим** — панель должна его принимать, A/B только с согласия
  пользователя), `0xA0 = 0x58` одностадийно (без финального `0x18`),
  `0xA8` пульс `0x07 → 0x00`, финал `0x04 = 0xE7`.
- `RxReset` **не трогаем**: наш stage 1 уже пишет `0x0E = 0xBF`, `0x09 = 0xFD`
  — последовательность совпадает с коллегой (в старых доках ошибочно значились
  `0xFE`/`0xF7`; см. поправку в `!docs/LT8619C_code_analysis.md` §6.5).

TDD: сначала кейс в `test_app_parse.cpp` на разбор `--tx-ref` (красный),
потом реализация (зелёный). На плате — отдельно, по явному запросу.

---

## Task 7. Документация

- `!docs/LT8619C_code_analysis.md`: §6.5 (RxReset), §6.6 (хирургический кик),
  §6.9 (единый гейт + settle), §6.10 (`LvdsSoftReset`), §6.15
  (`Recover(rebuildOnGateFail)`, `RebuildVideoPath`), §7.2 п. 6/8 (лестницы,
  `ReNegotiateAfter=5`, cap 3), §7.4 (2-фазный `PulseResetAndReinitAll`),
  §8.1 (регистры), §16.1 (таблица расхождений), §17 (трасса) — снять пометки
  «план» и описать фактическое состояние после Tasks 1–5.
- `!docs/LT8619C_project_audit.md` §8: статус — отметить, какие находки
  закрыты этим циклом изменений (кик = RX re-acquisition, гейт по одному
  сэмплу, HPD-циклы в середине лестницы, порядок пересборки).

---

## Порядок и зависимости

1 → 2 → 3 → 4 → 5 → (6) → 7.
Tasks 3–5 зависят от seam'ов из 1–2. Task 6 опционален и идёт последним.
После каждого task: полная сборка + весь тест-набор. Коммиты — только
по явному запросу.

## Что НЕ меняется (явно)

- Детекция: loss-latch + health-набор 65 регистров, tiered-полл — на месте
  (у коллеги её нет; наша — преимущество).
- `CleanSourceRelock` — остаётся последним средством для «locked, но мёртв».
- Watchdog, flock-сериализация, heartbeat — без изменений.
- EDID: наш `0x07` + 5×63 Б (лимит i2c-dev) — функционально эквивалентно
  `0x03` + burst 256 Б коллеги (согласовано в сравнении); не менять.
- Boot-инициализация (S11) — не затрагивается этим планом; вопрос
  «конфигурация под нестабилизированным источником» — отдельная работа.

## Верификация на плате (отдельный шаг, ТОЛЬКО по явному запросу)

Плата 169.254.200.1 (root/root), сейчас на 1.3.5, i2c-2 чёрный.

1. Собрать, задеплоить, 3–5 циклов питания.
2. По `.scl`-логу проверить:
   - кик = ровно `0x0E: 0xFD → 0xFF` (без `0x09`/`0x0A`);
   - гейт: 4 последовательных стабильных сэмпла + 300 мс settle перед TX-блоком;
   - i2c-2 не уходит в чёрный после старта (инцидент 7-го включения не повторяется);
   - обе панели живы в стационаре;
   - в середине лестницы HPD-циклов нет, пока в degradation-ветке chip-side
     `Recover` не повторился 5 раз (`ReNegotiateAfter`) или stall-эскалация
     не дошла до 2 (два chip-side `Recover` на уровнях 0 и 1, затем RecoverLink).
3. Ручная откатка на 1.3.5 — по запросу.
