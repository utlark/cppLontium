# LT8619C / cppLontium — полный аудит проекта

Дата: 2026-12-22. Метод: скил code-review (две оси — **качество кода** + **алгоритмы/соответствие-вводным**), параллельные sub-agents по подсистемам + SSH-проверки на плате. Всё найденное фиксируется здесь для разбора.

## Охват
- **Код:** `Source/*.cpp`, `Include/*.h`, `Tools/*.cpp`, `Scripts/*`, `Tests/*`
- **Алгоритмы:** wait/эскалация/health/invariants/monitor/boot
- **Вводные/доки:** `LT8619C_dead_screen_investigation.md`, `LT8619C_wait_alignment_plan.md`, даташит `LT8619C_DataSheet_R1.2.pdf`, код коллеги (`HdmiLvdsSplitter`)

## Легенда серьёзности
- **Critical** — ломает функцию / может увести систему (мёртвый экран, вешание, ложное срабатывание, потеря данных)
- **Important** — реальный дефект, но есть обход / срабатывает нечасто
- **Minor** — стиль / code-smell / потенциальная неуязвимость

## Формат находки
`[Critical|Important|Minor]` `файл:строка` — что не так — почему/доказательство — фикс или «проверить на плате».

---

## 1. Device driver (LontiumDevice / I2c / Gpio / Lt8619c)

> Примечание по кросс-чеку: `LT8619C_DataSheet_R1.2.pdf` **без** register map (это hardware-даташит). Валидация шла по `LT8619C_Register_List_Preliminary.pdf` в той же папке — документу, на который сама `Lt8619c.h:7` ссылается.

### (A) CODE BUGS
- **[Important]** `Source/LontiumDevice.cpp:137-151` — `GetStatusInfoSettled()` гоняет settle `WaitFor` (bank select + 0x44/0x13 чтения, строки 143-148) **без** `DeviceLock`, который берут все остальные bank-scoped методы (обоснование на строках 34-41). Конкурентный one-shot процесс может interleave-нуть свой bank select посреди settle: условие оценивается в **неверном** bank-пространстве — ложный полный 10-с timeout или ложный «stable» pass. Фикс: взять `DeviceLock lock(_lockPath)` на верху (вложенный `GetStatusInfo` затем recurse через depth counter).
- **[Important]** `Source/LontiumDevice.cpp:60-82` (DeviceLock) — (1) `flock(LOCK_EX)` (строка 71) блокирует **без acquisition timeout**; `Init()` держит чип до ~50 с worst case (15 с HPD + 3×10 с LvdsInit + 3 с LockDetect), так что cross-process `--check` стаит в `flock` столько. (2) Если `open()` упало (строка 68) или `flock` упало с non-EINTR (строка 73), код **тихо продолжается без lock** (`st.fd = -1`) — пере-включает ровно тот bank-interleave race, для которого lock и существует. Минимум — залогировать.
- **[Minor]** `Source/LontiumDevice.cpp:109-119` + `Source/I2cDevice.cpp:25` — lock-файл с предсказуемым именем в world-writable `/tmp`, открыт `O_CREAT` без `O_EXCL`: pre-planted symlink сдвигает flock на неверный файл (сериализация потеряна). Низкая серьёзность на root-only плате. `I2cDevice` fd **без** `O_CLOEXEC` (lock fd на строке 68 — с ним) — fork'нутые children наследуют bound i2c-dev fd.
- **[Minor]** `Source/LontiumDevice.cpp:771-791` (WaitFor) — не может крутиться вечно (deadline от `steady_clock`, проверяется после каждого полла; один вызов `isReady()` даже при `timeoutMs <= 0`). NACK → catch → полл до cap: верно. Но `timeoutMs` — **нижняя граница**: на NACK'ящемся bus каждый полл стоит ~0.3-0.6 с (3 попытки × 100 мс/op), так что итого ≈ cap + один финальный полл, и эффективная частота полла ~2-3/с, а не номинальные 10/с. `intervalMs <= 0` busy-spin (всё ещё bounded).
- **[Minor]** `Source/LontiumDevice.cpp:871-894, 1174-1193` — `LvdsInitTolerant`/`RecoverLink` failure пути возвращают с bank, оставленным на 0x80, несогласованно с «оставить чип на дефолтном bank» контрактом status/health/EDID путей. Сегодня безвредно (каждый accessor сначала select'ит свой bank), но latent-ловушка.
- **[Minor]** `Source/GpioDevice.cpp:11-16` — если `SetDirection`/`SetValue` бросит mid-construction, деструктор **никогда не выполняется** и pin остаётся exported (нет RAII-гварда).
- **Чистые оси:** NACK/exception-обработка во всех `Tolerant*` обёртках, `SetEDID` 0x8E restore-on-failure (1067-1081) и `ReadEdidShadow` 0x8E+bank restore (690-694) — sound. Без fd-утечек (I2cDevice.cpp:54-75; LontiumDevice.cpp:91-98; flock auto-release при смерти процесса). Без deadlock/lock-ordering: один lock-класс на чип, per-path depth counter под одним mutex, без cross-chip вложенности. Без UB в аудированных файлах.

### (B) ALGORITHM
- **[Important]** `Source/LontiumDevice.cpp:752-769, 793-814` (KickPlls/LockDetect) — `KickPlls` пишет `PllSoftReset=0xFC`, сбрасывая **RX PLL, все три PI, audio PLL и LVDS PLL** — а не «the LVDS PLL», как заявляет дока (§5.6) и `LontiumDevice.h:244-250/276-281`. Каждый из ≤4 kicks за 3-с бюджет принудительно заставляет полный RX re-acquisition **до** того, как LVDS PLL вообще попытается lock; marginal input может сжечь весь бюджет на re-converge RX. Поведение совпадает с «fresh lock attempt» намерением и field-верификацией, так что: **править доку** и **проверить на плате**, что per-kick RX-PLL reset не starves медленных re-lock — vendor U5 reference (строки 999-1002) использует более мягкий kick (`0x0E=0xFD/0xFF; 0x0A=0x3F/0x7F`, только LVDS-PLL-lock-detect).
- **[Minor]** `Source/LontiumDevice.cpp:816-833` (SoftRelock) — ждёт только RX lock бит; RxReset не трогает LVDS PLL, так что «RX lock вернулся» — необходимое, но не достаточное для output-восстановления; «locked but dead» чип может вернуть true. Вызывающий задокументирован проверять invariants после; naming/expectation hazard, не sequence-баг.
- **[Minor]** `Source/LontiumDevice.cpp:979-994` (LvdsSoftReset) vs `Include/LontiumDevice.h:330-338` — код пишет `PllSoftReset=0xFE` (LVDS PLL **остаётся** вне reset) и `TxSoftReset=0xFB` (LVDS TX контроллер **остаётся** вне reset); сбрасывает только TX clock generator (0x0E bit0) и BT TX/afifo, плюс gate'ит LVDS TX clock (0x06=0x7F). Хедер заявляет, что «сбрасывает LVDS PLL и LVDS TX контроллер» — **обратное** коду. Мягкое действие выглядит намеренным (re-derive TX clock без возмущения lock-битов); править доку, или править код, если намерен полный reset — **проверить на плате**.
- **Чисто:** порядок `LvdsInitTolerant` sound и совпадает с vendor reference где сопоставимо (0x2C|=0x30, 0x80=0x08, 0x8B=0x90, two-stage 0xA0); edge-cases обработаны: silent chip → чистый false ≤30 с, транзиентный NACK → tolerated, settling гейтится ClkStable-ожиданием до PLL-конфига. `GetStatusInfoSettled` settle-условие без `ClkDet` безопасно: 0x44.3 подразумевает CLK_DET при дефолтном 0x2C (2'b10) и driver 2'b11 (register list подтверждает оба = CLK_DET & ~FREQ_CHG). `RxReset` 6-stage последовательность внутренне согласована (PLL→PI→HDMI-RX→CDR release порядок).

### (C) CONSISTENCY
- **[Чисто] `Include/Lt8619c.h` vs register list** — ~50 регистров spot-check (chip ID 0x16/0x04/0xB0; 0x04/06/07; 0x09/0A/0D/0E; 0x10-0x23; 0x38-0x3C; 0x40-0x44/0x4F; 0x52/0x53/0x58/0x59/0x5C/0x5F; 0x80/0x89/0x8B/0x91/0x92/0x96; 0xA0-A4/A8; 0xB0-BF/BA/C0; bank 0x80: 0x05/06/08/13/17/2C/43-46/71/7F/80/81/87/8E-91/2D-2F): **все адреса, бит-позиции и дефолты совпадают**. Таблица в приложении доки и invariant-значения (0xE2/0xFF/0x40/0x4C/0x66/0x18…) согласованы с код-финальными-state записями.
- **[Minor] Устаревшие документы** — `LontiumDevice.h:317-318, 324, 415-416, 429-430, 469` всё ещё говорят «5 с» для LvdsInit ожиданий (caps теперь 10 с); `:278-281` описывают `LockDetect` как «four polls, 100 ms apart» (реализация: 3×1 с sub-windows). `LontiumHealth.cpp:72` «bit7 not latched: read-back 0xE2, not 0xF2» — неверно объяснено: 0xE2 получается от `LvdsSoftReset` переписывания 0x04 **без** HDCP бита (LontiumDevice.cpp:993); истинный bit7 latch-сбой дал бы 0x62.
- **[Minor] `Include/Lt8619c.h:98`** — `LvdsOutput` bit7 «VESA/JEIDA» gloss интерпретативен; register list определяет только два bit-order encoding.

## 2. Health engine (LontiumHealth / StatusInfo / HealthSnapshot)

### (A) CODE BUGS
- **[Important]** `LontiumHealth.cpp:665-683` (C31) — нет гейта signal/lock/stable. Все остальные drift-чеки гейтятся (`signalPresent` 504/631), а C31 сравнивает сырые H/V totals с базовой линией **безусловно**. При отключённом входе totals = 0 → `hMoved` true → ложный «format change» + `_formatChangePending` → recoverer переписывает `ColorConfig` и зовёт `AcceptFormat` на мёртвом снапшоте (`LontiumRecoverer.cpp:291-301`), который **безусловно** затирает `_baselineHt/_baselineVt` (`LontiumHealth.cpp:910-911`). Гейтить C31 как C16/C30.
- **[Important]** `LontiumHealth.cpp:305-309` — `seedBaseline` гейтится только по `rxLocked`. В состоянии «locked, но мёртв» (все lock-биты стоят, config кривой) базовая линия сидируется **отравленным** снапшотом → C16b/C30b/C31 сравнивают с неверным эталоном и **слепы** к этому самому состоянию. В снапшоте уже есть `K80(FreqStatus)` (используется C13/C14) — добавить условие `clockStable`. Тот же затылок: `ResetAfterReinit:893` и `AcceptFormat:900-914` (гейта нет вовсе).
- **[Minor]** `LontiumHealth.cpp:123,135` — `ExpectedInvariants` считается 2× на снапшот в C50 (раз в `CheckInvariants`, раз для critical-цикла). Мелко, не баг.
- **[Minor]** `LontiumHealth.cpp:16-43` — `kFindingPriority`维护ается вручную, compile-time-проверки, что каждый check-ID в списке, нет; новый ID без строки в списке **тихо отбрасывается** вывод-циклом 341-345.
- **Integer handling — чисто.** 19-bit kHz (`LontiumHealth.h:66-71`), 24-bit VTIME (`:90-97`), drift-математика `*100`/`*10` (cpp:527, 655) в реальных диапазонах далеко от 2³² (max 524 287·100 ≈ 5.2e7; 16.7M·100 ≈ 1.7e9). OOB/null/UB в аудированных файлах нет; `Get()` missing-key-safe; `CompareEdid:153-164` с bounds-guard.

### (B) ALGORITHM
- **`TimingPlausible` (166-211):** 1080p60 проходит все гейты (2200/1125, 276≤296 h-blank, 148 490 kHz, 59 996 mHz). Мусор отклоняется. **Одна реальная дыра:** cap 300 000 kHz на **:202** отклоняет 4K@60 (594 MHz), противореча комменту «4K-class» на :179 — проходит только 4K@30 (297 MHz). Тот же cap на `:253` в `SnapshotConsistencyIssue` → C04 ложно-срабатывает «corrupted read» на легитимном 4K60.
- **`TimingMatchesSnapshot` (213-238):** абсолютная толерантность ≤4 kHz (:237) **может ложно-срабатывать — и документ это доказывает**: §4.4 гласит, что два независимых decode-пуха «периодически расходятся на >4 kHz» из-за округления счётчика, что и вызывало флейки FAIL. Залатили 3-мя попытками в `App.cpp` (§5.3) вместо расширения толерантности. Настоящий фикс — **относительная** толерантность (напр. max(4, 0.5%·kHz)). Точное совпадение H/V — ок; ложный pass от bit-flip kHz в пределах 4 kHz маловероятен.
- **`ClkStable` гейт (:176, :220):** корректно отклоняет чтение оседающего часа. **Может ложно-отклонить валидное стабильное чтение:** stable-бит определяется как `CLK_DET & ~FREQ_CHG` (ClkStableOpt=0x30, `:120`; `Lt8619c.h:579`), а `FreqChg` явно документирован «internal use, SW cannot capture; do not rely on it» (`Lt8619c.h:512`). Транзитный FREQ_CHG-импульс может сбросить 0x44.3 при действительно стабильном часе. One-shot-путь защищён (`GetStatusInfoSettled`, §5.6); 500-мс resident-путь — **нет**. **Проверить на плате** (смотреть 0x44.3 при стабильном 1080p). → **SSH-результат (см. SSH §1):** 0x44 — **capture-регистр**; наивное standalone-чтение ловит транзиент (FreqChg set / ClkStable clear), а settled-путь — стабильное значение. Гейт подтверждён **хорошим** (не «ложно-отклоняет»); реальный остаточный риск — в 500-мс мониторе, который читает 0x44 **без** settle-wait.
- **Lock-loss edge (C40, 727-764):** edge = 0→1 по OR трёх sticky-latch. Второй latch, вставший при уже-ставшем первом, edge **не даёт** (OR уже 1) — лучше per-bit edges. C40 **без debounce** (нет `bump`) — срабатывает на первом же снапшоте.
- **Drift-пороги — sane.** 5% kHz (527) далеко от 1 kHz rounding-jitter (~0.001%) и далеко от реального mode change; 10% VTIME (655) и 5-px H/V (672) — тоже ок.
- **`CheckInvariants` (134-151) / `ExpectedInvariants` (63-132):** значения совпадают с живым инцидентом (§7: 0x60:04 exp 0xE2, 0x60:06 exp 0xFF, 0x60:59 exp 0x40 — все в `kCritical` 805-811, т.е. C50 эскалирует в Recover, как задумано). Два trip-риска: `RefRes 0x80` — «board-specific» (:100) → на другой заполненной плате C50 **навсегда**; и AVI-зависимые записи (:113-117) считают ожидание из **живого** 0x80:0x71, тогда как чип переконфигурирует только на init — если source перестаёт слать AVI (легально для PC-источников) и last-seen format latch'ит другое значение, здоровый чип «дрейфит». **Проверить на плате.**

### (C) CONSISTENCY
- **[Important]** «Locked but dead» детектится, но эскалационная цепь §5.5 **обходит health-движок**: recoverer **ре-имплиментирует** loss-edge сам (`LontiumRecoverer.cpp:427-433` — те же 3 latch **плюс** AFIFO-биты, которых в C40 нет) и гонит `InvariantsClean` (767-780) → `CleanSourceRelock`. Движковый C40 видит тот же edge, но «по дизайну остаётся Warn-only» (коммент recovery-side 420-426). **Два параллельных определения «loss edge» могут разъехаться.**
- **[Important]** Сообщение C40 **ложно** в целевом состоянии: в «latches full, все locks up, панель чёрная» стреляет каждые 500 мс (без debounce) с текстом «transient lock loss (**chip recovered on its own**)» (:763) — чип **не** восстановился. Вводит в заблуждение ровно в том состоянии, которое ищем.
- **[Minor]** C15 (`:493`) и C40 (`:739`) оба репортят один `CdrLoss` latch — redundant Warn-пара.
- **[Minor]** `WorstDegraded` (`:364-370`) возвращает first-by-priority, а не max-severity: в состоянии с одновременным C20 (Degraded, prio 5) и C50 (Recover, prio 18) recoverer получает C20 и C50-эскалация **затенена**. Для чистого locked-but-dead работает (C40 Warn, C50 — первый Degraded-or-worse), но связка хрупкая.
- **В доке заявлено и есть в коде:** ClkStable-гейт в обеих timing-функциях ✓; C04 two-snapshot debounce ✓; 65-register snapshot-константа ✓. **Заявлено, но нет в движке:** anti-flake фикс (3 попытки, WARN на транзитном mismatch, §5.3) живёт **только в `App.cpp`**; любой новый прямой вызов `TimingMatchesSnapshot` вернёт флейк.

**Чистые оси:** OOB/null/UB нет; severity-присвоения отстояемы во всех местах (C21 Warn на field-unreliable LVDS-бит, C60/C61 undebounced config-чеки — sensibly).

## 3. Recoverer — чёрный ящик (LontiumRecoverer)

### (A) CODE BUGS
- **[Important]** `Source/LontiumRecoverer.cpp:104-105` — `_devPaths(devices)` хранит **все** входные пути, но `OpenDevices` (L866-884) **тихо** пропускает устройства, не открывшиеся. Если первое из двух чипов не открылось, `_devices[0]` — второй чип, а все log-строки и heartbeat-token помечены первым путём (`_devPaths[i]`). Полевая диагностика (зачем и существует дока) назовёт **неверный** чип. Фикс: строить `_devPaths` параллельно списку открытых.
- **[Important]** `Source/LontiumRecoverer.cpp:213-219` — unreachable-reset путь (5 с all-NACK → hard reset + re-init **всех** чипов) гейтится только `lastRecoverAttempt + MinRecoverGapSec` (5 с); не проверяет и не обновляет `lastHardReset + HardResetGapSec` (30 с), в отличие от двух других hard-reset мест (L540, L569). Bus, флипающий в NACK-кластеры каждые ~30 с, **hard-реситит оба чипа каждый цикл** — reset-storm затылок, который 30-с backoff и задумывался закрыть.
- **[Important]** `Source/LontiumRecoverer.cpp:667` — heartbeat пишется **один раз** за полный round, *после* всех per-chip действий. `Recover()` блокирует ≤ ~30 с, `CleanSourceRelock()` (L757-765) до 4 с + full re-init обоих чипов (~60-70 с); цикл (и мониторинг другого чипа) заморожен, файл устаревает. `.h` контракт (L53-55, «чтобы внешний supervisor детектил crashed/hung recoverer») **нарушен**: здоровый mid-recovery recoverer выглядит hung. Фикс: писать heartbeat **перед** долгими действиями; подтвердить supervisor staleness timeout (проверить на плате).
- **[Minor]** `Source/LontiumRecoverer.cpp:696` — heartbeat epoch на `system_clock`; часы платы ~2017 (исследование §9.3). Любой supervisor, сравнивающий epoch с реальным временем, видит каждую свежую запись stale.
- **Чистые оси:** threading single-threaded, signal handler только set atomic (async-signal-safe). Один плохой чип **не может** уронить цикл: все device-вызовы (snapshot, `Recover`, `RecoverLink`, `SoftRelock`, `VerifyAfterReinit`, `CleanSourceRelock`, `PulseResetAndReinitAll`) внутри per-chip try/catch; всё вне try non-throwing (`HealthSnapshot::Get` возвращает 0 для missing key, LontiumHealth.h:59-63; `Evaluate`/`LinkUp`/`CheckInvariants` — pure; heartbeat использует failbit). Index OOB нет: `_devices`/`_state`/`_monitors` co-sized, все индексы ограничены `_devices.size()`. Counter overflow: нереалистичен — частые reset; только `pollCycle` wrap (2^32 × 500 мс ≈ 248 дней) и это modulo-математика. 500-мс cadence — *минимум* (sleep на L669 после работы), intended distributed-wait дизайн; стоимость учтена в heartbeat находке.

### (B) ALGORITHM
- **[Important]** `Source/LontiumRecoverer.cpp:365-372, 393` — stall путь **выбрасывает** новый lock-вердикт: `Recover()` (L367) и `RecoverLink()` (L371) возвращают `bool`, здесь игнорируются, и `recoverFails = 0` ставится **безусловно** (L393) — ровно то, что wait-alignment plan Task 3 step 4 запрещает для no-lock re-init. No-lock re-init **сбрасывает** fail-лестницу и откладывает следующий лестничный шаг на 30 stall-поллов (15 с) вместо того, чтобы сдвинуть по вердикту. `RecoverFailsAfterReinit` применяется **только** на L646.
- **[Important]** `Source/LontiumRecoverer.cpp:450-451` — loss-latch путь **также** выбрасывает вердикт: `Recover()` fire-and-forget, `recoverFails = 0` безусловен. No-lock re-init чипа «locked but dead» сбрасывает failure count; оставшаяся сеть безопасности — только `InvariantsClean` (L465). (Source-appeared путь L257-258 — тот же паттерн, но чистая лестница для brand-new source defensibле.)
- **[Important]** `Source/LontiumRecoverer.cpp:439-440` — loss-latch edge **consumится безусловно** (`lossLatchSeen = lossLatch` каждый poll), даже когда `DecideLossEdgeAction` вернул None, потому что **window** полный. Коммент-обоснование (L424-426, «недавний recovery уже re-init'ил чип») держится для 5-с gap, но **не** для window exhaustion: re-init не imminent, так что genuine loss edge, пришедший при полном window, **теряется навсегда** — latch стоит, edge не re-arm'ится, clean-source-relock для этого события **никогда не стреляет**. Упрямый мёртвый чип остаётся мёртв, пока не связанный re-init не сбросит latch. Фикс: не consumer при window-full (или re-arm на window expiry, L496-500).
- **[Minor]** `Source/LontiumRecoverer.cpp:557-563` — `awaitingHeal` **никогда не чистится** на «heal failed» вердикте (только на healthy link L508 или exception). На персистентно деградированном чипе `persistCycles` re-fire'ит каждые 10 поллов, так что `recoverFails`/`renegFails` растут +1 каждые 5 с весь эпизод. `.h` (L44-45) документирует *одиночный* failed count на recovery. Defensibле как эскалационное давление, но отклоняется от doc-семантики и double-count'ит попытки, уже упавшие через no-lock вердикт (L646).
- **[Minor]** `Source/LontiumRecoverer.cpp:328-348` — stall-counter Freeze работает для чистого stall (C21 Warn-only, так что healthy путь чистит `awaitingHeal` следующий poll и лестница продвигается ~31 poll/step — подтверждено trace). Но если stalled чип **ещё** имеет персистентный Degraded finding, `awaitingHeal` стоит true, `lvdsStallCycles` замерзает на 0, и stall-лестница (включая её 30-с `HardResetGapSec` на L385) **никогда не продвинется**; эскалация тихо мигрирует на degraded-path лестницу. Проверить на плате; рассмотреть чистку `awaitingHeal` когда `persistCycles` fire'ит.
- **[Minor]** `Source/LontiumRecoverer.cpp:599-626` — soft-relock эскалация транзиентна: `softRelockFails` сбрасывается после **каждого** full re-init (L633/639), так что хронически флипающий чип кружит 2-soft → 1-full вечно, с реальной эскалацией только через `recoverFails`. Совпадает с `.h` wording, но каждая soft-попытка также съедает window count и 5-с gap (L587-588).
- **Чисто:** `RecoverFailsAfterReinit` сам корректен (unit-tested, Tests/test_recoverer.cpp:66-73); на main пути лестница сбрасывается на lock, продвигается на no-lock, и **не может продвигаться вечно** (hard reset обнуляет оба счётчика, L573-574). Stall лестница clamped на 2 (L392) с give-up на 3 hard reset (L374-382) — bounded. Rate limits согласованы между тремя путями; window expiry (L496) корректно стоит **перед** healthy `continue`, так что window stalled чипа истекает.

### (C) CONSISTENCY
- **[Important]** Дока §5.6/§8 обещает «re-init, не дошедший до LVDS lock → считается упавшим и эскалируется» **в общем**; код honours это **только** в main degraded пути (findings B-1/B-2). Код уже доки.
- **[Minor]** Периодический hard reset хронического пути (L535-546, ~каждые 60 с после ChronicCap+ChronicHardResetCycles) есть в `.h` (L34-37), но **отсутствует** в investigation doc §8 «automatic behavior» списке — operator-facing omission поведения, которое **гасит оба** экрана каждую минуту, и главный starvation вектор для здорового чипа через общий reset pin.
- **[Minor]** Clean-source-relock последовательность совпадает с §5.5 точно (soft re-init → invariants → `CleanSourceRelock` → re-verify, L448-470), и sticky-latch предпосылка поддержана тем, что `ClearEventLatches` — часть re-init (LontiumDevice.h:364-371). По §9.2 **никогда не наблюдалось** срабатывания в поле — проверить на плате при следующем упрямом мёртвом panel; residual затылок — consumed-edge кейс (B-3). Unreachable-reset и source-appeared поведения — `.h`-задокументированы; согласованы.

## 4. App + команды (App.cpp / App.h)

### (A) CODE BUGS

- **[Critical]** `Source/LontiumDevice.cpp:143–148` (вызывается каждым `GetStatusInfoSettled()` из `App.cpp:264, 287, 344, 482, 601, 657`) — settle-поллинг `SelectBank(Bank::HdmiRx)` + чтения **без пер-чип `DeviceLock` (flock)** до 10 с. Flock — **единственная** межпроцессная сериализация для общего bank-selector регистра (коммент `LontiumDevice.cpp:34–41`); `Init`/`Recover`/`RenegotiateHpd` держат его на всю последовательность (`:1120, 1143, 1163, 1176`). S11 и weston-watchdog гоняют `--check` отдельным процессом **пока supervised recoverer всегда работает**. Ровно в том состоянии, где settle-поллинг крутится 10 с (чип re-lock'ится, `ClkStable=0`), **lockless** bank-flip из `--check` попадает внутрь locked bank-0x60 последовательности recoverer → recoverer читает неверное адресное пространство → ложный invariant/init failure → эскалация в `CleanSourceRelock()` (HDMI cut) → **оба экрана гаснут при здоровом boot**. До settle-изменения lockless bank-записей было ~0 с; изменение расширяет до 10 с на устройство. **Фикс:** взять `DeviceLock` на settle-поллинг (может ждать — для того и lock), или поллить **без** bank-*записи* (читать status-регистры через bank-neutral путь). Проверить на плате с recoverer mid-recovery.
- **[Important]** `Source/App.cpp:344` + `Include/LontiumDevice.h:80` + `Scripts/S11lontium-config:43,152` — 15-с S11 бокс против нового settle-wait: `check_lock` гоняет **один** `timeout 15` на **два** `--dev`. `SettleWaitMs = 10000` **на устройство**; худший случай 2 × 10 с = 20 с > 15 с. Хедерный коммент «‹ S11's 15 s --check box» — истинен только для одного устройства. Во время `wait_for_lock` оба чипа mid re-lock (`rx_lock=1`, `ClkStable=0` — ровно то состояние, что поллится) по 10 с каждое → каждая попытка SIGTERM на 15 с (exit 124), и 90-с `LOCK_WAIT_SECS` бюджет теперь влезает ~5 попыток вместо ~40; kill может попасть mid-ioctl, оставив adapter занятым. **Фикс:** в `WorkCheck` передать масштабированный бюджет (напр. `GetStatusInfoSettled(5000)`) **или** поднять S11 timeout ≥45 с.
- **[Minor]** `Source/App.cpp:263` — `dev.Recover();` выбрасывает `bool`-вердикт (`LontiumDevice.h:427–433`: false = «wait timed out, failed re-init»). Re-init, завершённый **без** LVDS lock, даёт exit 0; 1 даёт только отсутствующий source (throw). Противоречит принципу §5.6 «вердикт не выбрасывается» и делает `--recover-once` не-скриптуемым по exit-коду (lock-состояние видно только в напечатанной строке). **Фикс:** `if (!dev.Recover()) exitCode = std::max(exitCode, 1);`
- **[Minor]** `Source/App.cpp:199–218` — в `WorkMode` switch нет `default:`; все 7 значений покрыты сегодня, но любой будущий режим **тихо** уйдёт в `return 0` (success). Добавить `default`, бросающий исключение.
- **[Minor]** `Source/App.cpp:194` — `--help` выходит 1. Задокументировано в `App.h:73`, сюрприза нет; S11 на это не опирается.
- **Чистые оси (A):**
  - *Парсинг:* чисто. Неизвестный флаг / нет значения → `cxxopts` exception → ловит `main.cpp:8–16` → exit 1. Нет `--dev` (App.cpp:122), плохой `--test` level (169–170), плохой EDID (142–144), out-of-range `reset-pin` (131–132), не-положительные window/max (136–137) — все бросают. `--version`/`--help` корректно short-circuit до требования `--dev`. Неловленных исключений нет: `main.cpp` оборачивает и конструирование, и `Run()` в `catch (std::exception)`.
  - *Exit-коды:* `--check` 0/1/2 с UNREACHABLE, доминирующим над DEGRADED (App.cpp:447–450) — совпадает с help (App.cpp:85) и `App.h:105–109`. `--test` FAIL→1, unreachable→2 с правильным приоритетом (guard `exitCode < 1` в `report()`, App.cpp:530). `--init` max(1/2). Всё верно.
  - *Ресурсы:* чисто. `LontiumDevice` — stack-объект **внутри** каждого per-device цикла (App.cpp:239, 262, 283, 320, 460, 526) → деструктится каждую итерацию; `I2cDevice` dtor закрывает оба fd (main + `std::optional` probe, `I2cDevice.h:49`), move-ctor инвалидирует source fd. `GpioDevice` dtor unexport (`GpioDevice.h:49`). Утечек между итерациями нет.
  - *Одно несоответствие (Minor):* `--check/--test/--dump` используют `ProbeMode::Probe` (App.cpp:320, 526, 460), а `--info`/`--recover-once` — дефолтный `Full` (App.cpp:283, 262). Вредно (оба открывают валидный bus; `StatusBus()` errno следует за mode), но делает source bus/errno status-пути mode-dependent без заявленной причины.

### (B) ALGORITHM
- **`--check` resolution (App.cpp:332–374): корректно.** Settle-once-then-fast-retry sound: attempt 0 (`GetStatusInfoSettled`) ждёт `ClkStable && Hsync`, затем verified read; после settle час стабилен, так что attempts 1–2 (`GetStatusInfo(true)`) — валидные быстрые verification-чтения. Если settle *тайм-аут*, быстрые ретраи не пропустят всё-ещё-оседающее чтение, т.к. `TimingPlausible`/`TimingMatchesSnapshot` жёстко гейтят на `clockStable` (`LontiumHealth.cpp:176, 220`) — ровно гейт §5.6. 3 попытки всасывают corrupt/disagreeing ответы по §4.4. DEGRADED/UNREACHABLE ветки и «resolution unknown» early-out (без settle-затрат при `rxLock=0`) — верны.
- **`--test deep` live timing (App.cpp:594–616): сломано vs spec — см. (C).**
- **Pattern section (App.cpp:637–677): совпадает с докой §5.2** (live+0x00 → WARN + «video source restored»; cut+0x00 → FAIL). Учитывая §4.3 «always 0x00» ограничение, cut-input вариант **всегда FAIL (exit 1)** — дока явно принимает это как known limitation, не баг. Операционная оговорка: `--test deep` на ~4 с выводит test pattern на панель (App.cpp:640–645), что собственные operational notes доки (§10: «не выводить test patterns при живом weston») не рекомендуют.
- **`--info` (App.cpp:278–309): чисто** — settled read, печатает `clockStable`/`readsValid`, так что timed-out settle виден; exit-code контракта нарушать нечему.
- **`--recover-once` (App.cpp:251–276):** логика совпадает с заявленным (без HPD/EDID/reset GPIO); единственный затылок — выброшенный `Recover()` вердикт выше.
- **`--test deep` sub-checks:** read-integrity, chip ID, invariants, snapshot consistency, EDID shadow, EQ sweep (информационный, корректно не-падающий, App.cpp:691), PLL re-lock (FAIL на throw, App.cpp:700–710) — все sound.

### (C) CONSISTENCY
- **[Important]** `Source/App.cpp:601–610` vs дока §5.3 — дока заявляет, что live-timing flake фикс «переведён на 3 попытки (как в `--check`)»: 3 чтения, PASS если любое plausible+matching, транзитное two-path расхождение → **WARN**, жёсткий FAIL только если *никогда* валидно. Код делает **одиночное** `GetStatusInfoSettled()` чтение и жёстко FAIL'ит на любом `!TimingPlausible || !TimingMatchesSnapshot`, **без WARN-пути**. Код-коммент (App.cpp:594–600) обосновывает «stable-бит чипа — гейт, не repeat read» — но §4.4 flake-механизм **не** в оседающем часе: это два независимых decode (snapshot на App.cpp:541, live read позже) сэмплируют per-frame-refreshed pixel-clock регистр в разные моменты, расходясь >4 kHz **даже на стабильном** часе. `ClkStable` гейт этому **не** мешает; одиночное строгое чтение **верно** вводит ровно тот случайный ложный FAIL, который §5.3 писал устранять (хуже всего в начале теста, когда сам snapshot снят во время settle). **Фикс:** вернуть 3-попытный цикл с WARN-on-transient-mismatch (та же форма что `readResolution`), **или** править доку, если одиночное чтение теперь намеренно. Проверить на плате.
- **[Important]** 15-с S11 / settle-wait взаимодействие — как в (A); плюс инвариант `LontiumDevice.h:80` («SettleWaitMs < S11's 15 s box») **фактически неверен** для 2-устройственного check, который S11 реально гоняет (S11:152, 188).
- **В остальном согласовано:** `--check` output-форматы совпадают с докой §4.2/§6 пословно (`DEGRADED (no RX lock (tmds=0 hsync=0, 0 kHz))`, `OK (rx lock, 148490 kHz, 1920x1080)`); нет команды, на которую дока/operational-notes опирается, а её нет — включая no-subcommand дефолт `WorkMode::Init` (используется ручным лечением доки §7 и one-shot init S11); `--recover`, `--recover-once`, `--dump`, `--info` все present с задокументированным поведением. 3-попытная толерантность `--check` (которую §4.4 благодарит за отсутствие флейка) реализована как в доке.

## 5. Scripts + tools (S11 / watchdog / hdmi-switch / probe-drm)

### (A) CODE BUGS — shell

**S11lontium-config**
- **[Minor]** `S11lontium-config:43,47` (и `:152,:188`) — `lontium-config $1 --check` намеренно опирается на некавирированное раскрытие одной «флаг-строки» (`"--dev /dev/i2c-2 --dev /dev/i2c-4"`). Работает только потому, что в строке нет metachar; implicit word/glob splitting хрупко. Тот же паттерн: `weston-watchdog.sh:59,111` (`$I2C_DEVS`) и `:96,:201` (`$p` — имена с `.` = regex any-char под `pgrep -f`).
- **[Minor]** `S11lontium-config:46-61` — busybox-fallback **корректен**: off-by-one нет; kill бьёт ~15–16 с (на 1 с позже `timeout 15`); живой child **всегда** убивается (`kill`+`kill -9`), `wait "$cpid"` reap'ит и вернёт 137/143 при kill или реальный rc при естественном выходе. Единственный затылок: D-state (I2C-wedged) child переживает SIGKILL — то же верно и для `timeout`-пути. Связанное: `wait_for_lock` проверяет дедлайн **до** каждой 15-с попытки (:63-74), худший старт-стол = ~90+16 ≈ **106 с**, а не 90 с.
- **[Important]** `S11lontium-config:18-31` — `wait_for_init` **всегда разблокируется** (30×1 с, затем fire-and-forget kill, без re-wait). Но если init в D-state, SIGKILL не срабатывает и supervisor запускает recoverer против **ещё живого** init → reset-импульс в середине init / I2C-конфликт. Прекомментовка («убит, так что не будет вечно держать flock») для D-state **ложна**. **Проверить на плате.**
- **[Minor]** `S11lontium-config:193-195` — stop: `pkill -f "S11lontium-config start"` матчит supervisor-subshell (fork наследует cmdline родителя) — по замыслу, хорошо. Затыки: (a) one-shot init (без `--recover`) **никогда** не матчится — stop в первые ~30 с его сиротит; (b) голый substring-regex — убивает любой процесс, чей cmdline просто **содержит** этот текст (editor, `ssh 'bash -c …'` по доке §10). Собственные вызовы скрипта (`stop`/`restart`) себя не матчат — ок.
- **[Minor]** `S11lontium-config:207` — `exit $?`: `wait_for_lock` возвращает 1 при timeout (:74) как последняя команда `start`, так что **S11 выходит с ненулевым кодом при lock-timeout**, хотя boot намеренно продолжается — status-tracking init-обёртка пометит сервис failed. Предлогать `exit 0` после start.
- `set -e` ось: чисто по дизайну (нет `set -e`/`set -u`; gpioset :149, backlight :144/:180, profile.d :95-97 — все non-fatal). Одна оговорка: sourc'ed profile.d скрипт, зовущий `exit`, оборвёт S11 mid-start (без recoverer). CELL_ID/MODIFICATION_ID ветвление :106/:153 безопасно с unset-варс; только сообщение :190 вводит в заблуждение, когда несовпадает **modification**.

**weston-watchdog.sh**
- **[Important]** `weston-watchdog.sh:309-349` — **нет триггера на *отсутствующий* recoverer**: heartbeat-путь действует только когда `rp` непусто (:339). Если сам S11 supervisor-subshell умрёт (OOM-killed пара, out-of-band kill), recoverer никогда не перезапустится и watchdog не заметит — чипы без управления при живом weston. Дизайн покрывает dead (S11) vs hung (watchdog), но **не** supervisor-dead.
- **[Minor]** `:72,:188` — `awk '{print $22}' /proc/$pid/stat` ломается, если comm (поле 2) содержит пробелы; на практике безопасно для `weston`/`lontium-config`.
- **[Minor]** `:169-175` — `state_line` hb-parse проверяет только непустоту, без numberic валидации (в отличие от :313-324); мусор → арифметическая ошибка, порочит STATE-строку.
- **[Minor]** `:68` — нет `mkdir -p /opt/log`; отсутствующий каталог **тихо** отключает весь логгинг.

**S99weston-watchdog**
- **[Minor]** `S99weston-watchdog:15-17` — pgrep-гвард TOCTOU: два конкурентных стартера между `pgrep` и `setsid` оба пройдут → два watchdog. Коммент «ровно одна инстанция вне зависимости от гонки» завышает. Окно крошечное; stop's bracketed `pkill -f "weston-watchdog[.]sh"` (:21) — корректен.

### (A) CODE BUGS — C++ (hdmi-switch)
- **[Minor]** `hdmi-switch.cpp:42-45` — `setBlank` проверяет только `n < 0`; короткая запись (0 ≤ n < size) **тихо** считается успехом. На sysfs практически невозможно, но строгий чек — `n != (ssize_t)cmd.size()`. Write-*failure* обрабатывается (throw → exit 2, :44-45); fd-утечки нет (close до чека).
- Валидация значения: структурно ок — CLI принимает только `status|off|on` (:93-106); к записи доходят только константы `kUnblank`/`kPowerdown`. User-controlled value-пути нет.
- В остальном чисто: `cmdStatus` обрабатывает пустое чтение (driver без showblank, задокументировано), 16-byte буфер безопасен; лишние аргументы игнорируются (minor).

### (B) ALGORITHM
**Boot sequence** — без дедлока: все wait'ы ограничены (init 30 с, lock 90 с, per-check 15 с). init↔recoverer reset-pulse race покрыт `wait_for_init` (recoverer не может exec до выхода init); остаток только в D-state (выше).
- **[Minor]** `S11:82-91,149` — `hdmi_off`/`hdmi_on`/`gpioset` идут **без timeout**; wedged fbdev/gpio driver вешает boot бесконечно. Низкая вероятность (board-verified) — рассмотреть `timeout`-обёртки.
- **[Minor]** `S11:138-142` — коммент «now that the init and the supervised recoverer are **both running**» **лоžen**: recoverer ещё не запущен (subshell заблокирован в `wait_for_init`, до 30 с). `hdmi_on` бьёт, пока init ещё конфигурит. Функционально совпадает с field-verified ручным фиксом (дока §7: off → on → re-init при живом сигнале), функционального бага нет — но см. (C).
- **[verify]** `S11:149/:185` — `gpioset … 21=1` предшествует первому reset-импульсу recoverer; порядок безопасен как написано, но подтвердить, что импульс оставляет GPIO21 в нужном финальном состоянии.

**Watchdog** — 90-с staleness против 500-мс записей = 180 пропущенных записей: нет ложного kill здорового recoverer в нормальной работе. Ложный-kill вектор: **тихо падающая heartbeat-запись** (read-only/full tmpfs) делает здорового recoverer «устаревшим» → kill → S11 restart → flap при персистентности. **Проверить на плате.** Пропущенный-hang векторы: supervisor-dead (выше) и большой *обратный* clock jump (stale hb выглядит свежим) — часы платы ~2017, NTP off (дока §10), низкий риск; прямые прыжки self-heal ≤500 мс. `CleanSourceRelock` recoverer (HDMI cut ~4–10 с) не может ложно-сработать: нужны 60 с `no RX lock`, а flock-blocked check классифицируется TIMEOUT с `nosig=0` (:258-265). Cooldown 90 с после действия — приемлемо.

### (C) CONSISTENCY
- S11 vs дока §5.4: `hdmi_off` до init в **обеих** ветвях ✓; `wait_for_lock` есть ✓; `hdmi_on` тайминг **шире**, чем в доке «после старта recoverer» (на самом деле «после spawn'а subshell») — косметическое расхождение, функционально эквивалентно §7. §5.1 совпадает с `hdmi-switch` точно. §10 bracket-trick корректно **не** нужен внутри S11.
- **[Important]** **probe-drm.cpp — мёртвый груз**: DRM-путь заброшен (дока §4.1: «Весь DRM/ioctl-путь — мёртв»), **нет build-таргета** в CMakeLists.txt, ни один скрипт на него не ссылается, и дока §11 сама метит «временный пробник». Безопасно удалить (или в архив).
- **[Minor]** `CMakeLists.txt:52-55` — коммент над `hdmi-switch` таргетом **устарел** (описывает заброшенный DRM-подход: «cut the HDMI output at the **DRM level**… does not stop the CRTC clocking»); инструмент на самом деле fbdev-based.

---

## SSH-проверки на плате

Плата `169.254.200.1` (root/root). Базовый state: оба чипа `OK (rx lock, 148489/148490 kHz, 1920×1080)`; recoverer pid 380; i2c-тулзы (`i2cget`/`i2cset`) на месте.

### 1. ClkStable «flicker» (Health §2-B) — **находка переосмыслена**
Остановил recoverer (чистое измерение, без interference). Сырые чтения 0x44 (bank 0x80 = `HdmiRx`, **верный** bank) ×12 по 0.5 с:
```
0x44: 0xf0 0x00 0x00 0xf0 0x00 0x00 0x00 0x00 0x00 0x00 0x00 0x00
0x13: 0x05 0x00 0x00 0x05 0x00 0x00 0x00 0x00 0x05 0x00 0x00 0x00
```
**bit3 (ClkStable=0x08) = 0 во ВСЕХ 12 чтениях; kHz[18:16] (bits2:0) = 0.** При этом C++ `--info` (через `GetStatusInfoSettled`) стабильно отдаёт **148489/148490 kHz, RX lock=1, TMDS=1, Hsync=1** (т.е. ClkStable=1, kHz[18:16]=2).

**Вывод:** 0x44 — **capture/latch-регистра**, а не «живой» статус. Произвольное standalone-чтение (`i2cget`) ловит транзиент: `0xf0` = FreqChg(0x80)+HewChg(0x70) set, ClkStable clear; затем сбрасывается в `0x00`. C++ путь отличается в двух местах: (а) на init пишет `ClkStableOpt |= DetNoChg` (`LontiumDevice.cpp:849`) — переключает, как считается bit3; (б) `GetStatusInfoSettled` поллит (100-мс), пока не **поймает стабильный capture**.

**Поправка к Health §2-B:** гейт `ClkStable` **не** «ложно-отклоняет валидное стабильное чтение» — доска показывает обратное: наивное чтение видит транзиент (FreqChg/ClkStable=0), а settled-путь — стабильное значение. Гейт **делает свою работу** и **подтверждает** центральную prémisse плана («2-of-3 наивные чтения на 0x44 ненадёжны; надо ждать stable»). Мой «flicker»-тест методологически невалиден (нельзя мерить capture-регистр standalone-чтением) — честно фиксирую. **Это усиливает**, а не опровергает, `GetStatusInfoSettled`.

### 2. Heartbeat freshness (Recoverer §3-A) — **частично подтверждено**
`/var/run/lontium-recover.heartbeat` = `1501847178 ok ok` (epoch + per-chip state), mtime age **0** при живом здоровом recoverer → пишется каждый round (500 мс), как заявлено. На здоровой линке fresh. **Несогласованность** (устаревание mid-recovery, §3-A finding 7) on-board **не** форсил (нужен живой recovery-эпизод); подтверждено по коду (WriteHeartbeat на L667 — после всех per-chip действий). Epoch на `system_clock` = ~2017 (подтверждено: `1501847178` = Aug 2017) — [Minor] finding про «supervisor видит каждую запись stale» **актуален**, если supervisor сравнивает с реальным временем.

### 3. Supervisor auto-restart (Scripts §5) — **положительное**
`pkill` recoverer (pid 380) → S11 supervisor **сам перезапустил** (pid 1828) в течение ~нескольких с; после всех проверок оба чипа снова `OK`, лог — нормальный (soft re-init, format change), без ложных recovery. **Это закрывает** часть Scripts finding 13: смерть **recoverer** обрабатывается (supervisor перезапускает). **Не** закрывает смерть **самого supervisor** (отдельный failure mode, watchdog его не видит) — остаётся как Important.

### 4. flock / bank-interleave race (Critical) — **по коду, on-board не форсил**
Подтверждается архитектурно: flock — единственная межпроцессная сериализация bank-регистра (коммент `LontiumDevice.cpp:34-41`), а `GetStatusInfoSettled`-поллинг идёт **без** него до 10 с. On-board репро требует живого recovery-эпизода (recoverer mid re-init + конкурентный `--check`) → **гасит оба экрана** при живом weston. Не форсил (по prior ruling). Фикс ясен (взять `DeviceLock` на settle-поллинг).

### Итог по SSH
Доска **не повреждена** (оба чипа OK, recoverer 1828, лог чистый). Ключевое: **0x44 — capture-регистр**, что подтверждает дизайн settle-wait и ClkStable-гейта (Health-находка переосмыслена в плюс). Heartbeat fresh на здоровой линке. Supervisor auto-restart работает.

## Итог для разбора

**Счёт (по тегам в теле):** 1 **Critical**, 20 **Important**, 31 **Minor**. (В таблице Important ниже — 13 сгруппированных строк; часть объединяет несколько тегов.)

### Critical (ломает функцию)
1. **`GetStatusInfoSettled()` без `DeviceLock` до 10 с** (App §4-A / Device §1-A, `LontiumDevice.cpp:137-151`). Settle-поллинг делает `SelectBank(HdmiRx)` + чтения **без flock** — единственной межпроцессной сериализации общего bank-регистра. Пока supervised recoverer работает, S11/watchdog `--check` (отдельный процесс) может interleave-нуть bank-flip посреди recoverer'овой locked bank-0x60 последовательности → recoverer читает неверное адресное пространство → ложный invariant failure → `CleanSourceRelock` (HDMI cut) → **оба экрана гаснут при здоровом boot**. Это баг свежей T4-работы: до settle-изменения lockless bank-записей было ~0 с, теперь до 10 с/устройство.

### Important (реальный дефект)
| # | Где | Суть |
|---|---|---|
| 1 | Device `LontiumDevice.cpp:60-82` | `flock(LOCK_EX)` **без acquisition timeout** (Init держит ~50 с → `--check` стаит в flock); open/flock failure → **тихо continues unlocked** (пере-включает race) |
| 2 | Device `:752-769` | `KickPlls` сбрасывает **все** PLL (RX/PI/audio/LVDS), не «LVDS» как в доке; каждый kick = полный RX re-acquisition (marginal input сжигает 3-с бюджет) |
| 3 | Health `:665-683` | C31 **без** signal/lock/stable гейта → при отключённом входе ложный «format change» → `AcceptFormat` затирает baseline |
| 4 | Health `:305-309` | `seedBaseline` гейтится только `rxLocked` → в «locked, но мёртв» базовая линия **отравлена**, drift-чеки слепы |
| 5 | Recoverer `:104-105` | `_devPaths` хранит **все** пути, `OpenDevices` тихо пропускает упавшие → логи/heartbeat **называют неверный чип** |
| 6 | Recoverer `:213-219` | unreachable-reset гейтится только 5-с gap, **не** 30-с `HardResetGapSec` → reset-storm затылок |
| 7 | Recoverer `:667` | heartbeat пишется **после** всех действий → mid-recovery recoverer выглядит hung → supervisor false-kill |
| 8 | Recoverer `:365-372,393` | **stall путь** выбрасывает lock-вердикт, `recoverFails=0` безусловно → no-lock re-init **сбрасывает** лестницу (против Task 3) |
| 9 | Recoverer `:450-451` | **loss-latch путь** то же (вердикт выброшен, `recoverFails=0`) |
| 10 | Recoverer `:439-440` | loss-latch edge **consumится безусловно** даже при полном window → genuine edge **теряется навсегда** |
| 11 | App `:344`+`LontiumDevice.h:80` | 15-с S11 бокс vs 2×10-с settle = 20 с → каждая попытка SIGTERM, 90-с бюджет влезает ~5 вместо ~40 |
| 12 | App `:601-610` | `--test deep` live-timing: **одиночное** чтение + жёсткий FAIL, **без WARN** → вернёт §4.4 флейк (дока §5.3 заявляет 3 попытки) |
| 13 | Scripts | `wait_for_init` D-state (recoverer стартует против живого init) + **watchdog не видит смерть S11-supervisor** (recoverer не перезапустится) + `probe-drm.cpp` мёртвый груз |

### Minor (стиль / latent / docs)
- Device: lock-файл в world-writable `/tmp` без `O_EXCL`; `I2cDevice` fd без `O_CLOEXEC`; `WaitFor` `timeoutMs` = нижняя граница (NACK-полл ~0.3-0.6 с → реальная частота ~2-3/с); `LvdsInitTolerant`/`RecoverLink` оставляют bank на 0x80; `GpioDevice` без RAII-гварда.
- Health: `ExpectedInvariants` считается 2×; `kFindingPriority` без compile-time проверки полноты; 300 МГц cap режет 4K@60 (+ C04 ложно-срабатывает); 4 kHz **абсолютная** толерантность (нужна относительная); C40 без debounce + per-latch edges; C15/C40 redundant; `WorstDegraded` first-by-priority (не max-severity) — C50-эскалация может затеняться.
- Recoverer: `awaitingHeal` не чистится на heal-failed; stall-counter Freeze при одновременном Degraded; soft-relock транзиентен; heartbeat epoch на `system_clock` (часы ~2017).
- App: `--recover-once` выбрасывает `Recover()` вердикт (exit 0 при no-lock); `WorkMode` switch без `default`; `--help` exit 1; Probe vs Full mode несогласованно.
- Scripts: некавирированные `$1`/`$I2C_DEVS`/`$p`; pkill substring-regex; `exit $?` ненулевой при lock-timeout; watchdog `awk $22`/hb-валидация/`mkdir -p /opt/log`; S99 TOCTOU; `hdmi_off/on` без timeout.
- **Сталые документы:** `LontiumDevice.h` всё ещё «5 с» (теперь 10 с) и «four polls, 100 ms» для `LockDetect` (теперь 3×1 с); `LontiumHealth.cpp:72` неверно объясняет 0xE2; `CMakeLists.txt` коммент про DRM (инструмент fbdev).

### Что проверить вживью (SSH)
- **ClkStable flicker** (Health): смотреть 0x44.3 при стабильном 1080p — сбрасывается ли транзиентным FREQ_CHG-импульсом при действительно стабильном часе.
- **Heartbeat freshness** (Recoverer): mtime файла против 500-мс каденса; не устареет ли mid-recovery.
- **LockDetect per-kick RX reset** (Device): не starves ли медленный re-lock.
- **flock/bank race** (Critical): подтверждается кодом (flock — единственная сериализация, settle-поллинг идёт без него); on-board форс не делал, чтобы не гасить экран.

### Ключевая системная тема
**Три независимых определения «loss edge / lock verdict» разъехались:** (a) health C40 (Warn-only, без debounce, per-OR-edge), (b) recoverer-внутренний loss-latch (3 latch + AFIFO, consumer при window-full), (c) `Recover`/`RecoverLink` bool-вердикт (используется **только** в main degraded пути, в stall/loss-latch выбрасывается). Это и есть источник того, что «no-lock re-init → эскалация» работает не всегда. Плюс **новый** T4-риск (settle-поллинг без lock) пересекается с recoverer'ом на живом bus.

---

## 6. Задачи / план доработок

> Раздел — мост от «Итог для разбора» к работе. **L1** — новая (по запросу пользователя, 2026-12-22). **L2…** (фиксы аудит-находок Critical/Important) добавятся после разбора.

### L1. Системное время + лог в формате `.scl` (JSON Lines) для webLogViewer

**Почему:** recoverer пишет `std::cerr`-строки в `/var/log/lontium-recover.log` **без времени** → «непонятно когда и что произошло». Плюс прогонять лог через наш анализатор (`webLogViewer`), который ест формат `.scl`.

**Формат `.scl`** (из `webLogViewer/!res/TestData.scl`) — JSON Lines, одна запись на строку:
```json
{ "Logger": "<дот.иерархия>", "Time": "YYYY-MM-DD HH:MM:SS.ffff", "Level": "TRACE|DEBUG|INFO|WARN|ERROR", "Message": "<текст>", "Exception": "<опц.>" }
```

**Что сделать:**
1. **Мини-логгер `SclLog`** (новый `Include/Log.h` + `Source/Log.cpp`): `SclLog(Level, logger, message)` → собирает `.scl`-JSON-строку (с JSON-экранированием `"` `\` и control-символов → `\n` `\t` …) и пишет в **stderr** (S11 уже редиректит stderr recoverer'а в лог → **S11 для recoverer не трогать**).
2. **`Level` enum** + маппинг текущих префиксов: `Info:` → INFO, `Warning:` → WARN, `Error:` → ERROR. Префикс уходит из текста — уровень теперь в поле `Level`.
3. **Перевести 37 `std::cerr`-сайтов recoverer'а** (`LontiumRecoverer.cpp`) на `SclLog`.
4. **S11-строки** `echo "$(date) $LOG_PREFIX …"` (68/73/134/170) → тоже в `.scl` (маленький shell-хелпер, собирающий JSON-строку). Иначе в файле **смесь** JSON и plain-text → анализатор ломается.
5. **One-shot (`--check`/`--test`/`--info`) — stdout НЕ трогать** (S11 `check_lock`/`wait_for_lock` его парсят, человек читает). Их `.scl`-логирование — опционально, v2.

**Logger-иерархия (проект):**

| Logger | Что |
|---|---|
| `Lontium.Recoverer` / `.i2c-N` | recoverer main-loop + per-chip |
| `Lontium.Device` / `.i2c-N` | init / recover / waits (`LontiumDevice`) |
| `Lontium.Health` | findings движка |
| `Lontium.App` / `.check` / `.test` / … | one-shot команды |

**⚠️ Часы платы ~2017 (NTP off, дока §9/§10):** `Time` будет показывать даты **2017**. Это **не** баг логгера — `.scl` требует wall-clock. В пределах одной boot-сессии таймстампы **монотонны** + sub-sec прецизия → последовательность событий читается (именно это и лечит «непонятно когда»). Для абсолютных дат — отдельная задача «починить часы платы» (вне L1).

**Тесты:**
- **Host-юнит:** `SclLog` → валидный JSON (парсить обратно, чекать поля `Logger`/`Time`/`Level`/`Message`), формат `Time` = `YYYY-MM-DD HH:MM:SS.ffff`, экранирование кавычек / `\` / newline.
- **On-board:** деплой, `cat /var/log/lontium-recover.log` → каждая строка валидный JSON; прогнать через `webLogViewer` → рендерится.

**Risks:** смешанный формат (закрывает п.4); JSON-экранирование (закрывает юнит-тестом); `grep "clean source re-lock"`-диагностика **продолжает работать** (текст живёт в `Message`).

---

## 7. Верификация аудита (сессия 2) и новые находки

Проверено по текущему рабочему дереву (HEAD `f15889e`, есть staged/unstaged изменения), регистровому списку и на плате по SSH. Старые разделы 1–6 не переписывались; ниже — что подтвердилось, что опровергнуто/уточнено и что найдено дополнительно.

### 7.1. Верификация находок разделов 1–5

| # | Исходная находка | Статус | Доказательство / уточнение |
|---|---|---|---|
| C-1 | `GetStatusInfoSettled()` без `DeviceLock` | **Подтверждено (Critical)** | `LontiumDevice.cpp:137-151`: `WaitFor` вызывает `SelectBank(Bank::HdmiRx)` и читает `0x44/0x13` без `DeviceLock`; `GetStatusInfo()` берёт lock только на `:155`. Остальные bank-scoped методы (`CheckChipId`, `KickPlls`, `LockDetect`, `LvdsSoftReset` и т.д.) lock берут. |
| I-1 | `DeviceLock` без timeout + тихий unlock | **Подтверждено** | `LontiumDevice.cpp:60-82`: `flock(LOCK_EX)` в цикле только по `EINTR` (`:71-79`); при ошибке `open`/`flock` `st.fd = -1`, локтиво продолжает без блокировки. `MakeLockPath` (`:109-119`) — предсказуемый `/tmp/lontium-...lock`, `O_CREAT` без `O_EXCL`. |
| I-2 | `KickPlls` пишет `0xFC` и сбрасывает RX PLL/PI/audio/LVDS | **Опровергнуто, уточнено** | `LontiumDevice.cpp:752-769`: пишет `PllSoftReset = 0xFD` (все биты кроме `LvdsPll` bit1=0; это `RxCal/RxPll/RxPi0-2/Ac/ClkGen` = 0xFD), sleep 50 мс, затем `0xFF`. RX PLL/PI/audio **не** сбрасываются; сбрасывается только LVDS PLL (bit1) и снимается. Затем pulse'ится `RxSoftReset::RxPllLockHw` (bit0, hardware reset PI/CDR/RX on lock loss) и `LvdsLockReset::LvdsPll` (0x40) — это reset detect-логики, не PLL. Хедерный коммент `LontiumDevice.h:243-251` относится к `SoftResetPlls()`, но неверно говорит «Drops the RX PLL and the LVDS PLL»; коммент в `.cpp:755-757` («Drop the LVDS PLL and its lock detection») точен. Vendor-паттерн `0x0E=0xFD/0xFF; 0x0A=0x3F/0x7F` (только LVDS PLL + lock detect) действительно ближе к коду, чем заявлял старый аудит. |
| I-3 | `LvdsSoftReset` vs хедер | **Уточнено** | `LontiumDevice.cpp:979-994`: `TxClockGates=0x7F` (гейт LVDS TX clock), `PllSoftReset=0xFE` (сброшен только bit0 `ClkGen`; `LvdsPll` bit1=1 — **не** в reset), `TxSoftReset=0xFB` (сброшен только bit2 `LvdsTx`; `BtTx` bit1, `BtAfifo` bit0, `Pattern` bit3 =1 — released), sleep 5 мс, затем `TxSoftReset=0xFF`, `TxClockGates=0xFF`, `PllSoftReset=0xFF`, `RegClkGates=0xE2` (без HDCP). Т.е. сбрасывает TX clock generator + LVDS TX controller, **не** LVDS PLL и **не** BT TX/afifo (старый аудит неверно про BT TX/afifo). Хедер `LontiumDevice.h:329-339` неверно про «LVDS PLL». |
| I-4 | Health C31 без signal/lock/stable гейта | **Подтверждено** | `LontiumHealth.cpp:665-683`: сырые `HTotal()/VTotal()` сравниваются без `signalPresent`/`rxLocked`/`clockStable`; при отключённом входе totals=0 → `format change`; `_formatChangePending` → `AcceptFormat(shown)` (`LontiumRecoverer.cpp:291-301`). |
| I-5 | `seedBaseline`/`ResetAfterReinit` только по `rxLocked` | **Подтверждено** | `LontiumHealth.cpp:305-309` и `:893-897`: условие только `rxLocked`; `AcceptFormat` (`:900-914`) вообще без гейта и безусловно пишет `_baselineHt/_baselineVt` (и kHz/VTIME при >0). |
| I-6 | Recoverer `_devPaths` vs `_devices` | **Подтверждено** | `LontiumRecoverer.cpp:86-106` (`_devPaths(devices)`, `_devices(OpenDevices(...))`), `OpenDevices` (`:866-884`) тихо пропускает упавшие пути. Индексы `_devPaths[i]` в логах/heartbeat расходятся с `_devices[i]`. |
| I-7 | Unreachable reset не проверяет `HardResetGapSec` | **Подтверждено с уточнением** | `LontiumRecoverer.cpp:213-219` проверяет только `lastRecoverAttempt + MinRecoverGapSec`; `HardResetGapSec` не проверяется. При этом `PulseResetAndReinitAll()` (`:721-755`) обновляет `lastHardReset = now` **для всех** чипов (`:738`, `:749`), так что два других hard-reset пути (`:540`, `:569`) backoff соблюдают; нарушает только unreachable-путь (при повторных all-NACK кластерах может ресетить чаще 30 с). |
| I-8 | Heartbeat пишется после round | **Подтверждено** | `LontiumRecoverer.cpp:667` — после `for` по всем устройствам и всех recovery-действий; `:669` sleep 500 мс. |
| I-9 | Stall/loss-latch пути выбрасывают bool и ставят `recoverFails=0` | **Подтверждено** | Stall: `:365-372` (`Recover()`/`RecoverLink()` результат не используется), `:393` безусловный `recoverFails=0`. Loss-latch: `:450` `Recover()` без использования результата, `:451` безусловный `recoverFails=0`. Main путь применяет `RecoverFailsAfterReinit` (`:646`). |
| I-10 | Loss-latch edge потребляется безусловно | **Подтверждено** | `LontiumRecoverer.cpp:439-440`: `lossLatchSeen = lossLatch` каждый poll, даже если `DecideLossEdgeAction` вернул `None` из-за rate-limit/window; edge теряется. |
| I-11 | App `--recover-once` выбрасывает `Recover()` bool | **Подтверждено** | `App.cpp:263`: `dev.Recover();` без проверки результата; exitCode меняется только на исключении. |
| I-12 | `--test deep` live timing: одно чтение + жёсткий FAIL | **Подтверждено** | `App.cpp:601-610`: один `GetStatusInfoSettled()`, `report(TimingPlausible && TimingMatchesSnapshot, ...)` без 3 попыток и без WARN-пути (дока §5.3 обещает 3 попытки/WARN). |
| I-13 | `WorkMode` switch без `default` | **Подтверждено** | `App.cpp:199-218`: 7 enum-значений покрыты, `default` отсутствует; новый режим молча вернёт 0. |
| I-14 | S11 15 с vs 2×10 с settle | **Подтверждено** | `App.cpp:344` (`GetStatusInfoSettled()` default `SettleWaitMs=10000`, `LontiumDevice.h:80`), `Scripts/S11lontium-config:43,152` — один `timeout 15` на два `--dev`. Худший случай 20 с > 15 с. |
| I-15 | Scripts (S11/watchdog/S99) | **Подтверждено по коду** | `S11:18-31` D-state kill; `:63-74` worst ~106 с; `:207` `exit $?`; `:193-195` pkill substring; `weston-watchdog.sh:59,111,96,201` word-splitting/regex; `:309-349` нет триггера на смерть supervisor; `:72,188` `awk $22`; `:169-175` hb-валидация; `:68` `mkdir -p`; `S99:15-17` TOCTOU; `hdmi-switch.cpp:42-45` короткая запись; `probe-drm.cpp` без build-таргета; `CMakeLists.txt:52-55` устаревший DRM-коммент. |
| I-16 | `RefRes 0x89` / «board-specific» | **Решено на плате** | Register list: default `0x88` (`FreqSel 0x8` | `INR_EN 0x1`). Init пишет `0x80` (`LontiumDevice.cpp:860`, `FreqDefault | external 2K`), invariant ждёт `0x80` (`LontiumHealth.cpp:100`). На плате `--dump` → `0x60:0x89 = 0x80`; на этой плате совпадает. Для платы с внутренним REXT C50 будет постоянным — комментарий «board-specific» верен. |
| I-17 | EDID-блобы в `App.cpp` | **Подтверждено чисто** | 2 блоба по 256 байт (`1920x1080`, `1024x768`), base/checksum sums 0, header `00 FF FF FF FF FF FF 00`. |
| I-18 | Host-тесты | **Подтверждено** | Запущены `/tmp/opencode/{health,wait,recoverer,app_parse}_tests`: 226/64 + 6/3 + 19/5 + 25/8 = **276 assertions / 80 cases**, все passed. Warning `-Wcomment` в `Tests/test_device_wait.cpp:5` (см. новую Minor). |

**Снято/не подтвердилось:** «дублированная строка комментария» в `LontiumRecoverer.cpp:328-329` в текущем дереве **отсутствует** (строка одна, `:328`; в файле нет дубля). В старых разделах 1–5 остаются неточные формулировки по `KickPlls`/`LvdsSoftReset` — читать вместе с этой таблицей.

### 7.2. Новые находки

- **[Important]** `Source/LontiumDevice.cpp:1346-1405` (`SweepEq`) — цикл пишет `lanes[lane] = idx` для `idx=0..15`, но при **flat score** (`bestScore == worstScore`, ветка «kept current») исходное значение lane **не восстанавливается**. После цикла регистр остаётся на последнем записанном значении `15`, а `bestIdx` при flat = `0` (первый idx, т.к. `bestIdx < 0 || score > bestScore`). Лог при этом печатает `best index 0 (... flat, kept current)` — не соответствует железу; `sum += bestIdx` тоже считает 0 вместо фактического значения. Фикс: до sweep прочитать `orig = ReadReg(lanes[lane])`, при flat (или если запись best не делается) восстановить `orig`, в лог/сумму использовать фактически оставленное значение. Дополнительно: `(void) LockDetect()` (`:1403`) игнорирует вердикт — `anyLocked` может вернуть `true`/`sum`, хотя финальный `LockDetect()` не залочил LVDS; вернуть `-1`, если lock не подтверждён (или явно документировать). Комментарий `Include/Lt8619c.h:204` называет `EqLane0-2` «write-only, no RO read-back», но register list `0x802D-0x802F` определяет их как **RW**, default `0x02` — исходное значение читаемо, restore возможен (см. также новую Minor по комментарию ниже).
- **[Important]** `Source/App.cpp:526, 541, 460-461, 283` — `WorkTest` конструирует `LontiumDevice` (`:526`) **до** внутреннего `try` (`:539`), а `WorkInfo` (`:283`) и `WorkDump` (`:460`) конструируют устройство и читают снапшот без per-device `try/catch` (только `WorkCheck` оборачивает всё в try на `:318`). Если один `/dev/i2c-*` недоступен/бросит при открытии, исключение уходит в общий `catch` `App::Run` (`:220-224`) → **остальные устройства не обрабатываются**, exit 1. Для `--test` это нарушает собственный контракт «unreachable = exit 2» (`README.md:26`, `App.h:105-109`) — при недоступном устройстве будет exit 1 вместо 2; для `--info/--dump` — обрыв списка. Фикс: per-device try/catch как в `WorkCheck`; для `--test` `report(false, ...)` + `exitCode=2` + `continue`.
- **[Minor]** `Source/LontiumDevice.cpp:805-812` (`LockDetect`) — при `LvdsLockWaitMs=3000` и `subWindowMs=1000` цикл 3 раза ждёт по 1 с, но после **третьей** неудачи (`:811`) делает ещё один `KickPlls()` и сразу `return false`; итого 4 kick'а, последний оставляет PLL в только что сброшенном состоянии (lock-detect снова toggle'нут) без ожидания. Лишний kick убрать (kick только перед sub-window).
- **[Minor]** `Include/Lt8619c.h:204-207` — комментарий «Manual per-lane TMDS equalizer index (write-only, no RO read-back)» противоречит register list (`0x802D-0x802F`: `RGD_SW_EQ_INDEX_CH0-2[4:0]`, **RW**, default `0x02`). Поправить комментарий (нужно для restore в `SweepEq`).
- **[Minor]** `Tests/test_device_wait.cpp:5` — строка команды сборки в `//`-комментарии заканчивается `\` → GCC выдаёт `-Wcomment` («multi-line comment»); убрать trailing backslash или перенести команду без `\`.
- **[Minor]** `CMakeLists.txt:60-74` — `if (TRUE)` и назначение `CMAKE_C_COMPILER`/`CMAKE_CXX_COMPILER` **после** `project()` (`:12`). В `cmake-build-release/CMakeCache.txt`: `CMAKE_CXX_COMPILER=/usr/lib64/ccache/c++`, `CMAKE_C_COMPILER=.../cc` (host x86_64 GCC), а `CMakeFiles/rules.ninja` реально вызывает `Toolchains/aarch64-none-linux-gnu/bin/aarch64-none-linux-gnu-g++` (сборка получается aarch64, `file` подтверждает ARM aarch64). Свежая конфигурация в `/tmp/opencode/fresh-cmake` ведёт себя так же. Это хрупко и ломает `compile_commands.json`/IDE/compiler-ID. Правильно: toolchain-файл (`CMAKE_TOOLCHAIN_FILE`) до `project()`, без безусловного `if(TRUE)`.
- **[Minor]** `README.md` — документация сборки/режимов разошлась с деревом: `README.md:75-78` предлагает `-DCMAKE_TOOLCHAIN_FILE=Toolchains/aarch64-toolchain.cmake`, но такого файла **нет** (`Toolchains/` содержит только `aarch64-none-linux-gnu/` и tarball; CMake падает «Could not find toolchain file»); `:81` «A native host build works without the toolchain file» — **неверно** из-за `if(TRUE)` в CMake (host-сборка жёстко уходит в aarch64-компилятор); `:81` ссылается на `tests/` (строчная), каталог переименован в `Tests/`; таблица режимов `:24,27,28` ставит «—» в exit-кодах для `info/dump/recover`, хотя `WorkInfo`/`WorkDump` при исключении возвращают 1 через `App::Run` `catch`, а `--version` возвращает 0.
- **[Minor]** `Source/LontiumRecoverer.cpp:849-850` (`VerifyAfterReinit`) — при drift'е печатается **отдельная** `Warning`-строка на каждый несовпавший регистр; на плате в одном эпизоде после hard reset это дало ~38 строк подряд (`0x60:00`…`0x60:C0`, в т.ч. `0xBB` во всех lane-регистрах), плюс те же diffs ещё раз в `recovering (...)` (`:637`/`:526`). Лог раздувается и плохо читается; в рамках L1 логично логировать одной записью со счётчиком/списком (или первые N + `and K more`). По сути это не баг восстановления (после hard reset на плате чип вернулся в OK), а эксплуатационный шум; проверить, не является ли серия `0xBB` признаком одновременного доступа/сбитого bank при конкурентном чтении (пересекается с C-1).

### 7.3. SSH-наблюдения (сессия 2, без гашения экрана/перезагрузки)

- Плата `169.254.200.1`: ядро `6.1.115 aarch64`, дата `2017-08-04 09:24 UTC`; recoverer `pid 398` (`--dev /dev/i2c-2 --dev /dev/i2c-4 --recover --recover-window 30 --recover-max 10`), watchdog `pid 567`; heartbeat `1501838646 ok ok`, mtime свежий (age 0).
- `lontium-config 1.3.5 (build Dec 22 2026 16:22:21)` — **установленный бинарь старее текущей сборки** (локальный `cmake-build-release/lontium-config 1.3.5 (build Dec 22 2026 17:42:51)`; sha256 на плате `4326fe04...`, локально `6950a0d5...`). Установленные `S11lontium-config` и `/opt/bin/weston-watchdog.sh` по sha256 **совпадают** с `Scripts/` (`93000ded...`, `b44a4eea...`); `S99weston-watchdog` отдельным файлом в `/etc/init.d/` не найден. Перед полевыми проверками фиксов — передеплоить бинарь.
- `--check --dev /dev/i2c-4`: exit 0, `OK (rx lock, 148490 kHz, 1920x1080)`; `--info`: exit 0, 1920×1080 @148490, RX lock=1, TMDS=1, Hsync=1, ClkStable=1, reads valid=1, failed=0, corrupt=0. `--dump`: exit 0, `0x60:0x04=0xE2`, `0x60:0x89=0x80`, failed 0/65, warning C12 `TMDS EQ scan never completes (marginal signal)` (Warn-only, `--check` остаётся OK). На `i2c-2` `--dump` тоже `0x60:0x89=0x80`.
- `/var/log/lontium-recover.log` (74 строки, mtime 09:21): только строка 1 имеет дату; строки 2–74 — `Info:`/`Warning:` **без времени** → L1 (`.scl`) актуален. В логе виден реальный эпизод на `i2c-4`: `loss latched ... soft re-init` → повторные `format change` → `repeated transient lock loss (>=5/hour)` → `chronic degradation ... leaving it running degraded` → `chronic degradation persisted: hard reset + re-init all chips` → пачка `post-init verification` warnings (значения `0x04/0x08/0xBB/...`, включая chip ID `0x60:00=0x01` и `0x60:B0-C0=0xBB`) → снова `recovering (...)`, затем повторный hard reset и в итоге чип вернулся в OK; в конце — `i2c-2 loss latched ... soft re-init` и `format change`. Это подкрепляет: (а) необходимости timestamp'ов/L1, (б) находку про объём `VerifyAfterReinit`, (в) вопрос, не связана ли серия `0xBB` с конкурентным доступом/сбитым bank (C-1) — отдельно проверить на живом эпизоде.
- L1 в коде пока **не реализован**: `Include/Log.h`/`Source/Log.cpp`/`SclLog` в дереве отсутствуют; план из раздела 6 остаётся в силе.

### 7.4. Итоговый счёт после верификации

Старый счёт (раздел «Итог для разбора»): 1 Critical, 20 Important, 31 Minor.
Уточнения не меняют число тегов (часть старых Important оказалась менее серьёзной/уточнённой, но остаётся в списке до чистки). Новые находки сессии 2: **+2 Important** (`SweepEq`, per-device try в App) и **+6 Minor** (`LockDetect` лишний kick, `EqLane` комментарий, `-Wcomment` в тесте, CMake/compiler-after-project, README-расхождения, `VerifyAfterReinit` warning-spam).

**Итого: 1 Critical, 22 Important, 37 Minor (60 находок).**

---

## 8. Статус исправлений (сессия 3, 2026-12-22)

Разделы 1–7 сохранены как история аудита и верификации. Ниже — что исправлено в рабочем дереве без коммита/деплоя на плату, какие тесты/сборки это подтверждают, и что осознанно оставлено как Minor/проверка на плате.

### 8.1. L1 — `.scl` логирование

- Созданы `Include/Log.h`, `Source/Log.cpp`: `SclLogLine`/`SclLog` пишут JSON Lines в `stderr` (`Logger`, `Time` wall-clock `YYYY-MM-DD HH:MM:SS.ffff`, `Level` TRACE/DEBUG/INFO/WARN/ERROR, `Message` с JSON-экранированием), под process-wide mutex.
- `Source/LontiumRecoverer.cpp`, `Source/LontiumDevice.cpp`, `Source/App.cpp` переведены со `std::cerr` на `SclLog` с иерархией `Lontium.Recoverer` / `Lontium.Device` / `Lontium.App[.Init|.Info|.Check|.Dump|.RecoverOnce]`.
- `Scripts/S11lontium-config` получил `scl_log`/`json_escape` (`Logger: Lontium.S11`); датированные plain-text строки S11 заменены на JSON, поэтому `/var/log/lontium-recover.log` остаётся одним форматом. One-shot stdout (`--check`/`--info`/`--dump`/`--test`) не менялся.
- Host-тест: `Tests/test_log.cpp` — **14 assertions / 3 cases passed**; S11 `scl_log` отдельно проверен на валидный JSON с кавычками/слэшем/табом.
- Часы платы ~2017 остаются wall-clock (не баг логгера; в рамках boot-сессии порядок монотонен).

### 8.2. Устройство (раздел 1, секция 7.2)

- **Critical/Important:** `GetStatusInfoSettled()` теперь держит `DeviceLock` на весь settle (`Source/LontiumDevice.cpp`), вложенный `GetStatusInfo` идёт через depth counter; `DeviceLock` получил bounded acquisition (5 с, `LOCK_NB` polling), `O_NOFOLLOW` и логирование ошибок `open`/`flock`/timeout через `SclLog`; `I2cDevice` открывает fd с `O_CLOEXEC`.
- **Important:** `SweepEq` читает исходное значение lane до sweep, восстанавливает его на flat score, логирует/суммирует реально оставленный индекс, возвращает `-1`, если финальный `LockDetect()` не сошёлся; `LvdsInitTolerant` восстанавливает default bank на всех failure-путях; `LockDetect` убран лишний финальный 4-й kick (3×1 с sub-window); `GpioDevice` constructor делает unexport/high при исключении mid-init; `LvdsSoftReset`/LVDS reset docs, `EqLane` RW-комментарий, 10-с waits, `LockDetect` 3×1 с, `SettleWaitMs` комментарий приведены к коду.
- **Health (раздел 2):** `baselineValid = readsValid && signalPresent && rxLocked && clockStable` применяется к seed/`ResetAfterReinit`/`AcceptFormat`; C31 гейтится signal/lock/stable; cap 600000 kHz (4K60 проходит `TimingPlausible`, snapshot-совместимость представима только до 19-битного поля — 4K30 в тесте); относительная толерантность `max(4, kHz/200)`; C40 per-bit edge (`uint8_t _lossLatchSeen`) с исправленными сообщениями и немедленным срабатыванием без debounce; `WorstDegraded` выбирает max severity (tie — приоритет); исправлен комментарий про 0xE2.
- **Тест:** `Tests/test_health_engine.cpp` — **258 assertions / 70 cases passed**, `Tests/test_device_wait.cpp` — **6 assertions / 3 cases passed** (также убран `-Wcomment`).

### 8.3. Recoverer (раздел 3)

- `_devPaths` синхронизирован с реально открытыми устройствами через `OpenDevices(..., openedPaths)`.
- Unreachable-reset теперь проверяет и обновляет `HardResetGapSec`; heartbeat пишется до round, перед каждой per-chip операцией, внутри `PulseResetAndReinitAll` и в `CleanSourceRelock`.
- Stall-путь, loss-latch-путь, source-appeared и reset-pulse используют bool-вердикт `Recover`/`RecoverLink` через `RecoverFailsAfterReinit` и предупреждают о no-lock re-init; loss-latch edge при полном recovery window больше не потребляется; `VerifyAfterReinit` агрегирует invariant warnings (первые 5 + count); все stderr-сообщения переведены на `SclLog`.
- **Тест:** `Tests/test_recoverer.cpp` — **19 assertions / 5 cases passed**.

### 8.4. App (раздел 4 + 7.2)

- Per-device try/catch в `WorkInfo`, `WorkDump`, `WorkTest`; в `WorkTest` ошибка открытия устройства даёт `FAIL device open` + exit 2 и продолжение по остальным устройствам.
- `--recover-once` больше не выбрасывает `Recover()` bool: no-lock поднимает exit 1; `WorkMode` switch получил `default` throw; `--help` выходит 0; `SclLog` вместо `std::cerr`.
- `--test deep` live timing: 3 попытки (settle + 2 verified), PASS на любом plausible+matching, WARN на транзитном mismatch, INFO при нестабильном clock, FAIL только если валидного стабильного чтения нет.
- `WorkCheck` использует settle-бюджет 5 с на устройство (2 устройства укладываются в поднятый S11 timeout 25 с); `LontiumDevice.h`/`App.h` комментарии обновлены.
- **Тест:** `Tests/test_app_parse.cpp` — **26 assertions / 9 cases passed** (включая новый тест `--help` → exit 0).

### 8.5. Scripts / CMake / README / Tools (раздел 5 + 7.2)

- `Scripts/S11lontium-config`: D-state wait — после `kill -9` recoverer не стартует, пока init не выйдет/не станет zombie (с периодическим WARN в JSON); `scl_log`/`json_escape` пишут JSON и экранируют `\n`/`\t`/`\r`, кавычки и слэш; вывод `hdmi-switch` захватывается и пишется через `scl_log` (без plain-text в `lontium-recover.log`); `hdmi_switch_bin` ищет `/usr/local/bin/hdmi-switch`, т.к. у S11 `PATH=/sbin:/usr/sbin:/bin:/usr/bin`; явные `--dev` аргументы вместо распада строки; `CHECK_TIMEOUT=25`, попытка ограничена остатком deadline; `wait_for_lock` больше не определяет exit-код (`exit 0` после start); stop использует якорные patтерны и убивает one-shot init; `hdmi-switch`/`gpioset` ограничены `timeout 5`; исправлено сообщение про неподдерживаемый CELL_ID/MODIFICATION_ID.
- `Scripts/weston-watchdog.sh`: добавлен trigger 5 — отсутствие recoverer `RECOVERER_MISSING_CHECKS=8` (120 с) с debounce → перезапуск S11; heartbeat/state используют проверку integer; `/proc/<pid>/stat` парсится после последнего `)`; `mkdir -p /opt/log`; `re_escape` для `pgrep -f`; `CHECK_TIMEOUT=25` и явные `--dev` аргументы.
- `Scripts/S99weston-watchdog`: старт сериализован атомарным lock-dir с pid/проверкой stale-lock вместо pgrep/setsid TOCTOU.
- `CMakeLists.txt`: безусловный `if(TRUE)`/`if(FALSE)` удалён, компиляторы задаются только через `-DCMAKE_TOOLCHAIN_FILE=Toolchains/aarch64-toolchain.cmake` (локальный игнорируемый файл создан; host-сборка снова нативная); комментарий `hdmi-switch` исправлен на fbdev.
- `README.md`: исправлены exit-коды режимов, добавлен `recover-once`, путь `Tests/`, описание локального toolchain-файла и host-сборки.
- `Tools/hdmi-switch.cpp`: проверяется short write (`n != size`), добавлен `<stdexcept>`; `Tools/probe-drm.cpp` удалён как мёртвый груз (не имел build-таргета и ссылок).
- `sh -n` для всех трёх скриптов — OK.

### 8.6. Проверка сборок и тестов (host, без платы)

- Host-тесты: `log` 14/3, `health` 258/70, `wait` 6/3, `recoverer` 19/5, `app_parse` 26/9 → **323 assertions / 90 cases, все passed**.
- Свежая host-сборка (`/tmp/opencode/host-build`, Release, GNU 16.2.1): `lontium-config` и `hdmi-switch` собраны, `file` = x86-64.
- Свежая aarch64-сборка (`/tmp/opencode/aarch64-build`, `-DCMAKE_TOOLCHAIN_FILE=Toolchains/aarch64-toolchain.cmake`, GNU 15.3.1): `lontium-config` и `hdmi-switch` собраны, `file` = ARM aarch64.
- Ничего не коммитилось, не пушилось, на плату не деплоилось; экран не гасился.

### 8.7. Оставленные Minor / требуют платы

- Health: `ExpectedInvariants` по-прежнему считается 2×; уникальность `kFindingPriority` теперь проверяется `static_assert`, но compile-time полноты списка по-прежнему нет; C15/C40 остаются частично избыточными; C40 намеренно без debounce (решение по фиксу — немедленный Warn/Degraded, чтобы не терять latch); относительные пороги drift (5%/10%) не переделывались.
- Recoverer: `awaitingHeal` при heal-failed, заморозка stall-counter при одновременном Degraded, транзиентность soft-relock, heartbeat epoch на `system_clock` (~2017) — не менялись; watchdog использует `date +%s` с той же платы, поэтому локально согласован.
- Device: `WaitFor` `timeoutMs` — нижняя граница при NACK-поллах, `intervalMs <= 0` всё ещё busy-spin; `SoftRelock` naming hazard (только RX lock); `Lt8619c.h` gloss для `LvdsOutput` bit7.
- App: `--info`/`--recover-once` по-прежнему открывают `ProbeMode::Full`, а `--check/--test/--dump` — `Probe` (несогласованность mode не менялась).
- S11: `profile.d` sourced-скрипт с `exit` всё ещё может оборвать start; stop-паттерны стали якорными, но полная проверка на плате не делалась.
- Плата: проверить вживую D-state wait_for_init, новый S11 exit 0, watchdog supervisor-dead trigger (не запускать без явного разрешения), `--test deep` 3-попытный WARN, short-write/sysfs, и передеплоить бинарь (установленный старее рабочей сборки).

### 8.8. Сессия 4 (2026-12-23): выравнивание алгоритмов с прошивкой коллеги

Реализованы Tasks 1–5 плана `!docs/plans/2026-12-23-algorithm-alignment.md`; Task 6 (A/B TX-блока `--tx-ref`) опционален и не выполнялся.

- **Хирургический кик:** `KickPlls` через чистое ядро `KickPllsCore` пишет только `0x0E = 0xFD` → 50 мс → `0xFF`; пульсы `0x09.0`/`0x0A.6` убраны (закрывает старую находку «кик форсирует RX re-acquisition»). Doc-комментарии `KickPlls`/`SoftResetPlls`/`LockDetect` исправлены.
- **Сильный гейт:** единый `StableGate` (`0x44.3` AND `0x13.0` в одном опросе из двух транзакций, `StableConsec = 4`, `StablePollMs = 100`, `StableGateMs = 10 с`, NACK сбрасывает серию) + `TxFixSettleMs = 300` перед первым TX-блоком; отдельные `ClkStableWaitMs`/`HsyncWaitMs` удалены.
- **Безусловная пересборка:** `LvdsInitTolerant(failure, rebuildOnGateFail)` при провале гейта и `true` пишет warning в `failure` и всё равно конфигурирует TX; `Recover(bool rebuildOnGateFail = false)`, `RebuildVideoPath(failure)`; source-appeared вызывает `Recover(true)`.
- **Симметричный порядок:** `RenegotiateHpd` стал public; `PulseResetAndReinitAll` — две фазы (фаза 1 `RenegotiateHpd` на всех чипах, фаза 2 `RebuildVideoPath` на всех, отдельный try/catch и bookkeeping на чип).
- **Порядок `--dev` в S11:** изменён на `--dev /dev/i2c-4 --dev /dev/i2c-2` (ведущий первым) во всех вызовах S11 — cold `Init` ведущего с HPD/EDID-циклом завершается до настройки ведомого, поэтому перезапуск общего источника не сбивает уже собранный i2c-2. `weston-watchdog.sh --check` по-прежнему использует i2c-2/i2c-4 (read-only проверка, порядок не важен).
- **Лестницы:** stall — 0–1 `Recover`, 2 `RecoverLink`, 3+ `HardReset`, cap эскалации 3; degradation — `ReNegotiateAfter` 3 → 5 (`HardResetAfter = 3` не менялся).
- **Документация:** `!docs/LT8619C_code_analysis.md` §6.2/6.6/6.8/6.9/6.15/7.2/7.4/8.1/16.1/17 приведены к фактическому состоянию; `LontiumDevice.h` doc-комментарии обновлены.
- **Тесты/сборка (host, без платы):** новый `Tests/test_device_sequences.cpp` (2 cases / 9 assertions), `Tests/test_recoverer.cpp` обновлён (5 cases / 21 assertion); все наборы (`log` 14/3, `health` 258/70, `wait` 6/3, `recoverer` 21/5, `app_parse` 29/10, `sequences` 9/2) passed; debug/release сборки OK. На плату не деплоилось, коммитов нет.
- **Исторические неточности:** старые разделы 1(B) и §7.1 I-2/I-3 (а также §6.5/§6.10 старого аудита) содержат устаревшие формулировки по `KickPlls`/`LvdsSoftReset`; актуальное описание — `!docs/LT8619C_code_analysis.md` §6.5/§6.6/§6.10.


### 8.9. Сессия 5 (2026-12-23): упрощение кода без изменения поведения

Выполнены Tasks 1–6 плана `!docs/plans/2026-12-23-code-simplification.md`; поведение, регистровые последовательности, тайминги, пороги recovery, CLI и скрипты не менялись. На плату не деплоилось, коммитов нет.

- **Тесты-стражи:** `Tests/test_recoverer.cpp` дополнен `DecideDegradedAction` (6 cases / 27 assertions); `Tests/test_health_engine.cpp` — `EvaluationScope::Full/Resident` и format-change latch (73 cases / 272 assertions). Все host-наборы зелёные.
- **`LontiumDevice`:** общий private-хелпер `CompleteVideoPath(warnOnNoLock)` заменил повторяющийся хвост `LockDetect → LvdsSoftReset → AdjustSyncPolarity → ColorConfig → ClearEventLatches` в `Init`/`Recover`/`RebuildVideoPath`/`RecoverLink`; `ReadHealthRegisters` объединил полный и tier-цикл чтения health-регистров с сохранением семантики `failedReads`/`corruptReads`/`verified`. `LontiumDevice.cpp`: 1511 → 1460 строк.
- **`LontiumRecoverer`:** выбор degraded-действия вынесен в чистую `DecideDegradedAction` (`DegradedDecisionInput`); device-вызовы, лог и перехват исключения централизованы в `ExecuteAttempt`, при этом счётчики и правила success/failure остались в своих ветках; `Run()` разложен на `RefreshSnapshot`, `HandleUnreachable`, `HandleSourcePresence`, `HandleFormatChange`, `HandleStall`, `HandleLossLatch`, `HandleDegraded` с прежним порядком шагов, `continue` и heartbeat-точками. `LontiumRecoverer.cpp`: 996 → 1081 строка (декомпозиция добавила объявления/комментарии; поведение сверено с прежним построчно).
- **`LontiumHealth`:** добавлен `EvaluationScope` (`Full` по умолчанию для `--check/--dump/--test` и тестов; `Resident` для recoverer'а). Resident исполняет 16 actionable-проверок (C01, C04, C10, C11, C13, C16, C17, C20, C22, C23, C30, C31, C32, C40, C41, C50), пропуская 10 Warn/Log-диагностических; все 26 проверок остаются доступны в Full. Добавлен `static_assert` уникальности `kFindingPriority`.
- **`App.cpp`:** `WorkCheck` и `WorkTest` используют общий `SampleSettledTiming` (3 попытки, settled-таймаут 5 с / `SettleWaitMs`, разные правила snapshot-invalid сохранены параметром); тексты `--check`/`--test` не менялись.
- **Документация:** `!docs/LT8619C_code_analysis.md` §2/§6.15/§7.1/§7.2/§10.2/§11.3/§15 приведены к фактическому коду.
- **Метрики (честно):** `Source/`+`Include/` 7224 → 7412 строк (+188), `Tests/` 1650 → 1744; ожидаемого в плане сокращения на 300–500 строк не достигнуто — выигрыш в основном структурный (дублирование убрано в device/app/health, recoverer разложен на шаги и чистые решения). Если цель — именно минус строки, следующий кандидат — разгрузка `LontiumRecoverer`/`App` от повторов bookkeeping, но только с отдельными characterization-тестами.
- **Проверка (host, без платы):** `cmake --build cmake-build-debug` и `cmake --build cmake-build-release` OK; тесты: sequences 9/2, wait 6/3, health 272/73, log 14/3, recoverer 27/6, app_parse 29/10; `sh -n Scripts/S11lontium-config` и `sh -n Scripts/weston-watchdog.sh` OK. Требует отдельной проверки на плате (только по явному запросу): cold boot S11, `--check`/`--test quick|deep`, recovery-сценарии и heartbeat.

---

## 9. Деплой и проверка на плате (2026-12-22, после §8)

Плата `169.254.200.1`, `CELL_ID=71`, `MODIFICATION_ID=2`; дата платы `2017-08-04` (wall-clock, как и ожидалось для `.scl`). Живой weston/app не перезапускались: PID weston `576` и app `632` сохранились до/после работ. Во время двух плановых `S11 restart` HDMI штатно кратковременно гасился/восстанавливался (`hdmi-switch off/on`).

### 9.1. Что задеплоено

Перед заменой на плате сделаны резервные копии `*.bak-pre-audit`:
`/usr/sbin/lontium-config`, `/usr/local/bin/hdmi-switch`, `/etc/init.d/S11lontium-config`, `/opt/bin/weston-watchdog.sh`.

| Файл на плате | sha256 | Примечание |
|---|---|---|
| `/usr/sbin/lontium-config` | `7f45c2d2d9718c5604c289a22dada6ee57ea8ba12aef3c080bcf88f60436c247` | build `Dec 22 2026 18:36:33` |
| `/usr/local/bin/hdmi-switch` | `65807366042071e6cf71910484d8a501dd2c67478a380c1f47ea0c4e95645aab` | |
| `/etc/init.d/S11lontium-config` | `76c3027d6ef4d773f1f808c4da9b65eedc4bd225d6ac3f66bdcf09ef9c549011` | после фикса пути `hdmi-switch` и JSON-экранирования |
| `/opt/bin/weston-watchdog.sh` | `c701447d3cd01a9252a6f8e77e2b2e8e3fdf3ee29a927cd48cc65fe36c362e3c` | |
| `S99weston-watchdog` | `04932af3cbba096a5bbdf182ec0a2c7250c02bc219374fdac9794ea0f215b920` | проверен вручную, но **не установлен** в `/etc/init.d/` (см. 9.3) |

Бинарники заменены атомарным `mv` из `.new` в том же каталоге (без `ETXTBSY`), права/владельцы сохранены (`700 root:root` для `lontium-config`/`hdmi-switch`/S11, `755 root:users` для watchdog).

### 9.2. Проверки на плате

- `lontium-config --version` → `lontium-config 1.3.5 (build Dec 22 2026 18:36:33)`; `--help` → exit `0`.
- `--dev /dev/i2c-2 --dev /dev/i2c-4 --check` → exit `0`: оба `OK (rx lock, 148489/148490 kHz, 1920x1080)`.
- `--info`, `--dump`, `--test quick` (оба устройства) → exit `0`; все `PASS`, live timing `1920x1080 @ 148489/148490 kHz`, EDID shadow OK.
- Ошибочный путь устройства (`--dev /dev/does-not-exist --info`) → в stderr валидная `.scl`-строка `{ "Logger": "Lontium.App.Info", "Time": "...", "Level": "ERROR", "Message": "..." }`; stdout/exit-код не менялись.
- `S11lontium-config restart` выполнен дважды: exit `0` (несмотря на ожидание lock), длительность 11–12 с; `hdmi-switch off/on` реально сработал через найденный `/usr/local/bin/hdmi-switch`; оба чипа после рестарта `OK`; exe работающего recoverer совпадает с новым бинарём по sha256.
- `/var/log/lontium-recover.log`: после фикса все новые строки S11 и recoverer — валидный `.scl` JSON (`Logger/Time/Level/Message`, `Time` = `YYYY-MM-DD HH:MM:SS.ffff`); `hdmi-switch` больше не пишет plain-text. Старые 1–99 строк (включая 2 plain-text строки остановки старого бинаря и 2 строки первого рестарта до фикса) сохранены в `/var/log/lontium-recover.log.pre-audit-20261222` (110 строк всего); текущий лог содержит только JSON (11 строк на момент проверки, все распарсены).
- `S11` `json_escape`/`scl_log` отдельно проверены на плате на строке с `\n` и табом/кавычками — JSON парсится.
- Watchdog перезапущен через `S99weston-watchdog start`: `WATCHDOG started (pid 7468...)`, `STATE: ... weston=576 app=632 recoverer=7411 check=ok hb=0s`; повторный `start` не создал второй инстанс (`pgrep` = один PID), lock-dir содержал тот же PID `7468`. `re_escape` проверен на плате: `Swop.MV.Backend.Service` → `Swop\.MV\.Backend\.Service`, `pgrep` находит app.
- Heartbeat свежий (`/var/run/lontium-recover.heartbeat` age 0–1 с), процесс recoverer `7411` жив, S11 supervisor `7371` жив, watchdog `7468` жив.
- `hdmi-switch status` (новый бинарь) → exit `0`, `blank state: unknown ...`.

### 9.3. Уточнения по деплою S99

`/etc/init.d/S99weston-watchdog` на плате изначально отсутствовал, watchdog запускает `/opt/bin/start`. Новый S99 был временно установлен и проверен (start/идемпотентность), после чего удалён вместе с `/var/run/weston-watchdog.lock`, чтобы не добавлять второй boot-лаунчер и не создавать гонку с `/opt/bin/start`; watchdog запущен и работает. Исправленный `Scripts/S99weston-watchdog` остаётся в репозитории; если его нужно ставить на плату на постоянной основе — это отдельное решение (нужен reboot/проверка порядка запуска).

### 9.4. Что не проверялось на плате

- `--test deep` — намеренно не запускался при живом weston (генератор паттерна/EQ sweep/PLL re-lock может нарушить вывод).
- `--recover-once` — не запускался (не требуется для деплоя; меняет состояние чипа).
- Ветка `wait_for_init` с D-state init, остановка S11 во время one-shot init, watchdog trigger 5 (отсутствие recoverer 120 с → рестарт S11) — проверены по коду/синтаксису, без принудительной поломки живого стенда.
- Перезагрузка платы не выполнялась; следующий boot с новым S11/watchdog не проверялся.

## 10. Второй инцидент: 7-е включение питания, экран i2c-2 чёрный (2026-12-22)

### 10.1. Симптом

Пользователь 7 раз подряд выключал/включал питание; на 7-м запуске один экран не включился (i2c-2 чёрный, i2c-4 показывает картинку). Подсветка всегда включена (не управляется из Linux) — гаснет именно вывод чипа, не backlight.

### 10.2. Evidence (на плате, после 7-го boot)

- `--check` оба: `OK (rx lock, 148489/148490 kHz, 1920x1080)`; `--info`/`--dump`/`--test quick` — PASS, `failed reads = 0`, `corrupt reads = 0`.
- Полные register-dump i2c-2 и i2c-4 **идентичны** (кроме frame-счётчиков) — «locked, но мёртв» **без** invariant mismatch.
- `/var/log/lontium-recover.log` (текущий boot): S11 `output off/on` → `both chips locked after 3s` → через ~13 с loss-latch на обоих чипах → только **soft re-init**, затем `format change: re-applying color config`. `clean source re-lock` **не было**.
- Причина loss-latch на каждом boot: конструктор recoverer'а **после** инициализации S11 снова шлёт reset-импульс (GPIO 154) и re-init'ит оба чипа (HPD/EDID re-negotiation). В dmesg — два CRTC disable/enable цикла (~9 с и ~13 с) плюс CRTC-toggle weston (~18 с). «Чистый boot» из dead-screen §5.4 частично отменяется собственным startup re-init recoverer'а.
- `InvariantsClean(i)` после soft re-init вернул `true` → эскалация на `CleanSourceRelock()` не сработала → мёртвая панель осталась.

### 10.3. Root cause

1. Редунданный startup reset/re-init в конструкторе recoverer'а: чип, чисто залокалленный S11, сбрасывается и перелокируется «криво».
2. Loss-latch-обработчик эскалировал на clean source re-lock только при **грязных** инвариантах; поле показало мёртвое состояние при **чистых** — гейт ненадежен.

### 10.4. Фикс (1.3.6)

- `--recover --no-startup-reset`: конструктор не шлёт reset-импульс и не re-init'ит (пин остаётся для hard reset'ов). S11 передаёт флаг в обеих CELL-ветках.
- Loss-latch edge при **залокалленном** линке → сразу `CleanSourceRelock()` (HDMI off/on + reset + полный re-init всех чипов): без soft re-init, без invariant-гейта; `InvariantsClean` удалён.
- Защита от само-триггера: финальный `ClearEventLatches()` на **всех** чипах после `PulseResetAndReinitAll` (per-chip HPD re-negotiation может заново поставить loss-latch у уже re-init'ленного соседа) + `lastRecoverAttempt = now` для всех чипов (gap 5 с).
- `DecideLossEdgeAction(latchSet, seen, rateLimited, linkLocked)`: при сброшенном локе действия нет — это дело degradation-пути (его re-init чистит latch'и).
- На плату **не задеплоено**: деплой и reboot — только явным запросом. Текущий чёрный i2c-2 лечится вручную: `hdmi-switch off; hdmi-switch on; lontium-config --dev /dev/i2c-2 --dev /dev/i2c-4` (clean re-init) — либо reboot.

### 10.5. Тесты

- `Tests/test_app_parse.cpp`: `startupReset` по умолчанию `true`; `--no-startup-reset` → `false`.
- `Tests/test_recoverer.cpp`: `DecideLossEdgeAction` — Heal только при `(latch, fresh, !rateLimited, linkLocked)`; None при сброшенном локе.
