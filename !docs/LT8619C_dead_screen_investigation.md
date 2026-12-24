# LT8619C: «мёртвый экран» — расследование и лечение

Запись всего, что выяснено и сделано по багу **«экран иногда не включается / гаснет и не восстанавливается»** на плате RK3568 + 2×LT8619C. Дата сессии: 2026-12-22.

> Часы платы показывают ~2017 — таймстемпы в логах недостоверны, ориентироваться на них нельзя.

---

## TL;DR

- **Симптом:** экран гаснет (или не включается) и не восстанавливается. Чип при этом **в локе** — все lock-биты стоят, а панель чёрная.
- **Корневая причина:** чип LT8619C проходит цикл **loss/re-lock** и **перестраивается криво** — состояние **«locked, но мёртв»**. Source-механизмы (HPD/EDID) этот класс **не лечат**.
- **Лечение:** **чистый source re-lock** — срезать HDMI-сигнал, пересобрать чипы чисто, вернуть сигнал. Подтверждено вживую (см. раздел «Живой инцидент»).
- **Рычаг для среза HDMI:** **не** DRM (тупик, см. ниже), а стандартный **fbdev `blank`**: `/sys/class/graphics/fb0/blank` (`4` = выкл, `0` = вкл).
- **Автоматизация:** в recoverer («чёрный ящик») встроена эскалация: при «locked, но мёртв», который не лечится обычным re-init, он **сам** режет HDMI и пересобирает чипы чисто.

---

## 1. Контекст и железо

| | |
|---|---|
| Плата | RK3568 (aarch64, Cortex-A55), ядро **6.1.115** |
| Конвертеры | 2× **Lontium LT8619C** (HDMI → dual-LVDS), I2C-адрес `0x32` |
| Шины | `i2c-2` = ведомая / «мёртвая» сторона; `i2c-4` = ведущая (HDMI от RK3568) |
| Вывод | **fbdev**: `/dev/fb0` = 1920×1080×32 ← драйвер `rockchip-drm` (VOP `fe040000.vop`) |
| DRM | `card0` (VOP) exposes **0 CRTC** — DRM-интерфейс придаточный/пустой |
| Композитор | weston (в момент сессии остановлен пользователем; CRTC `enabled`, вещает последний кадр) |
| Частота | 1920×1080 @ 148.49 МГц (1080p60) |

**Цепочка вывода:** RK3568 (VOP) → HDMI → LT8619C → LVDS → панели. Оба конвертера запитаны **одним** HDMI-выходом RK3568 (framebuffer). Поэтому срез fbdev-вывода гасит **оба** чипа одновременно.

---

## 2. Симптом

«Экран иногда не включается / гаснет и не восстанавливается.»

Ключевое: в момент «мёртвого» экрана чип **читается как здоровый** — RX lock, LVDS lock, разрешение 1920×1080. То есть ни один стандартный health-чек не срабатывает, и recoverer оставляет мёртвый экран в покое.

---

## 3. Корневая причина: «locked, но мёртв»

Чип проходит **loss/re-lock** (потеря и повторный захват лока) и **перестраивает себя криво**:

- все lock-биты стоят (`rx_lock=1`, `lvds_lock=1`),
- но конфигурационные регистры **не совпадают** с ожидаемыми (invariant mismatch),
- панель чёрная.

Полевое подтверждение (из кода recoverer'а, закоммичено ранее): *«field-verified: black panel, all locks up, latches full»*.

**Важно:** source-механизмы (HPD/EDID re-negotiation) для этого класса **не нужны и не лечат** — проблема в chip-side перестройке, а не в согласовании с source. Лечит **чистый chip-side reinit**, причём такой, что заставляет чип перелокироваться **чисто** (см. §5.5).

---

## 4. Исследования

### 4.1. DRM ioctl — ТУПИК (как мы туда уперлись)

Первоначальный план задачи A — «HDMI off/on» через DRM (`drmModeSetCrtc`). Уперлись в то, что **ядро 6.1.115 платы имеет НЕСТАНДАРТНОЕ кодирование DRM ioctl**:

- Layout декода: `nr(8)@0 | size(8)@8 | type(8)@16 | dir@24` (mips-O32-подобный), **не** aarch64 `5/8/13/4`.
- `_IOWR('d',0,208)` = `0xC064D000` запускает **настоящий** `drm_version`-хэндлер; при этом `drm_version` в ядре **208 байт** (нестандартно).
- Все standard-aarch64-коды → `ENOTTY`.
- Sweep size-поля (8 бит) для `nr` 0x26/0x30/0x2F: хиты **ровно при `size ≡ 100 (mod 256)`** → в таблице ядра у всех трёх mode-ioctl'ов size 100; хэндлеры настоящие (GETCRTC на size 100 вернул `-EINVAL` — классический `drm_mode_getcrtc` для `crtc_id=0`).
- Семантика ответов: `ENOTTY` = кейса нет; `EINVAL` = кейс совпал (size-check не прошёл **или** хэндлер сам вернул EINVAL).

**Почему тупик:** выведя всё это, мы выяснили, что **DRM-карта не имеет ни одного CRTC** (`GETRES` через libdrm платы вернул `0 crtcs, 0 connectors, 0 encoders`). Вывод на плате ведётся **через fbdev**, а не через DRM-CRTC. Весь DRM/ioctl-путь — мёртв. Задачи «найти X для GETRES» и «поправить 3 constexpr» **сняты**.

> Вывод: не изобретать ioctl-кодирование, а использовать тот путь, которым вывод реально ведётся (fbdev).

### 4.2. fbdev `blank` — реальный рычаг

Система ведёт вывод через framebuffer. Стандартный fbdev-рычаг — sysfs-файл `blank`:

| Значение | Константа | Эффект (подтверждено на плате) |
|---|---|---|
| `4` | `FB_BLANK_POWERDOWN` | вывод останавливается, HDMI TMDS замолкает, LT8619C **теряет локе** |
| `0` | `FB_BLANK_UNBLANK` | вывод возобновляется, LT8619C **возвращает локе** |

Живая проверка:
- `echo 4 > /sys/class/graphics/fb0/blank` → `lontium-config --check`: `DEGRADED (no RX lock (tmds=0 hsync=0, 0 kHz))`.
- `echo 0 > /sys/class/graphics/fb0/blank` → `OK (rx lock, 148490 kHz, 1920x1080)`.

Ограничение: драйвер **не отчитывает** текущее blank-состояние (read возвращает пусто), поэтому `hdmi-switch status` показывает `unknown` — реальное состояние подтверждается через `lontium-config --check`.

### 4.3. Pattern-монитор — всегда 0x00 (известное ограничение)

Реестр `PatternMonitor` = `0x60:0x4F`, биты — counter-check сгенерированного тест-паттерна:

| Бит | Маска | Смысл |
|---|---|---|
| `PtnVt` | 0x08 | pattern vtotal counter correct |
| `PtnHt` | 0x04 | pattern htotal counter correct |
| `PtnDe` | 0x02 | pattern data-enable counter correct |
| `PtnData` | 0x01 | pattern video data correct |

Enable: `PatternEn` (бит En) + `PatternSel` (тип) в bank `0x60`.

**Факт:** на этой плате `PatternMonitor` читается **0x00 во всех случаях** — и при живом входе, и при срезанном. Биты counter-check **никогда не ставятся**. Вывод: паттерн-генератор / monitor-флаги на этом чипе **не работают как ожидается**, и «верификация выходной цепи через паттерн» фактически **не функциональна**.

> Статус: **отложено (parked)**. Это не влияет на реальный вывод (экраны работают), но означает, что самотест не может верифицировать выходную цепь именно через паттерн.

### 4.4. Live-timing — флейки (случайный) ложный FAIL

В `--test deep` чек «live timing» давал **случайный** ложный FAIL при верных замерах (1920×1080 @ 148489/148490).

Причина: live-timing сравнивает **два независимых пути** чтения регистров —
- *live status* (`GetStatusInfo`, отдельный регистровый путь), и
- *health snapshot* (65-регистровый снапшот).

`TimingMatchesSnapshot` требует **точного** совпадения H/V total и расхождения пиксель-каса **≤ 4 кГц**. Два независимых декода периодически расходятся на >4 кГц (rounding при обновлении счётчика кадра), и **одно** строгое чтение в deep-тесте это ловило. Команда `--check` этого не ловит, потому что делает **до 3 попыток** и прощает транзитное расхождение.

### 4.5. «Посмотрели пару раз и поехали» — 2-of-3 вместо ожидания стабилизации

Запись i2c (пользователь + коллега) показала главный дефект: вместо того чтобы **ждать стабилизации** восстановленного часа, код читает регистр **2-of-3** (два бэк-ту-бэк чтения) и идёт дальше. Два подряд идущих чтения ещё оседающего счётчика **почти всегда совпадают** → значение принимается «стабильным», а оно ещё плывёт. Отдельно: `LockDetect` (LVDS-lock) поллил ~0.4 с, но его **результат выбрасывался** — `(void) LockDetect()` в `Recover`/`RecoverLink`; все ожидания были разрозненными `for`-циклами с магическими числами.

Код коллеги (`HdmiLvdsSplitter`) делает это правильно:
- `waitForInputClockStabilization()` — bounded-поллинг `ClkStable (0x44.3) && Hsync (0x13.0)`, **10 с**, **до** чтения video info;
- `configLVDS` — bounded-поллинг LVDS-lock (`0x87.5`), **1 с**, с reset-kick PLL на каждый промах.

Вывод: набор ожидаемых условий у нас совпадает с коллегой; кривое **качество** ожидания (гейт «в ту же секунду» вместо выноса; выбрасываемый вердикт; магические числа). Лечится в §5.6.

---

## 5. Решения (все реализованы, собраны, задеплоены)

### 5.1. `hdmi-switch` (задача A)

Новая утилита `Tools/hdmi-switch.cpp` — срез/восстановление HDMI-вывода через fbdev `blank`:

```
hdmi-switch status   # показать blank-состояние (драйвер не отчитывает → unknown)
hdmi-switch off      # fb0 blank=4: HDMI-сигнал останавливается (LT8619C теряет локе)
hdmi-switch on       # fb0 blank=0: HDMI-сигнал возвращается (LT8619C возвращает локе)
```

Не зависит от композитора (управляет hardware-выводом напрямую) и от кривого DRM-ABI. Подтверждено: off → `no RX lock, 0 kHz`; on → `rx lock, 148.49 МГц`.

### 5.2. Фикс B — паттерн-тест (ложный PASS)

Паттерн-секция `WorkTest` в `Source/App.cpp` переписана. Логика по monitor-флагам:

| Вход | monitor flags | Итог |
|---|---|---|
| Живой | 0x00 | **WARN** («input video keeps the output; re-run with the source cut») + PASS «video source restored» |
| Срезан | 0x00 | **FAIL** «generator ran with the input cut (output chain verified)» |

Раньше при срезанном входе тест давал **ложный PASS**. Теперь — честный FAIL. (С учётом §4.3 этот FAIL сейчас **всегда** срабатывает при срезанном входе — flags всегда 0x00; это известное ограничение, не баг фикса.)

### 5.3. Фикс live-timing (флейки)

Live-timing в `--test deep` переведён на **3 попытки** (как в `--check`):
- 3 чтения, PASS если любое разумное и совпадает со снапшотом;
- транзитное расхождение двух путей → **WARN** (не FAIL);
- жёсткий FAIL только если чтение **никогда** не было валидным/разумным.

Результат: живой вход → `PASS live timing`, exit 0; флейки-FAIL устранён.

### 5.4. S1 — чистый старт в S11

`Scripts/S11lontium-config` (init-скрипт) дополнен:
- хелперы `hdmi_off` / `hdmi_on` (с guard: отсутствие утилиты не ломает boot);
- в **обе** ветки (CELL-64 и CELL-71): `hdmi_off` **до** one-shot init, `hdmi_on` **после** старта recoverer (перед `wait_for_lock`);
- репо-S11 несёт `wait_for_lock` (на плате была старая версия без него) — задеплоена, бэкап `S11lontium-config.old`.

Смысл: каждый boot/restart дисплей стартует с **чистого** состояния вывода. Срабатывает при следующем включении платы.

### 5.5. Эскалация в recoverer (авто-лечение «locked, но мёртв»)

`Source/LontiumRecoverer.cpp` + `Include/LontiumRecoverer.h`. Раньше выделенный обработчик «locked but dead» (loss-latch edge) делал **только soft re-init** — этого недостаточно (чип остаётся в локе, но с кривой конфигурацией).

Добавлено:
- `SetFbBlank(int)` — запись в `/sys/class/graphics/fb0/blank` (то же, что `hdmi-switch`, но прямо из recoverer'а).
- `CleanSourceRelock()` — **HDMI off → пауза 2 с → HDMI on → пауза 2 с → `PulseResetAndReinitAll()`** (reset-импульс + полный re-init всех чипов). Ровно та последовательность, что лечит «locked, но мёртв».
- `InvariantsClean(i)` — верифицированный снапшот + `CheckInvariants`; `false` сразу после re-init = чип перелокировался криво.

Логика loss-latch edge теперь:
1. soft re-init (`Recover()`);
2. **проверка инвариантов**;
3. если всё ещё криво → **`CleanSourceRelock()`** (HDMI cut + чистый reinit) → повторная проверка.

Оба экрана на пару секунд моргают (цена чистого re-lock). Rate-limiting и backoff общие с остальной лестницей.

### 5.6. `WaitFor` — единый bounded-вынос + вердикт реально используется

Новый примитив `LontiumDevice::WaitFor(cond, timeoutMs, intervalMs)`: bounded-поллинг до `cond`; **NACK = «не готово»**; на cap → `false` (явная ошибка, которую вызывающий эскалирует); **никогда не ∞**. На него переведены **все** условие-ожидания, с именованными cap:

| Вынос | Константа | Время |
|---|---|---|
| TMDS clock present (0x43.7) | `ClkDetWaitMs` | 10 с |
| Час стабилен (0x44.3) | `ClkStableWaitMs` | 10 с |
| Hsync (0x13.0) | `HsyncWaitMs` | 10 с |
| LVDS PLL lock (0x87.5) | `LvdsLockWaitMs` | 3 с (1 kick/с) |
| Re-lock после HPD | `HpdRelockWaitMs` | 15 с |
| One-shot settle перед чтением | `SettleWaitMs` | 10 с |

Максимум: один вынос ≤ 15 с; весь init-путь ≤ ~30 с; ни один ∞. Плюс:
- **Вердикт lock не выбрасывается:** `Recover`/`RecoverLink`/`RenegotiateHpd` возвращают `bool`; recoverer при re-init **без** lock **эскалирует** (`RecoverFailsAfterReinit`: success сбрасывает лестницу, no-lock сдвигает) + явная строка в лог `re-init did not reach LVDS lock (bounded wait timed out)`.
- **One-shot ждёт стабилизации перед чтением:** `GetStatusInfoSettled()` = bounded-вынос `ClkStable && Hsync`, потом чтение (модель коллеги). На здоровой линке мгновенно. 500-мс монитор **не тронут** (его «ожидание» распределено по поллам).
- **ClkStable-гейт** (прошлый ход): `TimingPlausible`/`TimingMatchesSnapshot` отклоняют чтение, снятое при `!clockStable` — плывущее значение нигде не проходит как «валидный тайминг».

---

## 6. Верификация

| Проверка | Результат |
|---|---|
| Хост-тесты (Catch2 v2, host g++) | **265 ассершенов / 75 кейсов — все пройдены** |
| Кросс-билд (aarch64, `cmake --build cmake-build-release`) | **чисто, без warnings** |
| `hdmi-switch off` | LT8619C `DEGRADED (no RX lock, 0 kHz)` ✓ |
| `hdmi-switch on` | LT8619C `OK (rx lock, 148.49 МГц, 1920×1080)` ✓ |
| `--test deep`, живой вход | `PASS live timing`, `PASS pattern: video source restored` (+WARN), **exit 0** ✓ |
| `--test deep`, срезан вход | `FAIL pattern: ... output chain verified`, **exit 1** (честно) ✓ |
| S11 | синтаксис OK, маркеры `wait_for_lock`/`hdmi_off`/`hdmi_on` на месте ✓ |
| recoverer (новый) | запущен (pid см. §7), на loss/re-lock реагирует **сам**, дисплей не гаснет ✓ |
| Хост-тесты после §5.6 | **276 ассершенов / 80 кейсов — все пройдены** (новый `test_device_wait` + `RecoverFailsAfterReinit`) |
| Кросс-билд после §5.6 | чисто, без warnings |
| `--check` оба (build 16:22:21) | оба `OK (rx lock, 1920×1080)` ✓ |
| `--test deep` i2c-2 (build 16:22:21) | все PASS, live timing через `GetStatusInfoSettled` ✓ |

---

## 7. Живой инцидент (воспроизведение + лечение)

Пользователь перезапустил питание табло. Плата boot'анулась **с новым S11**:

- Лог S11: `both chips locked after 3s` — на старте оба чипа в локе.
- weston и recoverer стартовали.
- **Но** в логе далее: `loss latched` → `recovering (0x60:04: expected 0xE2, got 0xF0; 0x60:06: expected 0xFF, got 0x67; 0x60:59: expected 0x40, got 0x00; … )` — **i2c-4** перелокировался в **кривое** состояние (invariant mismatch).
- Оба чипа читались `OK (rx lock)`, но **экран i2c-4 был мёртв** = классическое «locked, но мёртв».

**Лечение (ручное, сработало):**
```
hdmi-switch off          # оба чипа теряют локе
hdmi-switch on           # оба чипа возвращают локе
lontium-config --dev /dev/i2c-2 --dev /dev/i2c-4   # полный чистый reinit (reset-импульс + config)
```
→ **оба экрана ожили** (`OK (rx lock, 1920×1080)`, инварианты чистые).

**Вывод:** «locked, но мёртв» лечится **чистым source re-lock** (HDMI cut → restore → полный reinit). Soft re-init (который recoverer гонял в фоне) для этого состояния **недостаточен**.

---

## 8. Текущее состояние (на плате)

| Компонент | Версия / статус |
|---|---|
| `lontium-config` | 1.3.5, сборка **16:22:21** (B + live-timing + эскалация + `WaitFor`-выносы §5.6) |
| `hdmi-switch` | в `/usr/local/bin/`, работает |
| `S11` | новый (wait_for_lock + hdmi off/on), бэкап `.old` |
| recoverer | новый (pid 8429), эскалация «clean source re-lock» + эскалация на no-lock re-init (§5.6) |
| дисплей | оба экрана работают, оба чипа в локе, инварианты чистые |

**Автоматическое поведение теперь:**
- Обычный кратковременный кривой re-lock → recoverer лечит сам (подтверждено вживую).
- Упрямое «locked, но мёртв» (обычный re-init не помогает) → recoverer **сам** режет HDMI и пересобирает чипы чисто. В логе при этом появится строка **`clean source re-lock`** — по ней можно подтвердить срабатывание в поле.
- Re-init, который **не дошёл до LVDS lock** (bounded-вынос §5.6 уперся в cap) → recoverer считает attempt проваленным и **эскалирует** (строка `re-init did not reach LVDS lock` в логе), а не молча игнорирует.

---

## 9. Известные ограничения / pending

1. **Pattern-монитор (`0x60:0x4F`) всегда 0x00** — верификация выходной цепи через паттерн не функциональна. Не влияет на реальный вывод. Отложено.
2. **Эскалация «clean source re-lock»** встроена и активна, но **ещё не наблюдалась** срабатывающей в поле (в тестах обычный re-init справлялся). Подтвердить по логу при следующем упорном «мёртв».
3. **Часы платы ~2017** — таймстемпы логов недостоверны.
4. **Git:** master = `0aa4064`; **все изменения сессии в рабочем дереве, не закоммичены** (см. §11).
5. **No-lock re-init / cut-вход** (degraded-кейсы §5.6) проверены по построению + host-тестом + ревью кода; **не** форсились on-board (чтобы не моргать экран при живом weston). В поле новые verdict-строки появятся в `lontium-recover.log`.

---

## 10. Операционные заметки

- **SSH:** `169.254.200.1` root/root (через `sshpass`).
- **Деплой бинарника:** `scp … /usr/sbin/lontium-config.new` + `mv` (прямое перезапись падало `ETXTBSY`).
- **Перезапуск recoverer после деплоя:** `pkill -f "lontium-config.*-[-]recover"` (брекет-трюк, чтобы pkill не зацепил сам себя). S11-супервайзер поднимает за ~2 с, экраны моргнут — норма.
  - ⚠️ **Нюанс:** если pkill гонять из-под `ssh … 'bash -c “…pkill -f …”'`, паттерн присутствует в command line родительского `bash -c`, и `pkill -f` убивает и его → SSH-сессия обрывается (exit 255). Recoverer при этом тоже умирает (что нужно), но сессия рвётся. Гнать такой pkill лучше отдельным коротким SSH-вызовом.
- **Не** перезагружать плату/экраны без спроса; **не** пушить тестовые паттерны, пока работает weston.
- i2c-2 = ведомая/«мёртвая» сторона, i2c-4 = ведущая (HDMI RK3568); оба `0x32`.

---

## 11. Изменённые файлы (рабочее дерево, не закоммичено)

| Файл | Что |
|---|---|
| `Tools/hdmi-switch.cpp` | новая утилита HDMI off/on (fbdev blank) |
| `Tools/probe-drm.cpp` | временный пробник libdrm/strace (из DRM-тупика, §4.1) |
| `Source/App.cpp` | фикс B (паттерн) + live-timing + one-shot → `GetStatusInfoSettled` + `ClkStable`-гейт (§5.6) |
| `Source/LontiumDevice.cpp` | `WaitFor` + `GetStatusInfoSettled` + все выносы через `WaitFor` + именованные cap + `Recover`/`RecoverLink`/`RenegotiateHpd` → `bool` (§5.6) |
| `Include/LontiumDevice.h` | декларации `WaitFor` / `GetStatusInfoSettled` / cap-константы + `bool`-сигнатуры |
| `Source/LontiumRecoverer.cpp` | `SetFbBlank` / `CleanSourceRelock` / `InvariantsClean` + эскалация в loss-latch handler + `RecoverFailsAfterReinit` (no-lock re-init) |
| `Include/LontiumRecoverer.h` | декларации `CleanSourceRelock` / `InvariantsClean` / `RecoverFailsAfterReinit` |
| `Tests/test_device_wait.cpp` | новый: юнит-тесты `WaitFor` (bounded, NACK-tolerant) |
| `Scripts/S11lontium-config` | `hdmi_off`/`hdmi_on` (обе ветки) + `wait_for_lock` |
| `CMakeLists.txt` | target `hdmi-switch` |

(В дереве также лежат изменения чёрного ящика и смежных файлов от более ранней части сессии: `Include/App.h`, `Tests/*`, `Scripts/weston-watchdog.sh`, `Scripts/S99weston-watchdog`.)

---

## Приложение: ключевые регистры

| Регистр | Банк | Смысл |
|---|---|---|
| `PatternMonitor` | `0x60:0x4F` | counter-check тест-паттерна (PtnVt/Ht/De/Data) — на плате всегда 0x00 |
| `PatternEn` / `PatternSel` | `0x60` | enable / тип тест-паттерна |
| `EventLatch0/2/4` | `0x60:0x40/0x42/0x44` | sticky loss/AFIFO латчи (основа детекта «locked but dead») |
| `PllLock` | `0x80` | RX / LVDS lock-биты |
| `ClkDet` / `HsyncDet` | `0x80` | детект TMDS-часа / H-sync |
| Invariant-таблица (C50) | `0x60` | конфигурационные регистры, сверяемые `CheckInvariants` (0x60:04, 06, 59, 5C, 80, 89, 8B, A0, A1, A2, A4, A8, BA, C0, …) |

---

## 9. Дополнение (2026-12-22, второй инцидент)

7-е включение питания: i2c-2 чёрный, i2c-4 работает; `--check`/`--dump` оба «здоровы», register-dump'ы **идентичны** — «locked, но мёртв» при **чистых** инвариантах. Loss-latch-обработчик сделал soft re-init, `InvariantsClean` вернул true → эскалация не сработала. При этом loss-latch на каждом boot вызывался собственным startup reset/re-init recoverer'а после инициализации S11 (редундантно и вредно).

Фикс 1.3.6: (1) `--recover --no-startup-reset` — recoverer не дублирует инициализацию S11 на старте; (2) loss-latch edge при залокалленном линке → безусловный `CleanSourceRelock()` (HDMI off/on + reset + полный re-init всех чипов), без invariant-гейта; финальный `ClearEventLatches` на всех чипах + `lastRecoverAttempt` для всех — защита от само-триггера. Подробности: `LT8619C_project_audit.md` §10.
