# LT8619C: self-trigger CleanSourceRelock на boot — расследование и фикс

**Дата:** 2026-12-23.
**Симптом:** после деплоя 1.3.6 и перезагрузки `169.254.200.1` физический
экран i2c-4 не работает, при этом оба чипа «софт-здоровы»
(`--check` OK, `--test quick` PASS, инварианты чистые) — классическое
«locked, но мёртв». Ручной one-shot `lontium-config` (без участия
recoverer'а) экран восстановил.

---

## 1. Ключевая находка: fb0/blank — no-op при живом weston

Запись в `/sys/class/graphics/fb0/blank` **не делает ничего**, пока weston
является DRM-master'ом.

Цепочка в ядре 6.1:

```
store_blank → fb_blank → drm_fb_helper_blank
            → drm_client_modeset_dpms
            → drm_master_internal_acquire(dev)   // false, если dev->master
                                                        занят (weston)
```

`drm_fb_helper_blank` игнорирует результат, `store_blank` возвращает успех.

**Подтверждено вживую** (2026-12-23, uptime ~1100–1300): `echo 4 >
/sys/class/graphics/fb0/blank` → rc=0, без CRTC disable в dmesg, без потери
лока; `echo 0` — аналогично. Отсюда:

- `hdmi-switch off/on` при живом weston — **no-op**;
- «срез HDMI» в `CleanSourceRelock` (`SetFbBlank`) — **no-op** при живом
  weston (работает только до старта weston / без DRM-master'а);
- настоящие пары `vop2_crtc_atomic_disable/enable` в dmesg
  (`31.637/32.861` boot, `485.744/486.988` ручной) — реакция RK3568 на
  **`RenegotiateHpd` чипа i2c-4** (единственный чип, чей HPD связан с
  источником). «Чистый source re-lock» на деле осуществляется HPD-циклом
  мастера, а не blank.

## 2. Цепочка инцидента

1. S11 one-shot init (~11–15 с после boot): `WorkInit` = reset-импульс
   GPIO154 + по чипам `Init` (RenegotiateHpd → RxReset → LvdsInit →
   CompleteVideoPath). `RenegotiateHpd` штатно **ставит sticky
   loss-латчи** (0x60:0x40/0x42/0x44) — HPD off даёт lock loss.
2. Recoverer стартует (~11 с). В конструкторе латчи не очищаются,
   `lossLatchSeen = false`.
3. Первый полл: латчи стоят, линка в локе → `DecideLossEdgeAction` видит
   «свежий 0→1 edge» → **self-trigger `CleanSourceRelock` на 27 с**
   (строки в `/var/log/lontium-recover.log`, CRTC-пара `31.637/32.861`).
4. `CleanSourceRelock` = no-op blank + `PulseResetAndReinitAll` в
   **двухфазном** виде (Task 4: всем `RenegotiateHpd`, затем всем
   `RebuildVideoPath` c `rebuildOnGateFail=true`) → i2c-4 «locked, но
   мёртв».
5. Ручное лечение: остановка recoverer/watchdog, `hdmi-switch off/on`
   (no-op), **one-shot `lontium-config`** (reset-импульс + `Init` **по
   чипам по очереди**) → экран i2c-4 работает.

Вывод: reset-импульс в обоих сценариях — не подозреваемый. Разница —
только в способе re-init: **двухфазный на плате даёт «locked, но мёртв»**,
**по-чипный one-shot лечит**.

## 3. Фикс (рабочее дерево, не закоммичен)

| # | Файл | Изменение |
|---|------|-----------|
| 1 | `Source/LontiumRecoverer.cpp` (конструктор) | После открытия устройств — best-effort `ClearEventLatches()` на каждом чипе: латчи от boot-init S11 больше не считаются «свежим edge», self-trigger через 16 с после boot исключён. |
| 2 | `Source/LontiumRecoverer.cpp` (`PulseResetAndReinitAll`) | Две фазы заменены per-chip `Init(_edid)` в порядке устройств — ровно one-shot-последовательность `WorkInit`, проверенная полем. Heartbeat/bookkeeping/try-catch/per-chip изоляция сохранены. Через это идут и `CleanSourceRelock`, и эскалации hard-reset. |
| 3 | `Source/LontiumDevice.cpp`, `Include/LontiumDevice.h` | Удалён `RebuildVideoPath` — мёртвый код после п. 2. |

Поведение, которое **не** меняется: регистры/тайминги/пороги/debounce/
severity/exit-коды/rate-limit/heartbeat/per-chip изоляция; `CleanSourceRelock`
остаётся blank 4→2 с→0→2 с → `PulseResetAndReinitAll` → финальный
`ClearEventLatches` (он по-прежнему нужен: HPD-цикл чипа B после init чипа A
снова поднимает латчи A).

## 4. Верификация

Локально (выполнено):
- debug/release/aarch64 сборки — чисто;
- host-тесты — **354 assertions / 96 test cases, все пройдены**;
- `sh -n` по скриптам — OK; `git diff --check` — чисто.

На плате (ожидает явного разрешения на деплой):
1. Атомарный деплой нового `lontium-config` (S11/watchdog без изменений).
2. Reboot.
3. Критерии: оба экрана физически работают сразу после boot; в
   `lontium-recover.log` **нет** `clean source re-lock` в первые ~60 с;
   `--check` обоих OK; процессы/recoverer/watchdog живы; heartbeat свежий.

## 5. Опечатка 0x43/0x44 (находка пользователя, 2026-12-23 вечер)

В оригинальном `LvdsInit` (committed HEAD, `Source/LontiumDevice.cpp` :111–113,
перенос 1:1 из handwritten-референса) опрашивался `0x43 & 0x80` с комментарием
`// Hdmi-Rx-Is-Stable` — а реальный Hdmi-Rx-Is-Stable это `0x44 & 0x08`.
Регистр `0x44` в гейте init **не опрашивался вовсе**; «стабильность» фактически
проверялась по биту активности TMDS-часа. Итог: TX-конфигурация могла писаться
до реальной стабилизации RX — прямой механизм «locked, но мёртв» для старых
сборок. Исправлено пользователем в ветке `origin/handwritten_code`
(коммит `a12aa0d5`): теперь опрашиваются все три — `0x43&0x80`, `0x44&0x08`,
`0x13&0x01`.

В **рабочем дереве cppLontium этой опечатки уже нет**: единый гейт
(аудит 2026-12-23, Task 2) вносит `0x44.3` в обязательную часть гейта:
`LontiumDevice.cpp:933` — `0x43&0x80` (ClkDet, первый гейт);
`LontiumDevice.cpp:813–814` — `StableGate`: `0x44&0x08` (FreqStatus::ClkStable)
и `0x13&0x01` (HsyncDet::Detected), 4 последовательных опроса. Деплоенный
1.3.6 (12:58) собран из этого дерева — на плате `0x44` опрашивается.
Следовательно опечатка **не объясняет** boot-инцидент этого дня (binary уже
с `0x44` в гейте); он объясняется self-trigger + двухфазной пересборкой
(раздел 3). Опечатка объясняет класс «locked, но мёртв» в старых сборках
(HEAD) и в handwritten-референсе до `a12aa0d5`.

Полная по-регистрационная сверка исправленного handwritten-референса и
рабочего дерева: гейты (0x43/0x44/0x13), `RxReset` (6 стадий, `0x0E`/`0x09`
постадийно), surgical-kick (`0x0E` FD→FF), EDID (`0x8E=0x07 → 0x8F → 0x90 →
0x8E=0x02`), HPD (`0x80:0x06` bit3), ColorConfig (`0x07=0x8C/0x80`, `0x52`,
`0x53=0x40|mode`), LVDS-TX (`0x59`, `0x5F`, `0x8B=0x90`, `0xA0` двухэтапно
`0x58→0x18`, `0xA1=0xB0`, `0xA2=0x10`, `0xB0–B4=0x66`, `0xB5–BF`,
`0xBA=0xC0=0x18`, `0x5C`) — всё совпадает. Намеренные отклонения:
`0x4C/0x4D=0xFF` (аудио→GPIO), `0x04` (наши clock-gate `0xE2` против
референсных `0xF2`/`0xE7`), один `0xA8=0x00` вместо `0x07→0x00`, bounded-
выносы вместо бесконечных циклов, 4-кратное требование в гейте, SPDIF off.

## 6. Остальные наблюдения (не блокируют фикс)

- `hdmi-switch` и `SetFbBlank` при живом weston бесполезны; полезны только
  до старта weston. Оставить как есть (вредных не бывают), но документация
  («режет HDMI») теперь точная: режет только до появления DRM-master'а.
- Двухфазный порядок «как у референсной прошивки» (Task 4) на нашей плате
  даёт «locked, но мёртв» — референс, evidently, отличается деталями
  (гейт/тайминги). Вернуться к сравнению с референсом можно отдельно,
  когда появится возможность A/B на плате.
