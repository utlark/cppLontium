# cppLontium — полный анализ кода

Документ описывает проект «cppLontium / lontium-config»: назначение, аппаратную
архитектуру (два LT8619C, один HDMI-источник; **чип на i2c-4 — ведущий**
(HDMI-сигнал + DDC + HPD), **чип на i2c-2 — ведомый** (только HDMI-сигнал)),
все алгоритмы, последовательности инициализации, полный список регистров
LT8619C (в том виде, как они используются в коде), health-движок, CLI,
режимы утилиты, supervisor-скрипты (S11, weston-watchdog), а также
замеченные проблемы.
Ключевые алгоритмы дополнительно даны **прямой пошаговой трассой исполнения**
с явными действиями по чипам и шинам (§17).

**Источники:** весь исходный код репозитория (`Source/`, `Include/`, `Tools/`,
`Scripts/`, `Tests/`, `CMakeLists.txt`), vendor register list
(`LT8619C_Register_List_Preliminary.md`, на который ссылается `Include/Lt8619c.h:7`),
полевые записи (`LT8619C_project_audit.md`, `LT8619C_dead_screen_investigation.md`).
Значения и роли регистров приведены по фактическому использованию в коде;
там, где смысл восстановлен из комментариев/названий функций, это помечено
как *(инференс)*.

---

## 1. Обзор проекта

| Параметр | Значение |
|---|---|
| Назначение | Userspace-инструмент конфигурации и мониторинга HDMI→dual-LVDS: один HDMI-источник (RK3568), два LT8619C, две LVDS-панели |
| Платформа | **RK3568** (aarch64, Cortex-A55), ядро 6.1.115; утилита — **не** модуль ядра, ведёт чипы по I2C из userspace |
| Мосты HDMI→LVDS | 2 × **Lontium LT8619C** (HDMI 1.4 / dual-mode DP receiver → LVDS, на-чипе EDID shadow), 7-битный I2C-адрес **0x32** |
| Шины | `/dev/i2c-2` → **ведомый** чип (HDMI-сигнал только); `/dev/i2c-4` → **ведущий** чип (HDMI-сигнал + DDC + HPD). Оба — адрес 0x32 на разных шинах |
| HDMI-источник | один: HDMI-выход VOP RK3568 → `/dev/fb0` (1920×1080×32). TMDS подаётся **на оба** чипа; DDC и HPD — только на ведущий (i2c-4) |
| Сброс чипов | **один общий** GPIO **154** (sysfs): один импульс сбрасывает оба чипа одновременно |
| Срез HDMI | fbdev: `/sys/class/graphics/fb0/blank` (`4` = FB_BLANK_POWERDOWN, `0` = unblank); обёртка `hdmi-switch` |
| Сервисные режимы | CLI-режимы `lontium-config`: init/info/check/test/dump/recover/recover-once (нет UART-консоли — всё через CLI и логи) |
| Персистентность | heartbeat-файл `/var/run/lontium-recover.heartbeat` (epoch + состояние каждого чипа, перезаписывается каждые 500 мс) |
| Логирование | `.scl` JSON Lines в stderr → `/var/log/lontium-recover.log` (общий формат с S11 и watchdog) |
| Версия | `1.3.6` (`Include/Version.h`), build stamp `__DATE__ __TIME__` |
| Сборка | CMake + Ninja; production — aarch64, in-tree Arm GNU Toolchain 15.3 (`-Os -flto --strip-all`) |
| Тесты | Catch2, 5 host-сьютов в `Tests/` (327 assertions / 91 cases на 1.3.6) |

Логика устройства: HDMI-выход RK3568 (композитор weston пишет в `/dev/fb0`,
VOP выдаёт TMDS) разведён на два LT8619C; каждый LT8619C выдаёт LVDS на свою
панель. Linux **не обрабатывает** видео-поток — он только **настраивает** два
моста (EDID, HPD, LVDS), **мониторит** здоровье линков и **автоматически
восстанавливает** деградировавшую связь. Критическая особенность топологии
(раздел 4): источник **один**, поэтому HPD/EDID-рукопожатие происходит только
с ведущим чипом (i2c-4), а любой source-side рычаг (срез fbdev, HPD-цикл
ведущего) затрагивает **оба** чипа сразу.

---

## 2. Структура кода

| Файл | Строки | Ответственность |
|---|---|---|
| `main.cpp` | 17 | Точка входа: `App(argc, argv).Run()` |
| `Source/App.cpp` / `Include/App.h` | 797/139 | CLI (cxxopts), таблица встроенных EDID, режимы init/info/check/test/dump/recover/recover-once |
| `Source/LontiumDevice.cpp` / `Include/LontiumDevice.h` | 1460/633 | Драйвер одного чипа: bank-доступ, межпроцессный flock, Init/Recover/RecoverLink, RxReset, LvdsInit, LockDetect, HPD, EDID, паттерн/EQ |
| `Source/LontiumHealth.cpp` / `Include/LontiumHealth.h` | 986/369 | Health-движок: 65-регистровый снапшот, 26 дебонсируемых проверок C01–C61, инварианты, plausibility-гейты |
| `Source/LontiumRecoverer.cpp` / `Include/LontiumRecoverer.h` | 1081/458 | Резидентный монитор: 500-мс полл, tiered-снапшоты, per-chip эскалация, hard reset, clean source re-lock, heartbeat |
| `Source/I2cDevice.cpp` / `Include/I2cDevice.h` | 159/108 | i2c-dev: open + I2C_SLAVE + timeout 100 мс, 3 попытки, ReadRegs/WriteRegs |
| `Source/GpioDevice.cpp` / `Include/GpioDevice.h` | 92/105 | sysfs GPIO: export/direction/value, PulseLow |
| `Source/Log.cpp` / `Include/Log.h` | 111/39 | `.scl` JSON Lines логгер (stderr, mutex) |
| `Include/Lt8619c.h` | 630 | Полная именованная карта регистров LT8619C (bank 0x60/0x80, бит-флаги) |
| `Include/LontiumConfig.h` | 197 | LVDS-конфигурация (mapping/width/sync/depth/swaps) + строковые парсеры |
| `Include/StatusInfo.h` | 40 | Структура измеренного видео-статуса |
| `Tools/hdmi-switch.cpp` | 119 | Срез/возврат HDMI-вывода через fbdev `blank` |
| `Scripts/S11lontium-config` | 284 | Boot-скрипт: init + supervised recoverer + lock-wait (CELL-64/71) |
| `Scripts/S99weston-watchdog` | 54 | Старт/стоп watchdog (setsid, lock-dir) |
| `Scripts/weston-watchdog.sh` | 430 | Watchdog дисплейного стека: 5 триггеров, 15-мс тик |
| `Tests/*.cpp` | ~1744 | Catch2: `test_log`, `test_health_engine`, `test_device_wait`, `test_device_sequences`, `test_recoverer`, `test_app_parse` |

Слои:

```
lontium-config (App: CLI + режимы)
  ├── LontiumRecoverer (резидентный монитор, --recover)
  │     ├── LontiumHealth (HealthMonitor, per chip)
  │     └── LontiumDevice (per chip)
  └── LontiumDevice (one-shot: init/info/check/test/dump)
        ├── I2cDevice (i2c-dev, 100 мс / 3 попытки)
        └── GpioDevice (sysfs, общий reset-пин 154)
              Log (.scl JSON → /var/log/lontium-recover.log)
S11 (supervisor init + recoverer) ──► hdmi-switch (fbdev blank)
weston-watchdog (supervisor weston + recoverer)
```

Потоков в самой утилите нет: один поток, round-robin по чипам. Параллелизм —
межпроцессный (резидентный recoverer + one-shot `--check` + watchdog), поэтому
введён межпроцессный per-chip `flock` (§6.1).

---

## 3. Сборка, тесты, деплой

- **CMake** (`CMakeLists.txt`): target `cppLontium`, output name `lontium-config`,
  C++17, `-Wall -Wextra`, `-flto`, секции-gc. Release: `-Os -Wl,--strip-all`.
  Второй target — `hdmi-switch` (`Tools/hdmi-switch.cpp`).
- **aarch64-сборка** (production): `cmake -B <build> -G Ninja
  -DCMAKE_TOOLCHAIN_FILE=Toolchains/aarch64-toolchain.cmake
  -DCMAKE_BUILD_TYPE=Release`. `Toolchains/` (Arm GNU 15.3) не в git.
  Native host-сборка работает без toolchain-файла (для тестов).
- **Тесты (host):** все `Source/*.cpp` + `Tests/catch_main.cpp` + один
  `Tests/test_<t>.cpp` собираются в один бинарник. На 1.3.6:
  `log` 14/3, `health_engine` 258/70, `device_wait` 6/3, `recoverer` 20/5,
  `app_parse` 29/10 — **327 assertions / 91 cases**, все зелёные.
- **Деплой:** `lontium-config` + `hdmi-switch` → `/usr/local/bin`,
  `S11lontium-config` → `/etc/init.d/`, `weston-watchdog.sh` → `/opt/bin/`.
  Версия проверяется на плате `lontium-config --version`.
- **Отладка на плате:** `--info`/`--check`/`--dump` (one-shot),
  `/var/log/lontium-recover.log` (`.scl`), `/opt/log/weston-watchdog.log`,
  heartbeat-файл. Часы платы неточны (~2017) — таймстемпы в логах недостоверны.

---

## 4. Аппаратная топология: два чипа, один источник (ведущий / ведомый)

Это центральная особенность проекта, от которой все алгоритмы.

```
                    ┌─────────────────────────────────────────────┐
                    │  RK3568 (SoC): VOP → HDMI-out, /dev/fb0     │
                    │  weston → fb0 → TMDS 1920×1080 @148.49 МГц  │
                    └───────────────┬─────────────────────────────┘
                                    │ ОДИН HDMI-выход
                     ┌──────────────┴──────────────────────┐
                     │                                     │
        TMDS + DDC (HDMI I2C) + HPD                 TMDS только
                     │                                     │
                     ▼                                     ▼
        ┌──────────────────────────┐         ┌──────────────────────────┐
        │ LT8619C #1 — ВЕДУЩИЙ     │         │ LT8619C #2 — ВЕДОМЫЙ     │
        │ /dev/i2c-4, addr 0x32    │         │ /dev/i2c-2, addr 0x32    │
        │ источник читает его EDID │         │ DDC/HPD от источника НЕ  │
        │ по DDC; его HPD управляет│         │ подводятся: чип только   │
        │ HPD-пином источника      │         │ «слушает» TMDS           │
        └────────────┬─────────────┘         └────────────┬─────────────┘
                     │ dual-LVDS                          │ dual-LVDS
                     ▼                                    ▼
                [панель #1]                          [панель #2]

   Общий reset: GPIO 154 ──► RST обоих чипов (один импульс = сброс обоих)
```

### 4.1. Что у каждого чипа есть, а чего нет

| Функция | i2c-4 (ведущий) | i2c-2 (ведомый) |
|---|---|---|
| TMDS-вход (видео) | да | да (тот же сигнал, что и у ведущего) |
| DDC (HDMI I2C) от источника | **да** — источник читает EDID только у этого чипа | **нет** — EDID shadow не читают никогда |
| HPD-линия к источнику | **да** — бит 0x80:0x06 чипа управляет HPD-пином источника | **нет** — запись 0x80:0x06 не влияет на источник |
| LVDS-выход → панель | да | да |
| I2C-шина управления | своя (`/dev/i2c-4`) | своя (`/dev/i2c-2`) |
| Ручка сброса | общий GPIO 154 | тот же GPIO 154 |

### 4.2. Следствия для кода

1. **Симметричные команды, асимметричный эффект.** Команды получают оба чипа
   одинаково (`--dev /dev/i2c-4 --dev /dev/i2c-2`, циклы по устройствам):
   EDID загружается в оба, HPD ставится в оба. Для ведомого чипа HPD/EDID —
   формальность по отношению к источнику (линии не подводятся), но **не**
   бессмыслица: после reset чипу нужны свои HPD/EDID-состояния, чтобы чисто
   подняться. Источник при этом «видит» только ведущего.
2. **Source-handshake работает только через ведущего.** `RenegotiateHpd`
   (HPD off → EDID → HPD on) на i2c-4 гасит **единственный** источник; на
   i2c-2 тот же вызов лишь переписывает локальные регистры чипа.
3. **Каждый чип — независимый «лицемер-детектор».** TMDS-детект (0x80:0x43),
   lock-биты (0x80:0x87), health-снапшоты, debounces и эскалация — всё
   per-chip: у каждого чипа свой `HealthMonitor` и свой recovery-лестничный
   счётчик. В отличие от проекта коллеги (триггер — только chip1, «ворота» —
   оба), у нас нет ни общего триггера, ни общих «ворот»: решения принимаются
   независимо, но **ресурсы общие** (п. 4).
4. **Три общих ресурса связывают чипы:**
   - **reset-пин 154** — любой hard reset сбрасывает и перечитывает **оба**
     чипа (`PulseResetAndReinitAll`, §7.4);
   - **HDMI-источник** — fbdev-blank и HPD-цикл ведущего гасят/перезапускают
     сигнал **для обоих** (`CleanSourceRelock`, §7.5);
   - **единый EDID источника** — источник перечитывает EDID только у
     ведущего; ведомый «следует» за форматом, который источник выбрал по
     EDID ведущего.
5. **Связанность — источник инцидентов.** HPD re-negotiation одного чипа
   перезапускает общий источник, из-за чего **сосед** (уже перечитанный)
   проходит loss/re-lock и заново ставит свои sticky loss-latch **после**
   собственного `ClearEventLatches`. Отсюда финальный `ClearEventLatches()`
   по **всем** чипам в конце `CleanSourceRelock` и `lastRecoverAttempt = now`
   для всех чипов после общего reset (защита от само-триггера, 1.3.6).
   Полевой инцидент «7-е включение питания, чёрный экран i2c-2» — именно эта
   связанность: избыточный startup re-init recoverer'а потревожил общий
   источник, и «криво перелокировался» **ведомый** чип (§14, аудит §10).
6. **Порядок в командах:** S11 передаёт `--dev /dev/i2c-4 --dev /dev/i2c-2` —
   ведущий обрабатывается **первым**, ведомый вторым. Это намеренно:
   `Init` ведущего включает `RenegotiateHpd`, который перезапускает общий
   источник; он завершается (и источник успевает перелочиться) **до**
   настройки ведомого, поэтому HPD ведущего не сбивает уже собранный i2c-2.
   При общем hard reset обход в `PulseResetAndReinitAll` идёт в том же
   порядке (i2c-4 → i2c-2), а фазы разделены (handshake на всех → rebuild
   на всех).

> Практический вывод: «сломался один экран» на этой плате **почти всегда**
> событие общего источника (срез fbdev, HPD-цикл, reset), а не локальная
> проблема одного чипа — и лечение тоже общее (§7.5).

---

## 5. Запуск (boot flow)

### 5.1. S11lontium-config (start)

Выполняется BusyBox init при загрузке; ветки по `CELL_ID`/`MODIFICATION_ID`:
CELL-71 — базовая (1920×1080, dual), CELL-64 — модифицированная
(1024×768, `--cp-mode sdtv --channel-width single`). Последовательность
(одинаковая для обеих веток, за исключением параметров init):

1. `rm -f /var/run/lontium-recover.heartbeat` — старый heartbeat не должен
   судить свежего recoverer'а.
2. **`hdmi-switch off`** (fb0 blank=4): HDMI TMDS замолкает **до**
   конфигурации чипов — чистая стартовая точка (оба чипа без сигнала).
3. Запуск one-shot **init** в фоне:
   `lontium-config --dev /dev/i2c-4 --dev /dev/i2c-2 [параметры ячейки] &`
   (§5.3).
4. Запуск **supervisor-цикла recoverer'а** в фоновом subshell:
   `wait_for_init` (ждёт завершения init ≤30 с; wedged init убивается
   SIGTERM→SIGKILL, и цикл ждёт, пока init не умер на самом деле — D-state
   учтён), затем бесконечный цикл:
   `lontium-config --dev /dev/i2c-4 --dev /dev/i2c-2 … --recover
   --no-startup-reset --recover-window 30 --recover-max 10`, рестарт через
   2 с после любого выхода.
5. **`hdmi-switch on`** (fb0 blank=0): источник возвращается. Момент
   намеренно «пока init ещё жив»: чипы завершают конфигурацию (HPD re-assert,
   bounded 15-с re-lock-ожидание в `RenegotiateHpd`) под уже живым источником.
6. Backlight: `backlight-1/bl_power=0` (+ `backlight-2`, если есть —
   на dual-panel ячеек второй backlight по умолчанию выключен).
7. `gpioset gpiochipX 21=1` (ячейка-специфичный GPIO: gpiochip4 для CELL-64,
   gpiochip0 для CELL-71; назначение — в документации ячейки).
8. **`wait_for_lock`** (≤90 с): каждые 2 с —
   `lontium-config --dev /dev/i2c-4 --dev /dev/i2c-2 --check` (попытка ограничена
   25 с), пока **оба** чипа не ответят exit 0 (OK). «Sink before source»:
   остальной boot (weston) стартует только против залокалленных конвертеров.
   Таймаут — не ошибка: boot продолжается, recoverer доводит.

### 5.2. S99weston-watchdog

Стартует watchdog detached (`setsid`, stdio в /dev/null), idempotent через
lock-dir `/var/run/weston-watchdog.lock` (/boot-цепочка может запустить его
первой). Сами триггеры — §13.

### 5.3. one-shot init (`lontium-config` без флага режима)

`WorkInit` (App.cpp:234):

1. `GpioDevice(154, OUT, HIGH)` — пин экспортируется и держится **high**
   (чипы вне сброса) на всё время работы процесса.
2. **`PulseLow(250 мс)`** — единственный общий reset-импульс: оба чипа
   сбрасываются одновременно.
3. Для каждого `--dev` **в порядке командной строки** (сначала i2c-4 —
   ведущий, потом i2c-2 — ведомый): `LontiumDevice::Init(edid)` — полная
   последовательность §6.7. Ведущий идёт первым, чтобы его HPD/EDID-цикл
   перезапустил общий источник до настройки ведомого. Сбой на одном чипе
   не останавливает инициализацию второго; exit code:
   0 = все залокаллились, 1 = ошибка шины/чипа, 2 = инициализация прошла,
   но LVDS-лок не достигнут.

### 5.4. Старт recoverer'а (с 1.3.6)

Конструктор `LontiumRecoverer` (LontiumRecoverer.cpp:86):

1. `OpenDevices`: оба `--dev` открываются в **Probe-режиме** (отдельный fd
   для status-полла); не открывшийся чип логируется и пропускается; ноль
   открытых → исключение.
2. Per-chip состояние инициализируется «в прошлом»: `lastHardReset`,
   `recoverWindowStart`, `lastRecoverAttempt` — назад от `now`, чтобы первые
   `recoverMax` recovery легально уложились в окно при старте.
3. **`--no-startup-reset`** (ставят обе CELL-ветки S11): если флаг задан,
   конструктор **не** шлёт startup reset-импульс и **не** перечитывает
   чипы — S11 это уже сделал (п. 3–5 §5.1). Пин остаётся экспортирован и
   вооружён для будущих hard reset'ов. (До 1.3.6 этот шаг дублировал init
   S11 и был причиной «7-го включения»: избыточный reset + HPD/EDID-цикл
   пере-локировывал чипы криво → «locked, но мёртв».)
4. `Run()` (§7): SIGINT/SIGTERM-обработчики, основной 500-мс цикл.

---

## 6. Драйвер чипа `LontiumDevice`

Один объект = один чип на одной i2c-шине. Все последовательности следуют
vendor SDK (U5 / Keil reference).

### 6.1. Протокол доступа к регистрам

- I2C-адрес чипа: **0x32** (7-бит) — `I2C_SLAVE` ioctl при open
  (`I2cDevice.cpp:30`).
- **Запись** регистра — **одна** I2C-транзакция: `[0x32 W: reg, val]`
  (один `i2c_msg`). В отличие от прошивки коллеги (две транзакции с STOP),
  здесь регистр и данные идут в одном сообщении.
- **Чтение** — две части в одном `I2C_RDWR`: `[0x32 W: reg]` + repeated
  START + `[0x32 R: N байт]` (auto-increment burst).
- **Bank:** регистр **0xFF** выбирает банк: `0x00` default, `0x60` RX/TX,
  `0x80` HDMI RX. Bank — **общее состояние чипа**, а не fd: каждый
  bank-scoped вызов начинается с `SelectBank`.
- **Межпроцессный flock** (`LontiumDevice.cpp:42-147`): bank-selector общий
  для всех процессов, работающих с чипом (резидентный recoverer + one-shot
  `--check`/`--dump` от watchdog + `--test`). Per-chip advisory `flock` на
  `/tmp/lontium-<dev>-32.lock` сериализует **каждую** bank-scoped операцию
  между процессами; depth-counter делает его рекурсивным внутри процесса
  (Init/Recover/RecoverLink держат чип на всю последовательность).
  Acquisition ограничен **5 с** (retry 50 мс): wedged recoverer не может
  вечно держать one-shot-диагностику; по таймауту — предупреждение в лог и
  продолжение **без** lock.
- **Таймаут шины:** 100 мс на транзакцию (legacy ioctl `0x0702` — ядро
  6.1.115 платы принимает именно его, `I2cDevice.cpp:21`), 3 попытки,
  пауза 2 мс. Без таймаута вешающийся bus блокировал бы транзакцию вечно.
- **NACK-терпимость:** status/health-пути (`TolerantRead*`/`TolerantWrite*`)
  не бросают исключение на NACK — провал чтения **инкрементит**
  `failedReads` (данные о деградации), а не рвёт вызов. Конфигурационные
  пути (`WriteReg` в Init/Recover) бросают `std::system_error`.
- **2-of-3 верификация** (`TolerantReadVerified`, `LontiumDevice.cpp:1254`):
  нагруженный шина возвращает битово-сбитые ответы **без** NACK; два равных
  чтения принимаются, рассогласование разрешает третье (majority),
  «нестабильный» регистр считается `corruptReads`, а не значением.
  Используется: one-shot диагностика, Medium/Slow tier'ы резидентного полла,
  post-init верификация.
- **Probe-режим:** у one-shot режимов и recoverer'а status-полл идёт через
  **отдельный** fd того же адаптера (`_probe`), не мешая основному.
- Все функции возвращают чип в **default-банк (0x00)** перед выходом
  (контракт status/health/EDID-путей).

### 6.2. Ограниченные ожидания (named caps)

Один примитив — `WaitFor(isReady, timeoutMs, intervalMs)`
(`LontiumDevice.cpp:803`): полл до истления бюджета; исключение из `isReady`
(NACK) = «не готов, крути дальше». **Никаких бесконечных ожиданий**; удар в
cap — явная ошибка, которую вызывающий эскалирует.

| Cap | Значение | Условие |
|---|---|---|
| `ClkDetWaitMs` | 10 с | TMDS-часы есть (0x80:0x43.7) |
| `StableGateMs` | 10 с | единый гейт: `0x44.3` И `0x13.0` вместе `StableConsec = 4` опроса подряд, полл `StablePollMs = 100` мс |
| `TxFixSettleMs` | 300 мс | пауза после гейта перед первым TX-блоком |
| `LvdsLockWaitMs` | 3 с | LVDS PLL lock (0x80:0x87.5), с reset-kick'ами |
| `HpdRelockWaitMs` | 15 с | источник пере-локировался после HPD re-assert |
| `SettleWaitMs` | 10 с | one-shot settle перед чтением таймингов (`--check` — 5 с/чип) |

### 6.3. Чтение ID — `CheckChipId()` (LontiumDevice.cpp:737)

```
0xFF ← 0x60
burst-read: 0x00,0x01,0x02 (3 байта)
ожидаемо 0x16 0x04 0xB0  (LT8619C)
```

### 6.4. HPD — `SetHPD()` (LontiumDevice.cpp:1073)

Банк 0x80, регистр **0x06**, бит 3 (software HPD):
- ON: `0x06 = R(0x06) | 0x08`; OFF: `0x06 = R(0x06) & ~0x08`.

Для **ведущего** чипа (i2c-4) это управляет HPD-пином HDMI-источника;
для **ведомого** (i2c-2) — только внутреннее состояние (линия не подведена,
§4.1).

### 6.5. Rx-сброс — `RxReset()` (LontiumDevice.cpp:748)

Шестиступенчатая мягкая перезагрузка HDMI-приёмника, порядок — vendor SDK
(«Do not reorder it»). Все регистры банка 0x60. Бит **set = вне сброса**:

| # | 0x0E (PllSoftReset) | 0x09 (RxSoftReset) | пауза |
|---|---|---|---|
| 1 | 0xBF (всё, кроме RX PLL; bit6=0) | 0xFD (HDMI RX + CDR0-2 + BW + index + HW-lock-reset; lock-detect bit1=0) | 5 мс |
| 2 | 0xFF (+ RX PLL) | 0xFF (+ lock-detect) | — |
| 3 | 0xC7 (CDR-сторона в сброс; PLL-сторона жива) | 0x0F | 10 мс |
| 4 | 0xFF (phase interpolators обратно) | — | 10 мс |
| 5 | — | 0x8F (HDMI RX логика + CDR BW/index обратно) | 10 мс |
| 6 | — | 0xFF (CDR-каналы — завершение) | 50 мс |

Итого ~85 мс фиксированных пауз; на время исполнения приёмник неработоспособен.
Периферия (EDID shadow, DP-ID slave, CEC, MBIST, CSC, interrupt, video check)
не затрагивается (0x0C не трогается).

Последовательность **совпадает** с `lt8619c_RxReset` коллеги (`0x0E=0xBF`,
`0x09=0xFD → 0xFF/0xFF → 0xC7/0x0F → 0xFF → 0x8F → 0xFF`). В прежней версии
этого документа stage 1 ошибочно значился как `0xFE`/`0xF7` (`0xFE` — маска
`LvdsSoftReset`, а `0xF7` не соответствует ни одной ветке `RxReset`).

### 6.6. `KickPlls()` / `LockDetect()` / `SoftRelock()`

- **`KickPlls`** (:784) — **хирургический кик LVDS PLL**: чистое ядро
  `KickPllsCore(write)` (public, тестируется в
  `Tests/test_device_sequences.cpp`) пишет `0x0E = 0xFD`
  (`Bits(RxCal, RxPll, RxPi0, RxPi1, RxPi2, Ac, ClkGen)`: бит1 `LvdsPll`
  сброшен, бит0 `ClkGen` оставлен) → 50 мс → `0x0E = 0xFF`. `KickPlls` берёт
  `DeviceLock`, выбирает банк 0x60 и вызывает ядро. `0x09` и `0x0A` **не
  пишутся**: RX hardware lock-reset и lock-detect на кике не дёргаются, кик не
  форсирует RX re-acquisition. (В прежней версии дополнительно пульсировали
  `0x09` бит0 `RxPllLockHw` и `0x0A` бит6 `LvdsPll` lock-detect — это убрано
  выравниванием с прошивкой коллеги; см. §16.1.) Doc-комментарий хедера
  исправлен: surgical LVDS-PLL kick only (`0x60:0x0E: 0xFD→0xFF`), без
  прежней ошибочной ссылки на `0x60:0x0D`/`0x60:0x09`.
- **`LockDetect`** (:825): `KickPlls`, затем **3 суб-окна по 1 с**
  (`LvdsLockWaitMs = 3000`), полл `0x80:0x87.5` каждые 100 мс; промах окна —
  новый kick (без reset-шторма, но с полным бюджетом). Вердикт `bool`
  (не исключение) — вызывающий решает.
- **`SoftRelock(timeoutMs)`** (:853): `RxReset` + bounded-полл **RX**-lock
  (0x80:0x87.4). Быстрый путь для lock-loss: нет HPD-цикла, нет переписи
  конфига, панель не гаснет. Хороший сигнал пере-локируется за ~1–2 с.

### 6.7. `Init()` (LontiumDevice.cpp:1181)

Полная инициализация одного чипа под целевой EDID:

```
CheckChipId            → исключение при mismatch
RenegotiateHpd(edid)   → §6.8
RxReset                → §6.5
LvdsInit               → §6.9
LockDetect             → bool lvdsLocked (без lock — предупреждение, не сбой)
LvdsSoftReset          → §6.10
AdjustSyncPolarity     → §6.11
ColorConfig            → §6.12
ClearEventLatches      → §6.13
return lvdsLocked
```

### 6.8. `RenegotiateHpd()` (LontiumDevice.cpp:1158)

Пере-предложение EDID источнику через полный HPD-цикл (public; общий для
Init, RecoverLink и фазы 1 `PulseResetAndReinitAll`):

1. `SetHPD(OFF)`;
2. пауза 300 мс;
3. `SetEDID(edid)` — §6.14 (EDID загружается при **сбитом** HPD: источник
   перечитает его при re-assert);
4. `SetHPD(ON)`;
5. пауза 500 мс;
6. bounded-ожидание (`HpdRelockWaitMs` = 15 с, полл 100 мс)
   `(0x87 & 0x10) || (0x43 & 0x80)` — RX lock или хотя бы TMDS-активность.
   **Отсутствие источника — предупреждение, не ошибка**: приёмник
   переконфигурирован, линк поднимется, когда источник появится.

Для i2c-4 шаг 1/4 гасит/поднимает HPD **единственного** источника;
для i2c-2 — только локальные регистры (§4.2 п. 2).

### 6.9. `LvdsInit()` / `LvdsInitTolerant()` (LontiumDevice.cpp:880)

Конфигурация LVDS-выхода. `LvdsInit` — бросает исключение; `LvdsInitTolerant`
— возвращает `false` + описание (используется recover-контекстами, где
«нет источника» — состояние, а не сбой). Последовательность
(каждая запись `write()` = запись + пауза 1 мс, как во всех reference-драйверах):

1. **Банк 0x80:** `0x2C |= 0x30` (`CLK_STABLE_OPT = CLK_DET & ~FREQ_CHG` —
   критерий «вход стабилен»); `0x08 &= ~0x80` (SPDIF-аудио выкл — дефолт вкл).
2. **Банк 0x60, системное тактирование:**
   `0x80 = 0x08` (xtal 25 МГц, ring bias 100 мкА — дефолт);
   `0x89 = 0x80` (REXT external 2 кОм, дефолтный chop);
   `0x06 = 0xE6` (TX clock gates: LVDS TX + BT TX + EDID shadow +
   video-check sys/pix — power-up выходных модулей).
3. **Ожидания (банк 0x80), bounded:**
   - `0x43.7` — TMDS-часы есть (`ClkDetWaitMs`, ≤10 с, полл 100 мс). Провал →
     всегда `false`/исключение: часов нет, конфигурировать нечего;
   - единый `StableGate` (`StableGateMs = 10 с`, `StablePollMs = 100`,
     `StableConsec = 4`): в каждом опросе две отдельные I2C-транзакции —
     `0x44` (бит3 `ClkStable`) и `0x13` (бит0 `HsyncDet`); обе должны быть
     истинны 4 опроса подряд, один сбой или NACK сбрасывает серию. Провал →
     `false`/исключение, либо (при `rebuildOnGateFail = true`) warning в
     `failure` и продолжение с TX-конфигурацией;
   - `TxFixSettleMs = 300` мс — settle после гейта перед первым TX-блоком.
   У коллеги гейт успешен на первой подходящей итерации (по 200×50 мс), без
   требования N последовательных сэмплов; `StableConsec = 4` и 300-мс settle —
   наше усиление перенесённого паттерна.
4. **Банк 0x60, TX-контур:** пульс сброса LVDS TX-контроллера
   (`0x0D` бит2: clear → 5 мс → restore → 50 мс) **до** первой конфигурации.
5. **Записи конфигурации (банк 0x60):**

   | Рег | Значение | Смысл |
   |---|---|---|
   | 0x59 | `lvdsMap|lvdsOutput|syncMode|colorDepth|cdPortSwap|rbColorSwap` | LVDS-формат из `LontiumConfig` (дефолт: 0x40 = VESA, output on, sync, 8-bit) |
   | 0x5F | 0x00 (8-bit) / 0x38 (6-bit, dither+round) | dithering |
   | 0x8B | 0x90 | clk-detect компаратор (HW-quirk: bit7 не латчится, read-back 0x10) |
   | 0x4C, 0x4D | 0xFF, 0xFF | все аудио-пины → GPIO (аудио на плате не используется) |
   | 0x04 | 0xF2 | clock'ировать регистрируемые блоки (ana/bim/hdmi/hdcp/lvdspll-lock) |
   | 0xA0 | 0x58 | LVDS PLL: adaptive charge pump + lock-detect + pixel ref (быстрый первый lock) |
   | 0xA4 | `channelWidth` | PLL pre-divider (single=0 / dual=1) |
   | 0xA8 | 0x00 | TTL PHY выкл (линия LVDS, не TTL) |
   | 0xBA, 0xC0 | 0x18, 0x18 | absolute+relative bias обоих портов (vendor-значения) |
   | 0xB0–0xB4 | 0x66 | 3.5 мА на все TX-ланы (оба ниббла) |
   | 0xB5–0xB9, 0xBB–0xBF | 0x41; 0xB8=0x4C, 0xBE=0x4C | clock-ланы: VCOM 1.20 V, tail R; C3/D3 — +4 serial-clk delay (дефолт) |
   | 0xA0 | 0x18 | **финальный** 0xA0: adaptive CP выкл (стабильный режим) |
   | 0xA1 | 0xB0 | LPF select B, LPFRES 0 (vendor reference) |
   | 0xA2 | 0x10 | charge pump current 1 |
   | 0x5C | `channelWidth` | ширина шины (single/dual port) |

### 6.10. `LvdsSoftReset()` (LontiumDevice.cpp:1019)

Ссылочная финальная последовательность re-lock'а LVDS-выхода (банк 0x60):

```
0x06 ← 0x7F      (TX clock gates: LVDS TX clock выкл)
0x0E ← 0xFE      (bit0 ClkGen=0: TX clock generator в сброс; bit1 LvdsPll=1 — LVDS PLL жив)
0x0D ← 0xFB      (bit2 LvdsTx=0: LVDS TX controller в сброс; BtTx/BtAfifo/Pattern=1 — released)
   5 мс
0x0D ← 0xFF
0x06 ← 0xFF
0x0E ← 0xFF
0x04 ← 0xE2      (register clock gates снова — БЕЗ HDCP бита:
                   линия не поддерживает HDCP, защищённые источники
                   показывают чёрный по дизайну)
```

Doc-комментарий хедера (:333–344) соответствует коду: сбрасываются TX clock
generator и LVDS TX controller, LVDS PLL остаётся работать; BT TX/afifo не
сбрасываются. Старая заметка аудита §1(A) («LVDS TX controller не
сбрасывается») неверна — ср. `!docs/LT8619C_project_audit.md` §7.1 I-3.

### 6.11. `AdjustSyncPolarity()` (LontiumDevice.cpp:1036)

- **Keep** (дефолт): **ничего не пишет** — вывод пропусает детектированную
  входную полярность (0x05 не трогается).
- **Auto** (SDK-семантика): читает детектированную полярность `0x80:0x17`
  и текущую коррекцию `0x80:0x05`; для каждого активного-низкого sync **XOR**-
  включает бит коррекции (не абсолютная запись — повторный вызов no-op,
  абсолютная запись переинвертировала бы уже верный вывод при каждом
  re-init).

### 6.12. `ColorConfig()` (LontiumDevice.cpp:1127)

Читает AVI-info цветовой формат `0x80:0x71`:
- **YCbCr** (`NonRgb`): `0x07 = 0x8C` (CSC pix clk + 422→444 + YCbCr→RGB),
  `0x52 = 0x01` (если 4:2:2 — нужен 422→444 stage) или `0x00`,
  `0x53 = 0x40 | cpConvertMode` (матрица из конфига: sdtv/sdpc/hdtv/hdpc).
- **RGB**: `0x07 = 0x80` (только ядро CSC), `0x53 = 0x00` (конверсия выкл).

RGB→YCbCr 4:2:2 в этом направлении не реализован (RGB проходит насквозь).

### 6.13. `ClearEventLatches()` (LontiumDevice.cpp:1063)

Банк 0x60: `0x38 = 0x39 = 0x3A = 0x3C = 0x00` — сброс sticky event-latch'ей
(0x40/0x41/0x42/0x44). Часть каждого re-init: после recovery latch'и,
зафиксировавшие эпизод, вызвавший recovery, не должны выглядеть как новые
события для health-монитора.

### 6.14. EDID — `SetEDID()` / `ReadEdidShadow()`

**Запись** (`SetEDID`, :1084), банк 0x80:

```
0x8E ← 0x07                    (DdcShadow + Ddc60Slave + ShadowAccess)
for offset in 0, 63, 126, 189, 252:
    0x8F ← offset              (shadow write pointer)
    burst: 0x90 + ≤63 байта    (256 Б = 5 чанков: 63×4 + 4)
0x8E ← 0x02                    (restore; на любом сбое — в catch, best-effort)
```

63 байта — лимит i2c-dev (64 Б на сообщение включая адресный байт).
256 Б = 128 Б base block + 128 Б Lontium-специфичного вторичного блока
(без стандартного 00 FF extension-заголовка; blob'ы взяты как есть из
vendor SDK, `edidMap` в App.cpp:33).

**Чтение** (`ReadEdidShadow`, :646): save `0x8E` → `0x8E = 0x07` → 5 чанков
по 63 Б (перед **каждым** чтением `0x8F` выставляется заново — указатель
auto-increment, и «верификационное» перечитание без сброса 0x8F бы прочло
**другие** чанки и дало ложный corruption) → restore `0x8E` и default-банк.
Verified-режим: 2-of-3 на чанк.

### 6.15. `Recover()` / `RecoverLink()` / `RebuildVideoPath()` (LontiumDevice.cpp:1201/1214)

- **`Recover(bool rebuildOnGateFail = false)`** — re-init на месте, без
  источника-интеракции: `RxReset → LvdsInitTolerant(&failure, flag) →
  LockDetect → LvdsSoftReset → AdjustSyncPolarity → ColorConfig →
  ClearEventLatches`; `true` = LVDS lock достигнут. При `flag = false`
  (default) провал TMDS-часа или гейта бросает `std::runtime_error`; при
  `flag = true` провал гейта не бросает: `failure` логируется warning'ом, TX
  всё равно конфигурируется (форсированная пересборка; провал TMDS-часа
  по-прежнему abort). Дефолтный аргумент сохраняет совместимость с
  `App.cpp` и вызовом recoverer'а `Recover()`.
- **`RecoverLink(edid)`** — то же + `RenegotiateHpd` спереди; «нет источника»
  — **warning** (`LvdsInitTolerant`), `false`, а не исключение: источник
  может отсутствовать легально, а приёмник всё равно переконфигурирован.
- **`RebuildVideoPath(failure)`** — `RxReset → LvdsInitTolerant(failure, true)
  → LockDetect → LvdsSoftReset → AdjustSyncPolarity → ColorConfig →
  ClearEventLatches`; без HPD-цикла, с форсированной TX-конфигурацией при
  провале гейта. Используется фазой 2 `PulseResetAndReinitAll` (§7.4).
- **`RenegotiateHpd(edid)`** — public; используется `Init`, `RecoverLink` и
  фазой 1 `PulseResetAndReinitAll`.
- **Общий хвост video-path:** `Init`, `Recover`, `RebuildVideoPath` и
  `RecoverLink` завершаются private-хелпером
  `CompleteVideoPath(warnOnNoLock)`: `LockDetect → (Init-warning при
  отсутствии lock) → LvdsSoftReset → AdjustSyncPolarity → ColorConfig →
  ClearEventLatches`; возвращает вердикт `LockDetect()`. Различающиеся
  префиксы (HPD/EDID, tolerant/throw, ранний `false` до хвоста) остаются в
  вызывающих методах, поэтому поведение и порядок записей не меняются.

### 6.16. Тест-функции (используются `--test deep`)

- **`TestPatternEnable(type)`** (:1362): `0x60:0x74 |= 0x08` (TX source =
  внутренний паттерн-генератор T2), `0x75 = type<<3`. **`TestPatternDisable`**
  снимает бит. **`PatternMonitorFlags`** читает `0x60:0x4F` (VT/HT/DE/data
  counter-check). Полевая особенность: на этой плате `0x4F` **всегда 0x00**
  — паттерн-монитор не функционален (investigation §4.3, parked).
- **`SweepEq()`** (:1386): для каждого data-lane (0x80:0x2D/0x2E/0x2F) sweep
  EQ-индекса 0..15 (запись → 50 мс → чтение 0x43/0x87/0x44); score =
  100·RxLock + 50·(нет HewChg) + 10·(EQ scan done на канале); лучший
  записывается; **flat score → восстановление исходного** (auto-EQ) значения.
  Финальный `LockDetect` — сходимость на новых настройках.
- **`SoftResetPlls()`** (:1458): один `KickPlls` без полла lock'а.

---

## 7. Главный цикл: `LontiumRecoverer` (режим `--recover`)

Резидентный монитор: round-robin по чипам, цикл **500 мс**, до SIGINT/SIGTERM.
У каждого чипа **свои** `HealthMonitor` и лестничные счётчики (per-chip
автономия, §4.2 п. 3); общие ресурсы — reset-пин и источник (§4.2 п. 4).

### 7.1. Чтение снапшотов: tiered-кэш

Полный 65-регистровый набор читается: при старте, после recovery, после
format change, после failed read. В steady state — по tier'у на цикл
(`pollCycle`):

| Tier | Регистры | Период | Верификация |
|---|---|---|---|
| Fast | 20 (10× 0x60: ID, VTIME, H/V totals; 10× 0x80: det/freq/lock/EDID-valid) | каждый цикл (500 мс) | single read |
| Medium | 5 (sticky latches 0x40/41/42/44 + LVDS AFIFO 0x58) | каждый 10-й (5 с) | 2-of-3 |
| Slow | 40 (config invariants + статика/калибровка) | каждый 20-й (10 с) | 2-of-3 |

Каждый прочитанный tier **сливается в кэшированный** полный снапшот —
проверки видят все 65 регистров, а полл берёт ~23 чтения/цикл вместо 65
(нагруженный шина дороже, чем кажется). Провал tier'а — один плохой refresh:
следующий Fast-цикл решает. Полный снимок и tier-чтение используют общий
private-хелпер `LontiumDevice::ReadHealthRegisters`: одинаковый выбор банков,
подсчёт `failedReads`/`corruptReads` и возврат в default-банк; различаются
только наборы регистров и флаг `verified`.

### 7.2. Цикл на один чип (порядок проверок)

В `Run()` шаги цикла вынесены в private-методы
`RefreshSnapshot` / `HandleUnreachable` / `HandleSourcePresence` /
`HandleFormatChange` / `HandleStall` / `HandleLossLatch` / `HandleDegraded`;
порядок вызовов, `continue`, heartbeat-точки и rate-limit остались прежними.
Выбор действия в degraded-ветке вынесен в чистую тестируемую функцию
`DecideDegradedAction` (`SoftRelock` / `Recover` / `RecoverLink`).
Исполнение device-вызова, логирование и перехват исключения централизованы
в `ExecuteAttempt`; счётчики и правила «после успеха/ошибки» по-прежнему
обновляются в своём пути (у путей они разные).

Для каждого устройства (i2c-4, затем i2c-2), на каждом цикле:

1. **Heartbeat** перезаписывается **до** любой блокирующей операции
   (snapshot, recovery, reset pulse) — внешний supervisor не принимает
   долгую recovery за вешание.
2. **Снапшот** (по 7.1) → `chipStates[i]`.
3. **UNREACHABLE** (все 65 чтений NACK, только fast/full): логируется один
   раз на переход; после **10 циклов тишины (5 с)** + разрывы rate-limit —
   `PulseResetAndReinitAll()` (общий reset + re-init **всех** чипов).
4. **Появление источника** (TMDS 0→1, подтверждено **2** поллами —
   bit-flip CLK_DET не должен рвать конфигурацию): `Recover()` полного
   re-init чипа + `VerifyAfterReinit` + сброс stall-состояний (эпизод
   «старого» источника непереносим).
5. **Format change** (`FormatChangePending` от C16b/C31/C41):
   `ColorConfig()` + `AcceptFormat` (новый формат = новая базовая линия,
   иначе C31/C41 бы срабатывали каждый цикл) + полный снапшот на след. цикл.
6. **Stalled output** (TMDS и RX lock стоят, LVDS lock **нет** — «застрявший
   выход», в который one-shot boot init может оставить чип): debounce
   **30 циклов (15 с)** — lock-бит полевоненадёжен; при `awaitingHeal`
   счётчики **замораживаются**, а не сбрасываются (иначе лестница сбрасывалась
   бы после каждого failed recovery). Эскалация (чистая функция
   `DecideStallAction`): 0–1 → `Recover`, 2 → `RecoverLink`, 3+ → `HardReset`;
   cap `lvdsStallEscalation` = 3; после **3** hard reset'ов эпизода — give-up
   (чип остаётся в покое до lock'а или исчезновения источника). Это отдельная
   stall-лестница, не путать с degradation-шкалой `recoverFails` ниже.
7. **Loss-latch edge** (sticky loss-latch 0x40/0x42/0x44 + AFIFO, свежий
   0→1, линк при этом **залокаллен** — чистая функция
   `DecideLossEdgeAction(latchSet, seen, rateLimited, linkLocked)`):
   «locked, но мёртв» — состояние, которое чип-сторона soft re-init **не
   лечит** (field-verified: чёрная панель, все lock-биты up, инварианты
   **чистые**). Действие — **`CleanSourceRelock()`** (§7.5). Edge,
   «съеденный» rate-limit gap'ом, consumed; при **полном окне** edge
   **сохраняется** до истления окна (не теряется навсегда).
8. **Degradation** (`DegradationFinding`: `HealthMonitor::Evaluate` →
   первый finding ≥ Degraded в priority-порядке; на stale-снапшоте —
   предыдущий finding, debounce заморожен):
   - healthy (reason пуст) → все streak-счётчики обнуляются;
   - **chronic** (деградация, но RX и LVDS lock'и стоят): после
     **ChronicCap = 20** циклов (10 с) auto-recovery **остановлен** — линк
     оставляют работать деградированным (reset-шторм хуже); ещё
     **ChronicHardResetCycles = 100** циклов (50 с) — общий hard reset
     (backoff 30 с);
   - rate-limit: ≤ `recoverMax` recovery в окно `recoverWindowSec`
     (S11: 10 в 30 с) + минимум **5 с** между попытками;
   - **быстрый путь lock-loss** (C11/C20/C23 при живом TMDS): сначала
     **`SoftRelock`** (RX-reset only, без HPD/конфига, панель не гаснет);
     после **2** промахов — полный re-init;
   - полный re-init: `recoverFails < ReNegotiateAfter` → `Recover()`,
     `recoverFails ≥ ReNegotiateAfter` → `RecoverLink()` (HPD/EDID
     re-negotiation); `ReNegotiateAfter = 5` (отдельная от stall-лестницы
     шкала; `HardResetAfter = 3` не менялся);
     no-lock re-init — **неудачная** попытка (`RecoverFailsAfterReinit`:
     success сбрасывает лестницу, no-lock сдвигает — тихий re-init не может
     вечно парализовать эскалацию);
   - recovery, оставивший линк деградированным **PersistCycles = 10**
     поллов (5 с), считается неудачным;
   - `renegFails ≥ 3` (HardResetAfter) — **общий hard reset**
     (`PulseResetAndReinitAll`, backoff 30 с).
9. `VerifyAfterReinit(i)` после каждого recovery: verified-снапшот →
   re-seed монитора (чтобы транзиенты **собственного** recovery не
   перезапустили вызвавшие его проверки) → сверка **всех** config
   invariants + EDID shadow; при подтверждённом mismatch — одна перезапись
   EDID (без рекурсии; стойкий дрейф поймают последующие C50-циклы).

### 7.3. Rate-limit и heartbeat

- Окно rate-limit истекает в реальном времени **для всех** достижимых чипов,
  включая здоровые (иначе stall-чип с пустым reason уходил бы за `continue`
  до конца жизни с полным окном).
- Heartbeat: `<epoch> ok|degraded|unreachable …` (по токenu на чип, в порядке
  `--dev`), перезапись (trunc) каждый цикл + перед длинными операциями.
  Запись — до любого per-chip действия, которое может занять десятки секунд.
- SIGINT/SIGTERM → атомарный флаг, по выходе из цикла — финальная строка
  статуса на чип (window/fails) и restore обработчиков.

### 7.4. `PulseResetAndReinitAll()` (LontiumRecoverer.cpp:744)

Общий hard reset (вызывается: unreachable ×5 с, stall-эскалация, chronic
persist, renegFails ≥ 3):

1. Heartbeat refresh.
2. **GPIO 154: low 250 мс → high** — **оба** чипа в сброс одновременно.
3. **Фаза 1 (все чипы):** для каждого (порядок `--dev`: i2c-4 → i2c-2)
   heartbeat refresh → `RenegotiateHpd(edid)` (сбросившийся чип **обязан**
   получить EDID и HPD-состояние). NACK-исключение логируется и не рвёт обход:
   чипы на этой фазе независимы.
4. **Фаза 2 (все чипы):** для каждого heartbeat refresh →
   `RebuildVideoPath(&failure)` (RxReset + форсированная TX-конфигурация +
   LockDetect + LvdsSoftReset + AdjustSyncPolarity + ColorConfig +
   ClearEventLatches; без HPD) → `recoverFails = RecoverFailsAfterReinit(...)`
   → `lastAttemptWasReneg = true` (провал учитывается в reneg-эскалации) →
   `lastHardReset = now`, **`lastRecoverAttempt = now` для ВСЕХ чипов**
   (импульс ударил по всем: никто не может ре-фаерить в течение gap'а) →
   `VerifyAfterReinit`; в catch на чип — тот же bookkeeping, включая
   `lastHardReset`/`lastRecoverAttempt`/`renegFails`. Фаза 2 выполняется для
   всех чипов, даже если фаза 1 бросила исключение на одном из них.
5. Симметричный порядок (reference firmware: все `RxReset`, затем все
   `configLVDS`) убирает переплетение полного ребилда одного чипа с handshake
   соседа: сосед больше не перелокируется посреди чужого ребилда.

### 7.5. `CleanSourceRelock()` (LontiumRecoverer.cpp:788)

Единственное полевое лечение «locked, но мёртв»: чип, прошедший
loss/re-lock, перестраивается **криво**, и чистый source re-lock — единственный
способ заставить его перелокироваться чисто:

1. `SetFbBlank(4)` — `/sys/class/graphics/fb0/blank = 4`
   (FB_BLANK_POWERDOWN): **единственный** источник замолкает, **оба**
   чипа теряют lock (панели на мгновение гаснут — ожидаемо).
2. 2 с.
3. `SetFbBlank(0)` — источник возвращается.
4. 2 с.
5. `PulseResetAndReinitAll()` (§7.4) — общий reset + полная re-init обоих.
6. **Финальный `ClearEventLatches()` на ВСЕХ чипах**: per-chip HPD
   re-negotiation внутри шага 5 может сбросить и заново залокировать
   **уже перечитанного соседа**, поставив его sticky loss-latch **после**
   его собственного `ClearEventLatches` (связанность общего источника,
   §4.2 п. 5). Без этого шага clean re-lock немедленно ре-триггерил бы
   loss-latch heal (само-триггер).

### 7.6. Состояние «нет источника»

Все re-init-пути допускают отсутствующий источник (bounded 10-с ожидания
`LvdsInitTolerant`, 15-с re-lock wait `RenegotiateHpd` — warning, не error):
приёмник переконфигурирован и поднимет линк, когда источник появится.
Появление источника детектится п. 4 и вызывает полный re-init.

---

## 8. Карта регистров LT8619C (используемая кодом)

Доступ: 7-битный I2C-адрес **0x32**; **0xFF** — выбор банка.
Все перечисленные регистры реально используются в коде.
*(инференс) — смысл восстановлен из комментариев/названий.*

### 8.1. Банк 0x60 (RX/TX)

| Адрес | R/W | Где используется | Смысл |
|---|---|---|---|
| 0x00–0x02 | R | `CheckChipId`, C01, снапшот | Chip ID = 0x16 0x04 0xB0 |
| 0x04 | R/W | `LvdsInit` 0xF2, `LvdsSoftReset` 0xE2, C50, C60 | module register clock gates (ana/bim/hdmi/hdcp/lvdspll-lock/gpio-test) |
| 0x06 | R/W | `LvdsInit` 0xE6, `LvdsSoftReset` 0x7F→0xFF, C50 | TX module clock gates (lvds-tx/bt-tx/edid/dp-id/cecc/vidchk/int) |
| 0x07 | R/W | `ColorConfig` 0x8C/0x80, C50 | CSC clock gates |
| 0x09 | R/W | `RxReset` 0xFD→0xFF→0x0F→0x8F→0xFF, C15, C34, C40 | soft reset HDMI RX/CDR/lock-detect; **set = вне сброса** |
| 0x0A | R/W | не используется после хирургического кика (enum остался) | LVDS PLL lock-detect soft reset |
| 0x0D | R/W | `LvdsInit` (бит2 пульс), `LvdsSoftReset` 0xFB/0xFF | soft reset pattern/lvds-tx/bt-tx/bt-afifo |
| 0x0E | R/W | `RxReset` 0xBF/0xFF/0xC7, `KickPlls` 0xFD/0xFF, `LvdsSoftReset` 0xFE/0xFF, C50 | soft reset RX-cal/RX-PLL/PI0-2/audio-PLL/LVDS-PLL/clkgen |
| 0x10–0x12 | R | снапшот, C30 | VTIME[23:0] — измеренный период кадра, sys_clk |
| 0x13 | R | status, C34 | ширина Vsync, линии |
| 0x14/0x15 | R | status | Hsync width [11:8]/[7:0] |
| 0x16 | R | status | V back porch |
| 0x17 | R | status | V front porch |
| 0x18/0x19 | R | status | H back porch [11:8]/[7:0] |
| 0x1A/0x1B | R | status | H front porch [11:8]/[7:0] |
| 0x1C/0x1D | R | status, C31, снапшот | V total [11:8]/[7:0] (Hi masked 0x0F) |
| 0x1E/0x1F | R | status, C31, снапшот | H total [15:8]/[7:0] |
| 0x20/0x21 | R | status, снапшот | V active [11:8]/[7:0] |
| 0x22/0x23 | R | status, снапшот | H active [15:8]/[7:0] |
| 0x38/0x39/0x3A/0x3C | W | `ClearEventLatches` | latch clear (сбрасывают 0x40/0x41/0x42/0x44) |
| 0x40 | R | C15-нет/C20-нет… C34, C40, снапшот | sticky: RXPLL lock/loss, HDMI mode, hsync, DPLL |
| 0x41 | R | C41, снапшот | sticky: VIC change, audio, ECC |
| 0x42 | R | C15, C40, снапшот | sticky: CDR lock/loss, RX clk det, clk stable |
| 0x44 | R | C33-нет, C40, снапшот | sticky: LVDSPLL lock/loss, AFIFO full/empty |
| 0x4C/0x4D | W | `LvdsInit` 0xFF/0xFF | audio pin mux → GPIO |
| 0x4F | R | `PatternMonitorFlags` (deep) | pattern VT/HT/DE/data flags (на плате всегда 0x00) |
| 0x52 | R/W | `ColorConfig` 0x01/0x00, C50 | YUV convert enables (422→444 и др.) |
| 0x53 | R/W | `ColorConfig` 0x40\|mode / 0x00, C50 | YCbCr→RGB enable + режим матрицы |
| 0x58 | R | C33, снапшот | LVDS AFIFO full/empty (RO биты1:0) |
| 0x59 | R/W | `LvdsInit`, C50 | LVDS output format (VESA/JEIDA, DE, depth, swaps) |
| 0x5C | R/W | `LvdsInit`, C50 | bus width single/dual |
| 0x5F | R/W | `LvdsInit` 0x00/0x38, C50 | dither 8→6 |
| 0x74 | R/W | `TestPatternEnable/Disable` | бит3: TX source = внутренний паттерн |
| 0x75 | W | `TestPatternEnable` | тип паттерна (биты5:3) |
| 0x80 | R/W | `LvdsInit` 0x08, C50 | sys clk: xtal / ring + ring bias |
| 0x89 | R/W | `LvdsInit` 0x80, C50 | REXT external 2k / internal + bandgap chop |
| 0x8B | R/W | `LvdsInit` 0x90, C50 | RX clk-detect (bit7 не латчится: read-back 0x10) |
| 0x91/0x92 | — | (определены, в health-набор не включены) | BT clk phase / RX term cal |
| 0xA0 | R/W | `LvdsInit` 0x58→0x18 (two-stage), C50 | LVDS PLL: pd/adaptive-cp/lock/pix-ref |
| 0xA1 | R/W | `LvdsInit` 0xB0, C50 | LVDS PLL LPF |
| 0xA2 | R/W | `LvdsInit` 0x10, C50 | charge pump current / BT clk polarity |
| 0xA4 | R/W | `LvdsInit`, C50 | PLL pre-divider /1…/8 |
| 0xA8 | R/W | `LvdsInit` 0x00, C50 | TTL PHY (выкл: линия LVDS) |
| 0xB0–0xB4 | R/W | `LvdsInit` 0x66, C50 | TX lane drive current (3.5 мА) |
| 0xB5–0xB9, 0xBB–0xBF | R/W | `LvdsInit` 0x41/0x4C, C50 | TX clock lanes (VCOM 1.20 V, tail R; C3/D3 +4 delay) |
| 0xBA/0xC0 | R/W | `LvdsInit` 0x18, C50 | channel bias C/D (abs+rela) |
| 0xFF | W | все | **выбор банка** (0x00/0x60/0x80) |

### 8.2. Банк 0x80 (HDMI RX)

| Адрес | R/W | Где используется | Смысл |
|---|---|---|---|
| 0x05 | R/W | `AdjustSyncPolarity` (auto), C50 | H/V sync полярность-коррекция (биты5:4) |
| 0x06 | R/W | `SetHPD`, C50 (0x08) | **software HPD** (бит3) — к источнику только у ведущего чипа |
| 0x08 | R/W | `LvdsInit` (clr бит7) | SPDIF audio enable |
| 0x13 | R | status, C11, C17, settle | hsync detected (бит0), TMDS ECC live (бит3) |
| 0x17 | R | `AdjustSyncPolarity`, C32, снапшот | детектированная H/V полярность + pixel-clock FIFO full/empty |
| 0x2C | R/W | `LvdsInit` (|= 0x30), C50 (маска 0x30) | CLK_STABLE_OPT + freq-change threshold |
| 0x2D/0x2E/0x2F | R/W | `SweepEq` | ручной per-lane TMDS EQ index |
| 0x43 | R | C10, C12, settle, status | **TMDS clock detect** (бит7) + EQ scan done (биты2:0) |
| 0x44 | R | C13/C14/C16, status, снапшот | FREQ_CHG/HewChg/ClkStable + kHz[18:16] |
| 0x45/0x46 | R | status, снапшот | input kHz [15:8]/[7:0] (19-бит) |
| 0x71 | R | `ColorConfig`, C50 | AVI info byte1: Y1Y0 цветовой формат |
| 0x7F | R | C24, снапшот | RX PLL VCO current set [5:0] (auto-cal результат) |
| 0x80/0x81 | — | (определены, не используются) | RX PLL lock-hold/wait timers |
| 0x87 | R | C20–C23, C60, `LockDetect`, status | **PLL lock**: LVDS (5), RX (4), cal done (3), cal fail (2), min/max lock (1:0) |
| 0x8E | R/W | `SetEDID`/`ReadEdidShadow` (0x07→0x02), C50 | EDID interface: DDC shadow / 0x60 slave / shadow access |
| 0x8F | W | EDID чанки (offset, auto-increment) | EDID shadow pointer (не инвариант) |
| 0x90 | R/W | EDID burst 256 Б | EDID shadow data |
| 0x91 | R | C42, снапшот | internal EDID valid (бит0) + CEC int |
| 0xFF | W | все | выбор банка |

Наложения адресов между банками (0x06, 0x13, 0x05…) — независимые
регистры разных банков.

---

## 9. Подсистема EDID

### 9.1. Хранение

EDID живёт **в чипе** (shadow ROM, 0x80:0x90–0xFE), не в flash MCU (в отличие
от проекта коллеги). В утилите — таблица `edidMap` (`App.cpp:33`) с двумя
встроенными blob'ами:

| Имя | Содержимое |
|---|---|
| `1920x1080` (дефолт) | 256 Б: base block 1920×1080 + Lontium-вторичный блок 128 Б (vendor SDK, как есть) |
| `1024x768` | 256 Б: base block 1024×768 + вторичный блок (используется CELL-64) |

Выбор: `--edid 1920x1080|1024x768`. Загрузка в чип — §6.14 (5 чанков по 63 Б
через `0x8F`/`0x90`, `0x8E` открывает/закрывает shadow access).

### 9.2. Валидация и сверка

- **`CompareEdid(read, expected)`** — количество отличающихся байт
  (разность длин считается недостающими байтами как 0).
- **C42** — бит «internal EDID valid» (0x80:0x91) должен стоять; 3 цикла
  без него → Warn.
- **Post-init верификация** (`VerifyAfterReinit`): после каждой recovery
  shadow перечитывается **verified** (2-of-3 на чанк) и сравнивается с
  загруженным blob'ом; mismatch → одна перезапись (без рекурсии).

### 9.3. Как EDID доходит до источника

Только через **ведущий** чип (i2c-4): источник читает его по DDC (HDMI I2C)
при HPD-подъёме. EDID ведомого чипа (i2c-2) источником **никогда не
читается** — линия DDC к нему не подведена (§4.1); загрузка туда нужна лишь
для собственного подъёма чипа после reset.

---

## 10. Health-движок (`LontiumHealth`)

### 10.1. Снапшот

`HealthSnapshot`: `map<(bank<<8)|reg, byte>` + `failedReads` /
`corruptReads` / `totalReads` / `readsValid`. Ключи: `K60(reg)` = 0x6000|reg,
`K80(reg)` = 0x8000|reg — наложения банков не коллидируют.
`AllFailed()` (failed == total) = устройство недостижимо.
Канонический набор: **65** регистров = 51× 0x60 + 14× 0x80
(`LontiumDevice.cpp:314-383`, size закреплён `static_assert`).
Исключены из набора: PatternMonitor (только deep-тест), BtClkPhase/RxTermCal,
audio-регистра, IntOut, EdidAddr (auto-increment pointer).

### 10.2. Проверки (C01–C61)

`HealthMonitor::Evaluate(snap, scope)`: AllFailed → ничего (вызывающий
обрабатывает unreachable); partial NACK (`!readsValid`) → **ничего**,
debounce **заморожен**. Первый valid-снапшот со signal+RX-lock+ClkStable
**сеет базовую линию** (kHz, H/V totals, VTIME, VCO) и сам по себе
drift-findings не даёт. Каждая проверка — streak-счётчик (N consecutive →
finding); one-shot режим (`--check`) — debounce выключен (threshold = 1).

`EvaluationScope::Full` (default) гоняет все 26 проверок — для `--check`,
`--dump`, `--test` и тестов. `EvaluationScope::Resident` (recoverer) гоняет
16 проверок, способных повлиять на recovery: C01, C04, C10, C11, C13, C16,
C17, C20, C22, C23, C30, C31, C32, C40, C41, C50 (Degraded/Recover и
format-change latch). Диагностические Warn/Log-проверки C12, C14, C15, C21,
C24, C33, C34, C42, C60, C61 в resident-режиме пропускаются, но остаются
доступны в Full. Уникальность `kFindingPriority` проверяется `static_assert`.

| ID | Условие | Severity | Debounce | Группа |
|---|---|---|---|---|
| C01 | chip ID ≠ 16 04 B0 | **Recover** | 3 | идентичность |
| C04 | snapshot внутренне не согласован (NACK-free corruption) | Degraded | 2 | целостность |
| C10 | нет TMDS-часов | Degraded | 3 | вход |
| C11 | нет hsync | Degraded | 3 | вход |
| C12 | EQ scan не завершается (при наличии сигнала) | Warn | 5 | вход |
| C13 | half-eye width меняется (при наличии сигнала) | Degraded | 10 | вход |
| C14 | входной час не стабилен (при наличии сигнала) | Warn | 5 | вход |
| C15 | sticky: CDR lock loss latched | Warn | 3 | вход (sticky) |
| C16a | час есть, FREQ_KHZ = 0 | Degraded | 3 | вход |
| C16b | kHz дрейф >5% от базовой линии | Warn | 5 | вход + **format change** |
| C17 | TMDS ECC ошибки (live) | Degraded | 6 | вход |
| C20 | RX PLL не в локе | Degraded | 3 | PLL |
| C21 | LVDS PLL не в локе | **Warn** (бит полевоненадёжен) | 3 | PLL |
| C22 | VCO calibration failed (cal fail и нет cal done) | Degraded | 3 | PLL |
| C23 | RX PLL lock на min/max VCO (intermittent) | Degraded | 3 | PLL |
| C24 | VCO current скачок >2 шага от базовой | Log | 3 | PLL |
| C30a | сигнал+hsync, VTIME = 0 | Degraded | 5 | видео |
| C30b | период кадра дрейф >10% | Warn | 5 | видео |
| C31 | H/V total сдвинулся >5 px (базовая линия valid) | Warn | 2 | видео + **format change** |
| C32 | pixel-clock FIFO stuck full/empty | Degraded | 10 | видео |
| C33 | LVDS TX AFIFO full/empty latched | Warn | 3 | видео |
| C34 | sticky: sync/mode loss latched | Warn | 3 | видео (sticky) |
| C40 | loss-latch при живом RX: **≥5 edge'ов/час** | Degraded (иначе Warn) | — (edge-учёт, окно 1 ч) | события |
| C41 | sticky: VIC change latched (edge 0→1, один раз) | Warn | 2 | события + **format change** |
| C42 | internal EDID shadow не valid | Warn | 3 | события |
| C50 | config invariants дрейф (2 цикла); **critical** (0x04/0x06/0xA0/0x5C/0x59) дрейф 2 цикла → **Recover** | Warn/Recover | 2 | конфигурация |
| C60 | LVDS lock-detect clock gate выкл (0x87:5 невалиден) | Warn | — | конфигурация |
| C61 | LVDS PLL в power-down | Warn | — | конфигурация |

Priority-порядок вывода: C01, C04, C10, C11, C20, C21, C22, C23, C13, C17,
C16, C30, C32, C31, C33, C40, C41, C50, C60, C61, C42, C12, C14, C15, C24,
C34 (`kFindingPriority`, `LontiumHealth.cpp:17`).

### 10.3. Вспомогательные гейты

- **`TimingPlausible(status)`** — защита от NACK-free битовых сбоев:
  active 320..8192 / 200..8192, totals ≤ 16384/4096 и > active, blanking
  вписывается в total (+16), pixel clock 1 МГц…600 МГц, fps 10…300.
  Гейт `clockStable`: тайминг, снятый на плывущем часе, **невалиден**.
- **`TimingMatchesSnapshot(status, snap)`** — два независимых decode-пути
  (status и health) обязаны сойтись: H/V totals точно, kHz в
  `max(4, 0.5%)` (раундинг frame-обновления счётчика; bit-flip отклоняет
  намного сильнее).
- **`SnapshotConsistencyIssue(snap)`** (C04): только невозможные комбинации —
  RX lock при невалидных kHz/totals. Chip ID — дело C01, инварианты — C50.
- **`ExpectedInvariants(snap, cfg)`** (C50): таблица ожидаемых значений всех
  записываемых init-регистров: фиксированные 0x60-значения (0xE2, 0xFF, 0x10,
  0x18, 0x66, 0x41/0x4C, 0x08, 0x80…), config-зависимые (0x59/0x5C/0x5F/0xA4/
  0xA1/0xA2 — из `LontiumConfig`), AVI-зависимые (0x07/0x52/0x53 — из живого
  0x80:0x71), 0x80 (0x2C маска 0x30, 0x06 маска 0x08, 0x8E 0x02, 0x05 по
  политике sync-polarity). Известные trip-риски таблицы — в аудите §2 (C).

### 10.4. Служебные методы монитора

- **`ResetAfterReinit(snap)`** — после любого recovery: streak'и сброшены,
  latch-трекеры обнулены, базовая линия пересеивается **только** если
  post-reinit снапшот valid+signal+lock+stable (иначе — прежняя: pre-lock
  снапшот не должен отравлять drift-чеки). История lock-loss edge'ов
  (1-часовое окно C40) **сохраняется** — flapping учитывается сквозь
  recovery-циклы.
- **`AcceptFormat(snap)`** — после format change: новый kHz/H/V/VTIME =
  новая базовая линия (VCO не трогается — recal после смены формата —
  именно то, что C24 должен залогировать).
- **`FormatChangePending` / `ConsumeFormatChange`** — C16b/C31/C41 ставят
  флаг, recoverer его потребляет (ColorConfig + AcceptFormat).

---

## 11. CLI (`lontium-config`)

### 11.1. Режимы

| Режим | Флаг | Действие | Exit codes |
|---|---|---|---|
| init | (дефолт) | reset-пульс 250 мс + полный `Init()` на каждый чип | 0 ok · 1 ошибка · 2 нет LVDS lock |
| info | `-i, --info` | измеренный видео-статус + link-биты (verified, settled) | 0 · 1 |
| check | `-c, --check` | one-shot health (65-рег verified + live resolution) | 0 healthy · 1 degraded · 2 unreachable |
| test | `--test quick\|deep` | self test (quick: ID/invariants/EDID; deep: +pattern, EQ sweep, PLL re-lock) | 0 pass · 1 fail · 2 unreachable |
| dump | `-d, --dump` | сырые health-регистра + decode + findings | 0 · 1 |
| recover | `-r, --recover` | резидентный монитор + auto-recovery | 0 · 1 |
| recover-once | `--recover-once` | один chip-side re-init (RxReset+LVDS) **без** HPD/EDID/reset | 0 lock · 1 |
| version | `--version` | версия + build stamp | 0 |

### 11.2. Опции

| Опция | Дефолт | Смысл |
|---|---|---|
| `--dev` | — (обязательна, повторяемая) | I2C-устройство на чип |
| `--reset-pin` | `154` | GPIO reset (0–999) |
| `--edid` | `1920x1080` | `1920x1080\|1024x768` |
| `--recover-window` | 10 | сек (S11: 30) |
| `--recover-max` | 3 | recovery/окно (S11: 10) |
| `--heartbeat` | `/var/run/lontium-recover.heartbeat` | heartbeat-файл |
| `--no-startup-reset` | off | `--recover`: пропустить startup reset+re-init (1.3.6) |
| `--mapping` | `vesa` | `vesa\|jeida` |
| `--color-depth` | `8` | `6\|8` |
| `--output` | `on` | `on\|off` |
| `--cp-mode` | `hdtv` | `sdtv\|sdpc\|hdtv\|hdpc` (при `--edid 1024x768` без флага → `sdpc`) |
| `--channel-width` | `dual` | `single\|dual` |
| `--sync` | `sync` | `de\|sync` |
| `--sync-polarity` | `keep` | `keep\|auto` |
| `--cd-swap` / `--rb-swap` | `off` | `on\|off` |

### 11.3. Особенности one-shot режимов

- **`--check`**: 65-рег verified snapshot + live resolution. Resolution
  читается до **3 попыток** (первая — settled ≤5 с/чип, чтобы двухчипный
  check укладывался в S11-таймаут; следующие — fast verified):
  plausible + snapshot-совпадение → «WxH»; plausible без совпадения →
  «(snapshot timing mismatch)»; иначе «unknown (failed/corrupt reads…)».
  Тот же цикл чтения live timing в `--test` использует общий хелпер
  `SampleSettledTiming` (в `App.cpp`); тексты и ветки отчёта сохранены.
  Состояния: UNREACHABLE (все 65 чтений провалились, i2c errno в детали),
  DEGRADED (partial fails / no RX lock / no LVDS lock / finding ≥ Degraded),
  OK.
- **`--test deep`**: pattern round-trip (с живым входом — верификация
  возврата источника; со срезанным входом — единственная проверка выходной
  цепи), EQ sweep (информационный), PLL re-lock. **При живом weston не
  запускать** (гасит панели).
- **`--recover-once`**: намеренно **без** reset GPIO и `RenegotiateHpd` —
  изолирует chip-side часть recovery (поле-эксперимент).

---

## 12. HAL и вспомогательные инструменты

### 12.1. `I2cDevice` (i2c-dev)

- `open("/dev/i2c-N", O_RDWR | O_CLOEXEC)` + ioctl `I2C_SLAVE(0x32)` —
  адрес чипа задаётся при открытии, дальше только `I2C_RDWR`.
- **Таймаут шины:** legacy ioctl `I2C_TIMEOUT` (`0x0702`, `int` мс) = **100 мс**
  на транзакцию. Ядро 6.1.115 платы принимает именно legacy-формат (структурный
  `i2c_timeout` ioctl доступен не во всех сборках); без таймаута вешающийся
  bus блокировал бы вызов вечно.
- **3 попытки** на транзакцию, пауза 2 мс между ними; все три —
  `std::system_error` (конфиг-пути) или провал чтения (tolerant-пути).
- **Запись** регистра: одно `i2c_msg` `[reg, val]`.
- **Чтение:** два сообщения в одном `I2C_RDWR` — `[reg]` (write) + repeated
  START + `[N байт]` (read); автоинкремент адреса внутри чипа.
- Все доступы идут через `statusBus()`/`configBus()`-обёртки, которые в
  Probe-режиме используют отдельный fd того же адаптера.

### 12.2. `GpioDevice` (sysfs)

- `echo N > /sys/class/gpio/export` (идемпотентно: уже экспортирован — ок),
  `direction`, `value` — короткие файлы sysfs, проверяется short write
  (`n != size` → исключение).
- `PulseLow(ms)`: low → sleep → high; единственный общий reset-импульс
  (GPIO 154), сбрасывает **оба** чипа.
- При исключении в середине инициализации пин возвращается в состояние
  unexport/high (не остаётся захвачен).

### 12.3. `Log` (`.scl` JSON Lines)

- `SclLog(level, logger, message)` → одна JSON-строка в **stderr**:
  `{"Logger":"Lontium.Device","Time":"YYYY-MM-DD HH:MM:SS.ffff",
  "Level":"INFO|WARN|…","Message":"… (JSON-экранировано)"}`.
- Процессный mutex; stderr S11 перенаправляет в `/var/log/lontium-recover.log`
  — **один** формат лога для S11, recoverer'а и one-shot утилиты.
- Иерархия логгеров: `Lontium.S11`, `Lontium.Device`,
  `Lontium.Recoverer`, `Lontium.App[.Init|.Info|.Check|.Dump|.RecoverOnce]`.
- Часы платы неточны (~2017) — `Time` недостоверен по абсолютной величине,
  но монотонен в пределах boot-сессии; watchdog сравнивает heartbeat
  `date +%s` той же платы, так что согласован.

### 12.4. `hdmi-switch` (fbdev)

Тонкая обёртка над `/sys/class/graphics/fb0/blank`:

| Команда | Запись | Эффект |
|---|---|---|
| `off` | `4` (FB_BLANK_POWERDOWN) | VOP гасит вывод, TMDS замолкает, **оба** LT8619C теряют lock |
| `on` | `0` (FB_BLANK_UNBLANK) | вывод возвращается, чипы пере-локируются |
| `status` | read | состояние blank (драйвер может не отчитывать — «unknown») |

DRM-путь на этой плате — тупик: rockchip-drm не экспортирует CRTCs,
поэтому стандартный fbdev-механизм — единственный верифицированный рычаг.
Композитор не участвует: `hdmi-switch` работает и при мёртвом weston.
Проверка short write при записи (`n != size` → исключение).

---

## 13. `weston-watchdog` (супервайзер дисплейного стека)

Отдельный процесс (`/opt/bin/weston-watchdog.sh`, старт — S99 или
`/opt/bin/start`), живёт **сквозь** рестарты weston (не в killall-списке
supervisor-цикла). Тик **15 с**; на каждом тике проверяются пять триггеров.
Первый сработавший определяет действие.

### 13.1. Константы

| Параметр | Значение | Смысл |
|---|---|---|
| `CHECK_SECS` | 15 | период тика |
| `MISSING_CHECKS` | 3 (45 с) | weston отсутствует N раз подряд |
| `APP_MISSING_CHECKS` | 10 (150 с) | app отсутствует при живом weston (холодный старт app до 150 с — легально) |
| `SIGNAL_SECS` | 60 | чипы без RX lock суммарно |
| `MAX_HOURS` | **0 = выкл.** | периодический рестарт weston намеренно отключён (04.12): плановый рестарт = 1–2,5 мин без картинки, для route-дисплея неприемлемо |
| `COOLDOWN_SECS` | 90 | тишина после любого действия |
| `HB_FILE` / `HB_STALE_SECS` | `/var/run/lontium-recover.heartbeat` / 90 с | свежесть heartbeat recoverer'а |
| `CHECK_TIMEOUT` | 25 с | жёсткий лимит на один `--check` (2 чипа × settle ≤5 с + запас); без него wedged recoverer с зажатым flock вешал бы и watchdog |
| `RECOVERER_MISSING_CHECKS` | 8 (120 с) | recoverer отсутствует N раз подряд (debounce выше 2-с restart gap'а S11) |
| `STATE_EVERY` | 20 тиков (5 мин) | полные STATE-строки |

### 13.2. Триггеры и действия (в порядке проверки)

| # | Триггер | Действие |
|---|---|---|
| 1 | weston не найден ×3; **или** app не найден ×10 при живом weston | **restart weston** = `kill weston`; supervisor-цикл `/opt/bin/start` поднимает стек за пару секунд (weston не жив — сразу `nohup /opt/bin/start`). Cooldown 90 с |
| 2 | при живом weston: `lontium-config --dev /dev/i2c-2 --dev /dev/i2c-4 --check` (в `timeout 25`) не даёт OK суммарно ≥ `SIGNAL_SECS` | **restart weston** (композитор перестал сканировать — GL-сбой после GPU-спайка). Детали по тексту вывода: `no RX lock`/`failed reads`/`UNREACHABLE` → считаются в streak; `no LVDS TX lock` (RX здоров) → **не трогать weston**, только WARN (C21 Warn-only, репары weston не лечат выходную ступень — эскалация за recoverer'ом); прочее DEGRADED при RX lock → только WARN |
| 3 | (выключен, `MAX_HOURS=0`) weston жив ≥ N часов | — |
| 4 | heartbeat recoverer'а старше 90 с (файл прочитывается дважды с паузой 1 с — recoverer trunc+rewrite каждые 500 мс), **или** файл unreadable/missing при живом recoverer старше 90 с | **kill recoverer only** (`pkill -f "lontium-config.*--recover"` + `rm -f` heartbeat): S11-supervisor поднимает его за ~2 с; weston и app не трогаются. Timeout'нувшийся `--check` (124/137/143) сюда **не** идёт — это «recoverer занят/вешается», его лечит именно этот триггер, а не рестарт weston |
| 5 | recoverer не найден ×8 (120 с) — умер, и S11-supervisor, который должен его поднять, тоже мёртв | **restart S11**: pkill старому supervisor-паттерну + recoverer, `rm -f` heartbeat, `"$S11_SCRIPT" start &` (скрипт сам поднимает init + supervised-цикл). Cooldown 90 с |

Каждый пропущенный чек пишется в лог (`WARN: … (n/N)`), и восстанавливающийся —
`OK: … back (after N)`; в утреннем разборе видно **когда** началась проблема.
Каждые 5 мин — `STATE:`-строка: uptime/load, pids+возраст weston/app, recoverer,
результат `--check`, возраст heartbeat.

Полевая деталь: `pgrep -f` (полная строка), **не** `pgrep -x` — ядро усекает
имя процесса до 15 символов, и `-x` навсегда ослепляет watchdog по app
(`Swop.MV.Backend.Service` → comm `Swop.MV.Backend`); 03.12 это давало
убийство стека каждые ~4 мин.

---

## 14. Известные особенности и статус проблем

Полный список — `!docs/LT8619C_project_audit.md` (1 Critical, 22 Important,
37 Minor; верификация — там же, §7; статус исправлений — §8; деплой 1.3.5 — §9;
инцидент 7-го включения и фикс 1.3.6 — §10). Ниже — выжимка.

### 14.1. Полевые особенности железа (не баги кода)

| # | Что | Где учтено |
|---|---|---|
| 1 | `0x60:0x4F` (pattern monitor) **всегда 0x00** на этой плате | `--test deep` не использует его для вердикта (investigation §4.3, parked) |
| 2 | `0x60:0x8B` бит7 не латчится: после записи 0x90 read-back 0x10 | C50-инвариант сверяет фактический read-back; записывается 0x90 |
| 3 | LVDS lock-бит `0x80:0x87.5` **полево ненадёжен** | C21 — Warn-only; watchdog на «no LVDS TX lock» weston не рестартит (§13.2 #2) |
| 4 | Часы платы ~2017 | таймстемпы в логах недостоверны по абсолютной величине; внутри boot-сессии монотонны |
| 5 | «locked, но мёртв»: все lock-биты up, инварианты чистые, панель чёрная | лечится только `CleanSourceRelock` (§7.5); chip-side re-init не лечит |
| 6 | `0x60:0x89` = 0x80 на этой плате (external REXT 2k) | C50 ждёт именно 0x80; для платы с внутренним REXT это был бы постоянный invariant-fail (board-specific) |

### 14.2. Ключевые находки аудита и их статус (по состоянию на 1.3.6-дерево)

| Находка | Статус |
|---|---|
| **Critical:** `GetStatusInfoSettled()` делал bank-flip + чтения **без** flock до 10 с → межпроцессный bank-interleave race с recoverer'ом → ложный invariant-fail → ложный `CleanSourceRelock` (оба экрана гаснут при здоровом boot) | **Исправлено** (в 1.3.6-дереве): settle держит `DeviceLock` на всё время (`LontiumDevice.cpp:165-183`), вложенные чтения — через depth-counter |
| `flock` без acquisition timeout + тихое продолжение без lock | **Исправлено:** bounded acquisition 5 с (`LOCK_NB`-поллинг), `O_NOFOLLOW`, все ошибки — в лог; по таймауту — предупреждение и продолжение без lock (§6.1) |
| `SweepEq`: на flat score не восстанавливало исходный lane-индекс, логировало неверное значение, игнорировало вердикт финального `LockDetect` | **Исправлено:** исходное значение читается до sweep, восстанавливается на flat, вердикт учтён (`-1` при no-lock) |
| C31 без signal/lock/stable-гейта → ложный format change при отключённом входе; `seedBaseline`/`AcceptFormat` гейтились только `rxLocked` → «locked, но мёртв» отравлял baseline | **Исправлено:** `baselineValid = readsValid && signalPresent && rxLocked && clockStable` для seed/ResetAfterReinit/AcceptFormat; C31 гейтится |
| Heartbeat писался **после** всех действий → mid-recovery recoverer выглядел hung → false-kill | **Исправлено:** до round, перед каждой per-chip операцией, внутри `PulseResetAndReinitAll` и `CleanSourceRelock` (§7.2/§7.3) |
| Stall/loss-latch пути выбрасывали bool-вердикт и ставили `recoverFails=0` → no-lock re-init не сдвигал лестницу | **Исправлено:** везде через `RecoverFailsAfterReinit` (§7.2 п. 6/7) |
| Loss-latch edge потреблялся безусловно, даже при полном recovery window → genuine edge терялся навсегда | **Исправлено:** при полном окне edge сохраняется до истечения окна |
| Unreachable-reset не проверял `HardResetGapSec` (30 с) → риск reset-шторма | **Исправлено:** проверяет и обновляет |
| `_devPaths`/`_devices` расходились при пропуске упавшего устройства → логи/heartbeat называли неверный чип | **Исправлено:** `OpenDevices(..., openedPaths)` синхронизирует |
| S11 15-с бокс vs 2×10-с settle = каждая попытка `--check` умирала на SIGTERM | **Исправлено:** settle в `--check` 5 с/чип, `CHECK_TIMEOUT=25` в S11 и watchdog |
| `--test deep` live-timing: одно чтение + жёсткий FAIL (дока обещала 3 попытки) | **Исправлено:** 3 попытки (settle + 2 verified), WARN на транзиентном mismatch |
| `WorkInfo`/`WorkDump`/`WorkTest` без per-device try/catch → одно недоступное устройство рвало обработку остальных | **Исправлено** |
| L1: лог без таймстемпов/JSON (plain `Info:`/`Warning:`) | **Исправлено:** `.scl` JSON Lines во всех компонентах, включая S11 (§12.3) |
| S11: D-state init, `exit $?` при lock-timeout, pkill substring, путь к `hdmi-switch`, unquoted переменные | **Исправлено** (§8.5 аудита) |
| CMake: `if(TRUE)` + компилятор после `project()` (host-сборка упирала в aarch64) | **Исправлено:** только `-DCMAKE_TOOLCHAIN_FILE` |
| `Probe-drm.cpp` мёртвый груз | **Удалён** |

### 14.3. Осознанно оставлено (Minor / требует платы)

- `ExpectedInvariants` считается 2×; compile-time полноты `kFindingPriority` нет;
  C15/C40 частично избыточны; C40 намеренно **без** debounce (latch — редкое
  событие, debounce терял бы их).
- `awaitingHeal` не чистится при heal-failed; заморозка stall-counter при
  одновременном Degraded; транзиентность soft-relock.
- `WaitFor` `timeoutMs` — нижняя граница при NACK-поллах (реальная частота
  полла ~2–3/с, не 10/с); `intervalMs <= 0` — busy-spin.
- `--info`/`--recover-once` открывают `ProbeMode::Full`, `--check/--test/--dump`
  — `Probe` (несогласованность намеренная: one-shot диагностике нужен
  полный доступ).
- S11: `profile.d`-скрипт с `exit` теоретически может оборвать start;
  stop-паттерны якорные, но полная проверка на плате не делалась.
- Не проверялось вживью: D-state ветка `wait_for_init`, watchdog trigger 5,
  `--test deep` 3-попытный WARN, boot со всей новой связкой S11/watchdog.

### 14.4. Инциденты

- **«Мёртвый экран»** (loss/re-lock → «locked, но мёртв»): лечение —
  `CleanSourceRelock`; автоматизация — §7.2 п. 7. Подробности:
  `!docs/LT8619C_dead_screen_investigation.md`.
- **7-е включение питания** (i2c-2 чёрный): избыточный startup reset/re-init
  конструктора recoverer'а + invariant-гейт эскалации. Фикс 1.3.6:
  `--no-startup-reset` + безусловный `CleanSourceRelock` на loss-latch edge
  при залокалленном линке + защита от само-триггера (§7.4/§7.5).
  **На 1.3.6-дерево не задеплоено** — деплой и reboot только явным запросом.

---

## 15. «Где что» — справочник

| Нужно | Где |
|---|---|
| Версия | `Include/Version.h`; `lontium-config --version` |
| I2C-адрес чипа, banks | `Include/Lt8619c.h` (`BankSel` = 0xFF) |
| Все именованные регистры | `Include/Lt8619c.h` (0x60: 0x00…0xC0; 0x80: 0x05…0x91) |
| HPD on/off | `LontiumDevice::SetHPD` (0x80:0x06 бит3) |
| Полный init одного чипа | `LontiumDevice::Init` (LontiumDevice.cpp:1181) |
| HPD/EDID re-negotiation | `LontiumDevice::RenegotiateHpd` (:1158) |
| Rx-сброс (6 ступеней) | `LontiumDevice::RxReset` (:748) |
| LVDS-конфигурация | `LontiumDevice::LvdsInit` / `LvdsInitTolerant` (:880) |
| LVDS lock-детект (3×1 с) | `LontiumDevice::LockDetect` (:825) |
| Быстрый RX re-lock | `LontiumDevice::SoftRelock` (:853) |
| EDID запись/чтение | `SetEDID` (:1084) / `ReadEdidShadow` (:646) |
| EDID-блобы | `App.cpp` `edidMap` (:33) |
| Health-набор 65 регистров | `LontiumDevice.cpp:314-383` |
| 26 проверок C01–C61 | `Source/LontiumHealth.cpp` (`Evaluate`, `kFindingPriority` :17) |
| Базовая линия / format change | `LontiumHealth.cpp` (`seedBaseline` ~:305, `AcceptFormat` ~:900) |
| Plausibility-гейты | `TimingPlausible` / `TimingMatchesSnapshot` (LontiumHealth) |
| Главный цикл 500 мс | `LontiumRecoverer::Run` (LontiumRecoverer.cpp) |
| Tiered-снапшоты | `LontiumRecoverer` (Fast/Medium/Slow, §7.1) |
| Общий hard reset | `LontiumRecoverer::PulseResetAndReinitAll` (:829) |
| Чистый source re-lock | `LontiumRecoverer::CleanSourceRelock` (:898) |
| Rate-limit/лестницы | `LontiumRecoverer.h` (константы), per-chip state |
| `DecideLossEdgeAction` / `DecideDegradedAction` | `LontiumRecoverer.cpp` (чистые функции, тестятся) |
| Хвост video-path | `LontiumDevice::CompleteVideoPath` (LontiumDevice.cpp:1169) |
| Чтение health-снимка | `LontiumDevice::ReadHealthRegisters` (LontiumDevice.cpp:497) |
| CLI-парсинг, режимы | `Source/App.cpp` (`Run`, `WorkInit` :234, `WorkCheck`, `WorkTest`…) |
| Settle-поллинг (locked) | `LontiumDevice::GetStatusInfoSettled` (:165) |
| Per-chip flock | `LontiumDevice.cpp:60-147` (`DeviceLock`, cap 5 с) |
| I2C-доступ | `Source/I2cDevice.cpp` (timeout 100 мс, 3 попытки) |
| GPIO reset | `Source/GpioDevice.cpp` |
| Логгер | `Source/Log.cpp` / `Include/Log.h` |
| Срез HDMI | `Tools/hdmi-switch.cpp` |
| Boot-скрипт | `Scripts/S11lontium-config` |
| Watchdog | `Scripts/weston-watchdog.sh` (+ `S99weston-watchdog`) |
| Тесты | `Tests/test_{log,health_engine,device_wait,recoverer,app_parse}.cpp` |
| Полевые записи | `!docs/LT8619C_dead_screen_investigation.md`, `!docs/LT8619C_project_audit.md`, `!docs/LT8619C_Register_List_Preliminary.md` |

---

## 16. Сравнение с проектом коллеги (`HdmiLvdsSplitter`)

| Аспект | Коллега (firmware MCU) | cppLontium (userspace) |
|---|---|---|
| Платформа | MCU + UART-консоль | RK3568 Linux, CLI + `.scl`-лог |
| Чипы | 2× LT8619C, адрес 0x32 (0x64 8-бит) | 2× LT8619C, адрес 0x32 |
| **Топология** | **та же, что у нас**: TMDS на оба чипа (резистивный делитель), DDC+HPD источника — только к «мастеру» (chip1) | TMDS на оба чипа, DDC+HPD — только к i2c-4 (§4) |
| I2C-протокол записи | одна транзакция `[reg, val]` (pending-режим HAL) | одна транзакция `[reg, val]` |
| EDID | flash MCU (чип-локальный) + YMODEM-смена | **в чипе** (shadow ROM 0x80:0x90–0xFE), blob'ы в бинарнике |
| Триггер восстановления | TMDS-фронт **только у chip1** → 10-с «ворота» (оба) → **безусловный** RxReset+configLVDS обоих | **per-chip**: TMDS-фронт + 26 health-проверок, лестницы; общих «ворот» нет (§4.2 п. 3) |
| HPD/EDID handshake | HPD/EDID пишутся **ровно 2 раза за жизнь чипа** (boot), в работе не трогаются | симметричен в коде, **асимметричен физически**; в работе трогаются (`RenegotiateHpd`, `CleanSourceRelock`) |
| Срез HDMI | невозможен (MCU ниже источника по шине) | fbdev `blank` (`hdmi-switch`) — **мы и есть источник** |
| Source re-lock | — (лечение только chip-side, на TMDS-фронте) | `CleanSourceRelock` (fbdev + общий reset + re-init всех) |
| Watchdog | — | отдельный процесс на 15-с тике, 5 триггеров, heartbeat |
| Межпроцессная сериализация | — (один поток) | per-chip `flock` на `/tmp/lontium-<dev>-32.lock` (банк — общее состояние чипа) |
| Health-набор | — (только 4 флага стабилизации) | 65 регистров, tiered-полл (23 чтения/цикл в steady state) |
| Верификация чтения | — (NACK не обрабатывается → freeze) | 2-of-3 (majority) для нагруженной шины |

Ключевое совпадение (уточнено по обновлённому `ANALYSIS.md` коллеги, §16.2):
**топология плат идентична** — один источник, TMDS на оба чипа, DDC+HPD только у
мастера, две живые панели. Разница — чисто в поведении firmware: коллега
лечит линк **только** TMDS-фронтом (безусловный chip-side re-init, в стационаре
чипы не трогаются вообще, HPD/EDID не касаются после boot), мы — health-машиной
с эскалацией до source-действий. Детальное сравнение алгоритмов и регистров —
в §16.1 ниже.

### 16.1. Расхождения алгоритмов и регистров (разбор 2026-12-23)

Сверено по `HdmiLvdsSplitter/src/main.c`, `src/lt8619c.c` и дереву cppLontium.
Tasks 1–5 плана `!docs/plans/2026-12-23-algorithm-alignment.md` реализованы;
Task 6 (A/B TX-блока коллеги) опционален и не выполнялся.

| Аспект | Коллега (`HdmiLvdsSplitter`) | cppLontium сейчас | Статус |
|---|---|---|---|
| Гейт стабилизации | `0x44.3` и `0x13.0` — **две отдельные I2C-транзакции** (`0xFF←0x80` + чтение) в одной итерации; возврат `true` на **первой** итерации, где все 4 флага истинны; 200×50 мс ≈ 10 с; N последовательных сэмплов **нет** | `StableGate`: `0x44.3` + `0x13.0` в одном опросе (две транзакции), `StableConsec = 4`, `StablePollMs = 100`, `StableGateMs = 10 с`, NACK сбрасывает серию; затем `TxFixSettleMs = 300` до первого TX-блока (§6.9) | выровнено + усилено (Task 2) |
| Реакция после гейта | безусловно (даже FAILED): `delay(300)` → `RxReset(chip1)` → `RxReset(chip2)` → `configLVDS(chip1)` → `configLVDS(chip2)` | `LvdsInitTolerant(failure, rebuildOnGateFail)`: провал TMDS-часа — всегда abort; провал гейта при `true` — warning и TX-конфигурация; `Recover(bool)` (default `false`), `RebuildVideoPath(failure)` (всегда `true`), 2-фазный `PulseResetAndReinitAll` (§6.15, §7.4) | реализовано (Tasks 3–4) |
| Кик PLL | только `0x0E=0xFD` → 50 мс → `0x0E=0xFF`; `0x09`/`0x0A` не пишутся | `KickPllsCore`/`KickPlls`: только `0x0E=0xFD` → 50 мс → `0x0E=0xFF`; `0x09`/`0x0A` не пишутся, тест в `Tests/test_device_sequences.cpp` | выровнено (Task 1) |
| `RxReset` stage 1 | `0x0E=0xBF`, `0x09=0xFD`; далее `0xFF/0xFF`, `0xC7/0x0F`, `0xFF`, `0x8F`, `0xFF` (паузы 5/10/10/10/50 мс) | **то же самое** (совпадает; §6.5) | не менялось (ошибочный пункт «вместо `0xFE`/`0xF7`» убран) |
| `LvdsSoftReset` | RMW `0x0E &= ~0x02` → 50 мс → `|= 0x02`; RMW `0x0D &= ~0x04` → 50 мс → `|= 0x04` | `0x06=0x7F`, `0x0E=0xFE`, `0x0D=0xFB`, 5 мс, затем `0xFF`; сбрасывает ClkGen и LvdsTx, LVDS PLL жив (§6.10) | не менялось (отличие зафиксировано) |
| Лестница source-действий | HPD/EDID только на boot, в работе не трогаются | degradation: `ReNegotiateAfter=5` → `RecoverLink` (HPD/EDID); stall: 0–1 `Recover`, 2 `RecoverLink`, 3+ `HardReset`, cap 3 (§7.2) | выровнено с усилением (Task 5) |
| Порядок общей пересборки | все `RxReset`, потом все `configLVDS`; source-handshake в работе отсутствует | `PulseResetAndReinitAll`: фаза 1 — `RenegotiateHpd` на всех чипах, фаза 2 — `RebuildVideoPath` на всех чипах (§7.4) | реализовано (Task 4) |
| TX-блок `configLVDS` | `0x06=0xE7`, `0x59=0x60` (DE-режим), `0xA0=0x58` одностадийно (`0x18` закомментирован), `0xA8: 0x07→0x00`, финал `0x04=0xE7` | `0x06=0xE6`, `0x59` из `LontiumConfig` (дефолт `0x40`, VESA/sync), `0xA0: 0x58→0x18`, `0x04=0xF2` | не переносилось; Task 6 (A/B `--tx-ref`) опционален и не выполнялся |

---

## 17. Пошаговая трасса исполнения

Исполнители (теги):
`[S11]` — boot-скрипт; `[WD]` — weston-watchdog; `[PROC]` — процесс
`lontium-config`; `[GPIO]` — sysfs GPIO; `[RST]` — общий reset-пин 154
(оба чипа); `[FB]` — fbdev blank (HDMI-источник); `[I2C2]` — чип на
`/dev/i2c-2` (**ведомый**); `[I2C4]` — чип на `/dev/i2c-4` (**ведущий**).
Все регистровые адреса — с учётом банка, выбранного в предыдущей строке.

### 17.1. Холодный старт: от power-on до горящих панелей

```
[S11]  rm -f /var/run/lontium-recover.heartbeat
[S11]  timeout 5 hdmi-switch off
[FB]   /sys/class/graphics/fb0/blank = 4
       → TMDS замолк; оба чипа без входа (чистая стартовая точка)
[S11]  lontium-config --dev /dev/i2c-4 --dev /dev/i2c-2 \
             [--edid 1024x768 --cp-mode sdtv --channel-width single] &
       (CELL-71: без доп. флагов — 1920x1080 / hdtv / dual)
[PROC] WorkInit:
[GPIO] export 154; direction=OUT; value=1        (чипы вне сброса)
[RST]  value=0 → 250 мс → value=1
       → ОБА чипа сброшены одновременно

[S11]  timeout 5 hdmi-switch on  (сразу после spawn init/recoverer)
[FB]   /sys/class/graphics/fb0/blank = 0 → источник возвращается

── Чип i2c-4 (ведущий, ПЕРВЫМ) — LontiumDevice::Init ──────────────────
[I2C4] CheckChipId → RenegotiateHpd:
       HPD off 300мс → EDID 256 Б (5×63 Б) → HPD on → 500мс
       → ждём ≤15с (RxLock || TMDS)
       HPD/DDC подключены только к ведущему: источник перезапускается
       и перечитывает EDID именно у него; оба чипа видят новый TMDS
[I2C4] RxReset (6 stages, 5/10/10/10/50 мс)
[I2C4] LvdsInit:
       0x2C |= 0x30; 0x08 &= ~0x80; SysClk/RefRes; TxClockGates
       → ждём ≤10с 0x80:0x43.7 (TMDS clk)
       → StableGate: 4 опроса подряд по 100 мс, в каждом
         0x80:0x44.3 && 0x80:0x13.0, бюджет ≤10с
       → 300 мс settle → TX-блок (0x59, 0x5F, 0x8B, 0x4C/4D, 0x04,
         0xA0×2, 0xA4, 0xA8, 0xB0..0xC0, 0xA1/0xA2, 0x5C)
[I2C4] LockDetect: KickPlls (0x0E←0xFD → 50мс → 0x0E←0xFF);
       3×(ждём ≤1с: 0x80:0x87.5) → LVDS PLL lock
[I2C4] LvdsSoftReset → AdjustSyncPolarity → ColorConfig →
       ClearEventLatches

── Чип i2c-2 (ведомый, ВТОРЫМ) — та же последовательность ────────────
[I2C2] CheckChipId → RenegotiateHpd (EDID/HPD только локально, на
       источник не влияет) → RxReset → LvdsInit (тот же ClkDetWait /
       StableGate / 300мс settle, но источник уже стабилен) →
       LockDetect → LvdsSoftReset → AdjustSyncPolarity → ColorConfig →
       ClearEventLatches

[PROC] exit 0 (оба залокаллились)
[S11]  backlight-1/bl_power=0 (и backlight-2, если есть)
[S11]  gpioset gpiochip0 21=1        (CELL-71; CELL-64: gpiochip4)
[S11]  wait_for_lock: пока оба --check ≠ OK, ≤90 с, шаг 2 с:
[S11]    timeout 25 lontium-config --dev /dev/i2c-4 --dev /dev/i2c-2 --check
       (typical: «both chips locked after 3 s» — boot продолжается)
[boot] остальной стек (weston, app) стартует против залокалленных чипов
```

### 17.2. Recoverer: старт и steady state

```
[S11]  (supervisor-цикл) wait_for_init: init завершился
[S11]  lontium-config --dev /dev/i2c-4 --dev /dev/i2c-2 … --recover \
             --no-startup-reset --recover-window 30 --recover-max 10 &
[PROC] LontiumRecoverer:
[PROC]   OpenDevices(probe): i2c-4 ✓, i2c-2 ✓ (отдельные fd)
[PROC]   per-chip state «в прошлом»: first recoverMax попыток легальны
[PROC]   --no-startup-reset → НЕТ reset-импульса, НЕТ re-init
       (S11 это уже сделал; 1.3.6 — убран избыточный цикл, §14.4)
[PROC]   SIGINT/SIGTERM → атомарный флаг

── цикл 500 мс (steady state) ─────────────────────────────────────────
[PROC]  heartbeat: /var/run/lontium-recover.heartbeat ← "epoch ok ok"
[PROC]   (каждый цикл, ПЕРЕД любыми блокирующими операциями)
[I2C4]  Fast-tier (20 рег., single read):
       0x60: 0x00-02, 0x10-0x12, 0x1C-0x23
       0x80: 0x43, 0x44, 0x45, 0x46, 0x87, 0x91, …
[I2C4]  Evaluate → healthy → ничего (streak-счётчики нули)
[I2C2]  то же
[PROC]  каждые 10 циклов (5 с): + Medium (0x40,0x41,0x42,0x44,0x58, 2-of-3)
[PROC]  каждые 20 циклов (10 с): + Slow (40 рег. invariants, 2-of-3)
[PROC]  sleep 500 мс
```

### 17.3. Неисправный сценарий: i2c-2 «locked, но мёртв»

Панель #2 чёрная; в логах: TMDS ✓, RX lock ✓, LVDS lock ✓, инварианты
чистые, а sticky loss-latch 0x40/0x42/0x44 свежий 0→1.

```
[I2C2]  Fast-tier: 0x40 0→1 (свежий edge); 0x87.4/0x87.5 = 1 (лок стоит)
[PROC]  DecideLossEdgeAction(latch=0x.., fresh, !rateLimited,
                             linkLocked=true) → CleanSourceRelock
       («chip-side soft re-init это НЕ лечит — инцидент §14.4;
        invariant-гейт больше не требуется»)

[PROC]  heartbeat refresh
[FB]    /sys/class/graphics/fb0/blank = 4      (source off)
[PROC]  2 с
[FB]    /sys/class/graphics/fb0/blank = 0      (source on)
[PROC]  2 с
[PROC]  PulseResetAndReinitAll:
[PROC]    heartbeat refresh
[RST]    GPIO 154: low 250 мс → high            (ОБА чипа)
       ФАЗА 1 (handshake, все чипы, порядок --dev: i2c-4, затем i2c-2):
[PROC]    heartbeat refresh
[I2C4]   RenegotiateHpd: 0x06&=~0x08 → 300мс → EDID(5×63Б) → 0x06|=0x08
         → 500мс → ждём ≤15с lock/TMDS
[I2C2]   RenegotiateHpd (аналогично)
       ФАЗА 2 (video-path, все чипы):
[PROC]    heartbeat refresh
[I2C4]   RebuildVideoPath: RxReset → LvdsInit (0x2C|=0x30 … 0x5C;
         при провале гейта — warning и TX всё равно) → LockDetect
         → LvdsSoftReset → AdjustSyncPolarity → ColorConfig
         → ClearEventLatches
[PROC]    lastAttemptWasReneg; lastHardReset=now
[PROC]    lastRecoverAttempt=now ДЛЯ ОБОИХ чипов (защита от
         само-триггера: общий импульс ударил по всем — gap 5 с)
[PROC]    VerifyAfterReinit(i2c-4): verified-снапшот (2-of-3) →
         re-seed монитора → сверка invariants + EDID shadow
         (mismatch → одна перезапись EDID, без рекурсии)
[I2C2]   RebuildVideoPath + VerifyAfterReinit (аналогично)
[PROC]    lastHardReset=now; lastRecoverAttempt=now (оба)
[PROC]  ФИНАЛЬНО: ClearEventLatches на ВСЕХ чипах:
[I2C2]   0x60: 0x38←0x39←0x3A←0x3C←0x00
[I2C4]   0x60: 0x38←0x39←0x3A←0x3C←0x00
       (per-chip HPD-цикл шага выше мог заново залокировать
        соседа и поставить loss-latch ПОСЛЕ его собственной очистки)

[PROC]  следующий цикл:
[I2C2]  Fast-tier: 0x40=0, 0x87.5=1 → healthy
       → обе панели горят
```

### 17.4. Сценарий watchdog: recoverer повис

```
[PROC]  (recoverer жив, но вешающийся: занят в блокирующем I2C-вызове,
       heartbeat не обновляется)
[WD]    тик: heartbeat age = 91 с > HB_STALE_SECS=90
[WD]    (файл перечитан дважды с паузой 1 с — не артефакт trunc/rewrite)
[WD]    ACTION: restart recoverer → pkill -f "lontium-config.*--recover"
[WD]    rm -f /var/run/lontium-recover.heartbeat
       (новый инстанс не судят по старому timestamp)
[S11]   supervisor-цикл: recoverer мёртв → 2 с → старт нового
[PROC]  новый recoverer: --no-startup-reset → без лишнего reset;
       steady state (§17.2)
       (weston и app при этом не трогались)
```

### 17.5. Что **не** происходит (намеренные разделения ролей)

- Watchdog **никогда** не трогает чипы напрямую: его действия —
  kill/restart процессов (weston, recoverer, S11). Вся chip-side
  эскалация — за recoverer'ом.
- Recoverer **никогда** не делает source-циклов «на всякий случай»:
  `CleanSourceRelock` — только по loss-latch edge при залокалленном
  линке; `PulseResetAndReinitAll` — только по unreachable/stall/
  chronic-эскалации.
- Init S11 и recoverer не дублируют reset: `--no-startup-reset`
  (1.3.6) — каждый reset-импульс в жизни системы намерен.
- `--check` (S11, watchdog) не лечит: только читает (verified) и
  отдаёт exit code; лечит — только recoverer.
