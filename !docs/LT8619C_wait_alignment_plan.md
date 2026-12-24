# Выравнивание ожиданий с кодом коллеги — план

> **Для исполнителя:** REQUIRED SUB-SKILL: superpowers:executing-plans (нативно) или superpowers:subagent-driven-development. Шаги по чекбоксам (`- [ ]`).

**Goal:** Во всех местах, где код коллеги ждёт условие чипа, наш код ждёт то же самое условие — через единый bounded-примитив (полли до условия, cap, на таймаут → явная ошибка), без «5 сек и похуй» и без бесконечного ожидания.

**Architecture:** Один `static`-примитив `LontiumDevice::WaitFor(condition, timeoutMs, intervalMs)` — bounded-поллинг: возвращает `true` сразу как только условие встало, `false` по истечении `timeoutMs` (никогда не ∞, NACK внутри условия = «ещё не готово», дальше поллим). Все существующие `for`-циклы ожидания (ClkDet/ClkStable/HsyncDet в `LvdsInitTolerant`, RxLock в `SoftRelock`, re-lock в `RenegotiateHpd`, LVDS-lock в `LockDetect`) переведены на `WaitFor` с именованными константами cap. Отдельно: результат LVDS-lock перестаёт выбрасываться — `Recover`/`RecoverLink`/`RenegotiateHpd` возвращают `bool`, и recoverer эскалирует при re-init без lock.

**Tech Stack:** C++17, host-тесты g++ + Catch2 v2 (без CMake), кросс-билд `cmake --build cmake-build-release -j` (без warnings).

**Spec:** сравнительный анализ ниже (встроен) + `!docs/LT8619C_dead_screen_investigation.md`.

## Global Constraints

- Язык ответов/комментариев: русский; идентификаторы и строки-лог — английский.
- Тесты: `g++ -std=c++17 -I Include -I ThirdParty … -o /tmp/opencode/…` (без CMake). Запуск: бинарник, «All tests passed».
- Кросс-билд: `cmake --build cmake-build-release -j` — **без warnings**.
- **Git не трогать без спроса** (master `0aa4064`, всё в рабочем дереве). Шаги «commit» в этом плане **не выполняются** — коммит только после того, как пользователь даст формат/флоу.
- Не перезагружать плату/экраны. Деплой бинарника: `scp … /usr/sbin/lontium-config.new` + `mv` (прямое перезапись = ETXTBSY).
- `pkill -f "lontium-config.*--recover"` гнать **отдельным коротким** SSH-вызовом (иначе рвёт родительский `bash -c`, SSH exit 255).

## Review Focus

Пять входов, которые spec подразумевает, но юнит-тесты не покрывают — каждый прибит тестом/проверкой к задаче, которая владеет кодом:

1. **Источника реально нет (HDMI cut) во время init** → bounded-ожидания должны упасть по cap с явным «no source», а **не** повесить бут (S11 `wait_for_lock` и так bounded — бут должен пройти дальше). → Task 2 (on-board: cut-вход → init не вешается, чистый failure).
2. **Медленный но валидный lock** (source renegotiates > cap) → cap не должен отклонять его как «не stable»; recoverer до-подождёт. → Task 2 (caps ≥ 10с для трио, намеренно).
3. **«Locked but dead» после re-init** (все lock-биты up, панель чёрная) → один LVDS-lock verdict это **не** ловит (это работа invariant-чека); план не должен ослаблять health/invariant. → Task 3 (инварианты не трогаем).
4. **Чип ушёл в NACK посреди ожидания** → `WaitFor` считает NACK «не готово» и доллит до cap, а не бросает исключение и не рвёт init. → Task 1 (тест с бросающим условием).
5. **Reset-storm** (чип осциллирует на термическом пороге) → ожидания не должны стать tight busy-loop; poll-interval и backoff `MinRecoverGapSec` сохраняются. → Task 2/3 (interval ≥ 50мс, backoff не трогаем).

---

## Сравнительный анализ (spec)

**Коллега (`HdmiLvdsSplitter`) — условия, которые он ждёт:**

| # | Что ждёт | Условие (рег.бит) | Таймаут | При таймауте |
|---|---|---|---|---|
| C1 | стабилизация входного часа (оба чипа) | `ClkStable` 0x44.3 **И** `Hsync` 0x13.0 | 200×50мс = **10с** | `false` |
| C2 | LVDS-PLL lock | `0x87.5` | 20×50мс = **1с**, + reset PLL каждый цикл | `break` |
| C3 | TMDS clock detect (фронт) | `0x43.7` | main-цикл (∞, поллинг 50мс) | — (поллит) |
| C4/C5 | settle-задержки (`RxReset`, `LvdsSoftReset`) | фикс 5..50мс | — | — |

**Мы (`cppLontium`) — что делаем для того же условия:**

| Условие | Коллега | Мы (сейчас) | Статус |
|---|---|---|---|
| TMDS detect 0x43.7 | C3 | `LvdsInitTolerant` 10с → `false`; recoverer ∞ | ✅ ок |
| ClkStable 0x44.3 | C1 (10с) | `LvdsInitTolerant` **5с** → `false` | ⚠️ кап короткий |
| Hsync 0x13.0 | C1 (10с) | `LvdsInitTolerant` **5с** → `false` | ⚠️ кап короткий |
| **LVDS lock 0x87.5** | **C2 (1с, результат используется)** | **`LockDetect` ~0.4с; результат ВЫБРАСЫВАЕТСЯ в `Recover`/`RecoverLink` (`(void)`), warning в `Init`** | ❌ **gap** |
| source re-lock после HPD | (main-цикл) | `RenegotiateHpd` 3с → **warn, continue** | ⚠️ «похуй» |
| **status-чтение (one-shot)** | **C1: ждёт стаб ПЕРЕД чтением** | **`GetStatusInfo(true)`: 2-of-3 + гейт битом в ту же секунду, без ожидания** | ❌ **gap** |

**Вывод.** Набор условий совпадает — мы ждём то же, что и коллега. Проблемы в *качестве* ожидания:
1. **LVDS lock**: ждём ~0.4с и **выбрасываем результат** (в `Recover`/`RecoverLink`) / только warning (`Init`) — это и есть «5 сек и похуй».
2. **HPD re-lock**: 3с → warn и едем дальше (не считаем это ошибкой).
3. **Caps** ClkStable/Hsync 5с (у коллеги 10с) — могут отклонить медленный, но валидный lock.
4. Все ожидания — разрозненные `for`-циклы с магическими числами; нет единого примитива.
5. **One-shot диагностика** (`--check`/`--test deep`/`--info`): 2-of-3 + гейт `ClkStable` **в ту же секунду** — «посмотрели пару раз и поехали», без ожидания стабилизации (у коллеги — `waitForInputClockStabilization` ПЕРЕД `getVideoInfo`).

**Принцип (что закладываем):** каждое условие-ожидание = «полли до условия, bounded cap (макс ~1 мин, ни один ∞), на таймаут → явная ошибка, которую вызывающий эскалирует». Результат ожидания никогда не выбрасывается. **Две формы:** one-shot — blocking-вынос до cap перед действием; continuous-монитор — вынос распределён по поллам (быстрый read + гейт, «дождаться» = эскалация по циклам), blocking туда не ставится.

---

### Task 1: Bounded-примитив `WaitFor` + юнит-тест

**Files:**
- Modify: `Include/LontiumDevice.h` (декларация `static` `WaitFor`)
- Modify: `Source/LontiumDevice.cpp` (реализация)
- Test: `Tests/test_device_wait.cpp` (новый)

**Interfaces:**
- Produces: `static bool LontiumDevice::WaitFor (const std::function<bool()> &isReady, const int timeoutMs, const int intervalMs)`.
  Семантика: поллит `isReady()` раз в `intervalMs`; `true` сразу как только условие встало; `false` когда истёк `timeoutMs`. Исключение из `isReady()` (NACK) = «не готово», поллим дальше до cap. Никогда не ∞.

- [ ] **Step 1: Напиши падающий тест** `Tests/test_device_wait.cpp`

```cpp
#include <catch.hpp>
#include "LontiumDevice.h"

TEST_CASE("WaitFor: true as soon as the condition holds")
{
    int calls = 0;
    REQUIRE(LontiumDevice::WaitFor([&] { return ++calls >= 3; }, 1000, 1));
    REQUIRE(calls == 3);
}

TEST_CASE("WaitFor: bounded — false on timeout, not infinite")
{
    int calls = 0;
    const bool ok = LontiumDevice::WaitFor([&] { ++calls; return false; }, 50, 10);
    REQUIRE_FALSE(ok);
    REQUIRE(calls >= 1);   // поллил (не ноль)
    REQUIRE(calls <= 10);  // bounded (не вёлся)
}

TEST_CASE("WaitFor: a throwing condition is 'not ready', kept to the timeout")
{
    int calls = 0;
    const bool ok = LontiumDevice::WaitFor([&] {
        if (++calls < 3) throw std::runtime_error("NACK");
        return true;
    }, 1000, 1);
    REQUIRE(ok); // ожил после транзиентных NACK
}
```

- [ ] **Step 2: Собрать и прогнать — убедиться, что падает**

Run: `g++ -std=c++17 -I Include -I ThirdParty Tests/catch_main.cpp Tests/test_device_wait.cpp Source/LontiumDevice.cpp Source/I2cDevice.cpp Source/GpioDevice.cpp Source/LontiumHealth.cpp -o /tmp/opencode/wait_tests && /tmp/opencode/wait_tests`
Expected: FAIL — `WaitFor` ещё не объявлен (ошибка компиляции «no member named WaitFor»).

- [ ] **Step 3: Реализуй `WaitFor`** в `Source/LontiumDevice.cpp` (+ декларация в `Include/LontiumDevice.h`)

`static`, без `this`. `steady_clock` deadline = now + `timeoutMs`; цикл: вызвать `isReady()` в `try`, `catch (const std::exception&)` → не готово; если `true` → вернуть `true`; если now ≥ deadline → вернуть `false`; иначе `sleep_for(intervalMs)`.

- [ ] **Step 4: Собрать и прогнать — все зелёные**

Run: как в Step 2.
Expected: PASS (3 кейса).

- [ ] **Step 5: Кросс-билд без warnings**

Run: `cmake --build cmake-build-release -j 2>&1 | grep -iE "warning|error"`
Expected: пусто.

---

### Task 2: Все условие-ожидания через `WaitFor` + именованные cap-константы

**Files:**
- Modify: `Include/LontiumDevice.h` (именованные cap-константы; сигнатуры не меняем в этой задаче)
- Modify: `Source/LontiumDevice.cpp` (`LvdsInitTolerant` ×3, `SoftRelock`, `RenegotiateHpd`, `LockDetect`)

**Interfaces:**
- Consumes: `LontiumDevice::WaitFor` (Task 1).
- Produces: именованные константы (public `static constexpr int` в `LontiumDevice.h`):

```cpp
// Bounded-капы условие-ожиданий. Ни один ∞; медленнее всех — полный подъём
// линка с холодного сброса, упирается в минуту. На cap => явная ошибка.
static constexpr int ClkDetWaitMs    = 10000; // TMDS clock present   (0x43.7)
static constexpr int ClkStableWaitMs = 10000; // recovered clock stable (0x44.3)
static constexpr int HsyncWaitMs     = 10000; // hsync detected        (0x13.0)
static constexpr int LvdsLockWaitMs  = 3000;  // LVDS PLL lock         (0x87.5), с reset-kick
static constexpr int HpdRelockWaitMs = 15000; // source re-lock после HPD re-assert
```

- [ ] **Step 1: Заменить три цикла в `LvdsInitTolerant` на `WaitFor`**

Каждый `for (i < N && (ReadReg & Bit)==0) sleep` → `if (!WaitFor([this]{ SelectBank(Bank::HdmiRx); return (ReadReg(REG)&Bit(BIT))!=0; }, CLKWAIT)) { *failure = "…"; return false; }`. Условия/регистра те же; cap из констант (`ClkDetWaitMs`/`ClkStableWaitMs`/`HsyncWaitMs`). Поведение при таймауте неизменно: `return false` + строка failure.

- [ ] **Step 2: Перевести `SoftRelock` на `WaitFor`**

Цикл с `deadline` → `WaitFor([this]{ SelectBank(Bank::HdmiRx); return (ReadReg(Reg80::PllLock)&Bit(PllLock::RxLock))!=0; }, timeoutMs, 100)`. Исключение (чип замолчал) → `false` (как сейчас). `RxReset()` до ожидания на месте.

- [ ] **Step 3: Перевести `RenegotiateHpd` на `WaitFor`**

Цикл 30×100мс → `WaitFor([this]{ … RxLock || ClkDet … }, HpdRelockWaitMs, 100)`. На таймаут — та же диагностика (пока `void`+warning; превращение в `bool`+clear-failure — в Task 3).

- [ ] **Step 4: Перевести `LockDetect` на `WaitFor` + kick**

Сохранить семантику «kick PLL, поллить lock, при промахе — kick ещё раз» до cap `LvdsLockWaitMs` (сейчас ~0.4с → 3с). Реализация: `KickPlls();` затем `WaitFor` с условием-чтением `0x87.5`, interval 100мс; если по cap не заперлось — `false`. (Kick-повтор внутри: либо цикл «kick + bounded `WaitFor` на под-кап», либо один `WaitFor` и финальный kick — выбрать то, что ближе к текущему поведению; поведению на здоровой шине менять не надо.)

- [ ] **Step 5: Кросс-билд без warnings**

Run: `cmake --build cmake-build-release -j 2>&1 | grep -iE "warning|error"`
Expected: пусто.

- [ ] **Step 6: On-board: здоровая линка без регрессии**

Деплой (`.new` + `mv`), затем:
Run: `lontium-config --dev /dev/i2c-2 --dev /dev/i2c-4 --check` и `--test deep`
Expected: оба чипа `OK (rx lock, …, 1920x1080)`; `PASS live timing`; паттерн-секция как раньше. Поведение на здоровой линке **не изменилось** (тот же исход, просто через единый примитив и именованные cap).

- [ ] **Step 7: On-board: cut-вход не вешает init (Review Focus #1)**

При отключённом HDMI init должен упасть по cap с чистым failure («TMDS clock not stable» / «RX clock not stable»), а **не** виться. Бут-цепочка (S11 `wait_for_lock`) bounded — не блокируется.

---

### Task 3: Результат LVDS-lock реально используется (убираем «похуй»)

**Files:**
- Modify: `Include/LontiumDevice.h` (`Recover`/`RecoverLink`/`RenegotiateHpd` → `bool`)
- Modify: `Source/LontiumDevice.cpp` (возвращать вердикт lock)
- Modify: `Include/LontiumRecoverer.h` + `Source/LontiumRecoverer.cpp` (эскалация при re-init без lock)
- Test: `Tests/test_recoverer.cpp` (decision: failed re-init => эскалация)

**Interfaces:**
- Consumes: `LockDetect`/`WaitFor` (Task 1/2).
- Produces:
  - `bool LontiumDevice::Recover () const` — true если после bounded-ожидания LVDS lock встал.
  - `bool LontiumDevice::RecoverLink (const std::vector<uint8_t> &edid) const` — то же (и `RenegotiateHpd` → `bool`: true если после HPD re-assert источник заперся).
  - `Init` уже `bool` — оставить, теперь вердикт идёт от `LockDetect(LvdsLockWaitMs)`.

- [ ] **Step 1: Напиши падающий тест** в `Tests/test_recoverer.cpp`

Чистый decision: «re-init отработал, но LVDS lock по cap не встал» → считать attempt **проваленным** (счётчик не сбрасывать / эскалацию не сбивать). Задай имя функции под это (например `static bool LontiumRecoverer::ReinitAchievedLock(bool locked)`) или встрой в существующий `DecideStallAction`-путь — как удобнее, но **чистый**, юнит-тестируемый без устройства. Тест: `REQUIRE(…(true) == <ok>)`; `REQUIRE(…(false) == <failed>)`.

- [ ] **Step 2: Собрать/прогнать — падает**

Run: `g++ -std=c++17 -I Include -I ThirdParty Tests/catch_main.cpp Tests/test_recoverer.cpp Source/LontiumRecoverer.cpp Source/LontiumDevice.cpp Source/I2cDevice.cpp Source/GpioDevice.cpp Source/LontiumHealth.cpp -o /tmp/opencode/recoverer_tests && /tmp/opencode/recoverer_tests`
Expected: FAIL (функции нет).

- [ ] **Step 3: Сменить типы возвращаемых значений**

`Recover`/`RecoverLink`/`RenegotiateHpd` → `bool` (вердикт `LockDetect`/re-lock). Убрать `(void) LockDetect()` — значение теперь возвращается вызывающему. `Init` уже `bool`.

- [ ] **Step 4: Recoverer эскалирует при re-init без lock**

В местах вызова `Recover()`/`RecoverLink()` (коллсайты ~L624/631): если вернули `false` — лог «re-init did not reach LVDS lock (bounded wait timed out)» и **не сбрасывать** `recoverFails`/`softRelockFails` (attempt провален → лестница эскалации шагнула). Если `true` — как сейчас (сброс счётчиков, `VerifyAfterReinit`).

- [ ] **Step 5: Собрать/прогнать — все зелёные**

Run: как в Step 2.
Expected: PASS (включая новый кейс).

- [ ] **Step 6: Кросс-билд без warnings**

Run: `cmake --build cmake-build-release -j 2>&1 | grep -iE "warning|error"`
Expected: пусто.

- [ ] **Step 7: On-board: спровоцировать recovery, подтвердить вердикт в логе**

Деплой, перезапуск recoverer (отдельным коротким SSH). Спровоцировать loss/re-lock (или дождаться). В `/var/log/lontium-recover.log`:
Expected: при удачном re-init — «RX lock restored» / lock ok; при провале — явная строка «did not reach LVDS lock» и шаг эскалации (не молчаливое игнорирование). Дисплей при этом не гаснет (main-path лечит, эскалация — страховка).

---

### Task 4: One-shot диагностика ждёт стабилизации ПЕРЕД чтением (как коллега)

Сегодня `--check`/`--test deep`/`--info`/`--recover-once` делают `GetStatusInfo(true)` = 2-of-3 + гейт `ClkStable` **в ту же секунду** («посмотрели пару раз и поехали»). Коллега делает `waitForInputClockStabilization()` (bounded-вынос до `ClkStable && Hsync`) **потом** `getVideoInfo()` (чтение). Приводим one-shot к этой модели. **Continuous-монитор (500мс `GetHealthSnapshot`) не трогаем** — blocking туда нельзя (ломает каденс); его «ожидание» распределено по поллам.

**Files:**
- Modify: `Include/LontiumDevice.h` (`GetStatusInfoSettled` + `SettleWaitMs`)
- Modify: `Source/LontiumDevice.cpp` (реализация)
- Modify: `Source/App.cpp` (one-shot вызовы: `--check`, `--test deep`, `--info`, `--recover-once`)

**Interfaces:**
- Consumes: `WaitFor` (Task 1).
- Produces:
  - `static constexpr int SettleWaitMs = 10000;` — cap выноса стабилизации перед one-shot чтением. **Обязан быть < 15с** (S11 гоняет `timeout 15 lontium-config --check`), поэтому ~10с, а не минута.
  - `StatusInfo LontiumDevice::GetStatusInfoSettled (const int settleTimeoutMs = SettleWaitMs) const` — bounded `WaitFor([this]{ return ClkStable && HsyncDet; }, settleTimeoutMs, 100)` → потом `GetStatusInfo(true)`. `clockStable` в результате = стабилизировалось ли за cap.

- [ ] **Step 1: Реализуй `GetStatusInfoSettled`** (+ декларация + константа)

`WaitFor` (условие `ClkStable && HsyncDet`, cap `settleTimeoutMs`, interval 100мс) → затем `return GetStatusInfo(true);`. Device-level — хост-тест не покрывает (логика `WaitFor` уже в Task 1).

- [ ] **Step 2: Переключить one-shot вызовы в `App.cpp`**

Каждый `dev.GetStatusInfo(true)` в one-shot командах (`--check`, `--test deep`, `--info`, `--recover-once`) → `dev.GetStatusInfoSettled()`. Монитор в `LontiumRecoverer.cpp` (`GetHealthSnapshot`) **не трогать**.

- [ ] **Step 3: Кросс-билд без warnings**

Run: `cmake --build cmake-build-release -j 2>&1 | grep -iE "warning|error"`
Expected: пусто.

- [ ] **Step 4: On-board: здоровый источник — без регрессии**

Деплой. Run: `lontium-config --dev /dev/i2c-2 --dev /dev/i2c-4 --check` и `--test deep`
Expected: тот же результат (реальный стабильный тайминг), просто теперь после bounded-выноса (на здоровой линке вынос мгновенный).

- [ ] **Step 5: On-board: медленный/cut источник — bounded, не висит**

Медленный источник: `--check` доходит до стаб за ≤ ~10с и отдаёт валидный тайминг. Cut-вход: чистый «not stable» на ~10с, **не висит**, и укладывается в 15с-таймаут S11 `--check` (бут не блокируется).

---

## Саморевью (проведено автором плана)

- **Покрытие spec:** C1/C2/C3 (условия) → Task 2 (все через `WaitFor` + cap); «результат не выбрасывается» → Task 3; «one-shot ждёт стаб перед чтением» → Task 4; «bounded, не ∞, ~мин, ошибка» → константы Task 2/4 + `false`-на-cap везде; «NACK = не готово» → Task 1. Гэпов нет.
- **Шаги:** каждый шаг = одно действие с проверяемым результатом; тела функций не переписаны (только сигнатуры + значения констант + что заменить на что).
- **Типы/имена:** `WaitFor` (Task 1) → используется в Task 2/3 единообразно; cap-константы определены в Task 2 и не переименованы дальше; `Recover`/`RecoverLink`/`RenegotiateHpd` → `bool` (Task 3) согласовано с коллсайтами.
- **Review Focus:** все 5 прибиты — #1→Task 2 Step 7, #2→Task 2 (caps≥10с), #3→Task 3 (инварианты не трогаем), #4→Task 1 (тест с броском), #5→Task 2/3 (interval≥50мс, backoff не трогаем).
- **Пропорция:** план ≈ анализ + 3 задачи; тела не транскрибируются.
