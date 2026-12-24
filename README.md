# cppLontium

`lontium-config` is a userspace C++ tool for configuring and monitoring **Lontium LT8619C** HDMI-to-dual-LVDS receiver chips. It is not a kernel module: it drives the chips directly over I2C from userspace.

The tool runs on the **RK3568** board (aarch64, Cortex-A55). The target boards carry two LT8619C chips on `/dev/i2c-2` and `/dev/i2c-4` (I2C address `0x32`), each converting one HDMI input to a dual-LVDS panel.

The code is `main.cpp` plus `Source/` and `Include/` (~7k lines including the named register map and comments). The register map lives in `Include/Lt8619c.h` (register banks `0x60`/`0x80`, selected through the `0xFF` bank register).

## How it works

The tool is built from three layers:

- **`LontiumDevice`** — driver for one chip. It implements the full configuration sequence (EDID shadow load, receiver soft reset, LVDS PLL and TX-lane setup, output lock detection, sync-polarity alignment, color-space conversion) following the vendor SDK. Register access is NACK-tolerant, and a cross-process per-chip lock serializes access because the bank selector is shared chip state.
- **Health engine** (`LontiumHealth`) — reads a 65-register snapshot of the health-relevant registers (51 in bank `0x60`, 14 in bank `0x80`) and evaluates it against a set of debounced checks (`C01`–`C61`): chip ID, input signal, RX/LVDS PLL lock, VCO drift, video liveness, sticky event latches, format changes and configuration invariants. Each check yields a finding with a severity (`log` / `warn` / `degraded` / `recover`).
- **`LontiumRecoverer`** — the resident monitor. It polls each chip every 500 ms and drives the recovery ladder (below) when a link degrades.

To keep the I2C load low (a loaded bus returns bit-flipped replies), the resident poll reads only a 20-register *Fast* tier every cycle, a 5-register *Medium* tier every 5 s, and a 40-register *Slow* tier every 10 s, merging each tier into a cached snapshot — about 23 reads per cycle instead of 65. One-shot diagnostics (`--check` / `--info` / `--test` / `--dump`) read every register 2-of-3 verified to reject bit-flipped values.

## Modes

| Mode    | Flag                 | What it does                                                                                                                          | Exit codes                             |
| ------- | -------------------- | ------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------- |
| init         | (default)             | Pulses the reset GPIO low for 250 ms, then runs the full configuration on each chip.                                                                                  | 0 ok · 1 init error · 2 no LVDS lock   |
| info         | `-i, --info`          | Prints the measured video timing and link state.                                                                                                                      | 0 ok · 1 error                         |
| check        | `-c, --check`         | One-shot health check, reporting the live resolution.                                                                                                                 | 0 healthy · 1 degraded · 2 unreachable |
| test         | `--test quick\|deep`  | Self test. `quick` is read-only (chip ID, invariants, EDID shadow); `deep` adds the pattern generator, an EQ sweep and a PLL re-lock.                                 | 0 pass · 1 fail · 2 unreachable        |
| dump         | `-d, --dump`          | Prints the raw health registers, the decoded timing and the active findings.                                                                                          | 0 ok · 1 error                         |
| recover      | `-r, --recover`       | Runs as a resident monitor and recovers degraded links automatically.                                                                                                 | 0 ok · 1 error                         |
| recover-once | `--recover-once`      | One-shot chip-side re-init (RxReset + LVDS init) without HPD, EDID or the reset GPIO.                                                                                 | 0 lock reached · 1 error/no lock       |
| version      | `--version`           | Prints the version and build stamp.                                                                                                                                   | 0                                      |

## Recovery ladder

The recoverer reacts to a degraded or lost link in stages, escalating only when a cheaper step does not heal it:

1. **Soft RX re-lock** — on a lock loss while the input TMDS clock is present, it resets the RX side only (no HPD cycle, no config rewrite; the panel keeps displaying). Two consecutive misses escalate.
2. **Full link recovery** — receiver reset, LVDS re-init, lock detection, sync/color re-apply.
3. **HPD/EDID re-negotiation** — after 3 consecutive failed recoveries, the EDID is re-offered through a full HPD cycle so a lost source re-detects the sink.
4. **GPIO hard reset** — after 3 failed re-negotiations, a pulse on the shared reset pin resets *all* chips and re-initializes every one (the pin is shared). Hard resets are at least 30 s apart.

A link that is chronically degraded but still transporting video (RX and LVDS locked) is left running rather than reset in a loop; once the degradation persists for ~60 s it escalates to the hard reset. A fully silent chip (all reads NACKed for 5 s) meets a reset pulse plus a full re-init. A fresh sticky loss-latch edge (a lock-loss event since the last re-init) on a link that reads locked triggers a **clean source re-lock**: the HDMI output is cut via the framebuffer blank, restored, and every chip gets the reset pulse plus a full re-init — the only field-verified cure for "locked but dead" (all lock bits up, panel black, config invariants clean). Every recovery is rate-limited (`--recover-max` per `--recover-window`, 5 s minimum gap) and is verified afterwards: the configuration invariants are read back and the EDID shadow is compared.

Each poll cycle rewrites a heartbeat file (epoch + per-chip state) so an external supervisor can notice a crashed or hung recoverer.

## CLI

```text
lontium-config --dev=/dev/i2c-2 --dev=/dev/i2c-4 [options]
```

`--dev` is required; pass it once per chip.

| Option             | Default                              | Meaning                                                                         |
| ------------------ | ------------------------------------ | ------------------------------------------------------------------------------- |
| `--dev`            | —                                    | I2C device path (repeat per chip)                                               |
| `--reset-pin`      | `154`                                | GPIO pin for the chip reset                                                     |
| `--edid`           | `1920x1080`                          | EDID to program: `1920x1080` or `1024x768`                                      |
| `--recover-window` | `10`                                 | Recovery rate-limit window (seconds)                                            |
| `--recover-max`    | `3`                                  | Max recoveries per chip per window                                              |
| `--heartbeat`      | `/var/run/lontium-recover.heartbeat` | Heartbeat file for `--recover`                                                  |
| `--mapping`        | `vesa`                               | LVDS mapping: `vesa` or `jeida`                                                 |
| `--color-depth`    | `8`                                  | Color depth: `6` or `8`                                                         |
| `--output`         | `on`                                 | LVDS output enable: `on` or `off`                                               |
| `--cp-mode`        | `hdtv`                               | Color-space conversion: `sdtv` / `sdpc` / `hdtv` / `hdpc`                       |
| `--channel-width`  | `dual`                               | LVDS channel width: `single` or `dual`                                          |
| `--sync`           | `sync`                               | Sync mode: `de` or `sync` (sync-on-data)                                        |
| `--sync-polarity`  | `keep`                               | Output sync polarity: `keep` (pass input through) or `auto` (force active-high) |
| `--cd-swap`        | `off`                                | Swap the C/D LVDS ports                                                         |
| `--rb-swap`        | `off`                                | Swap red and blue                                                               |

## Building

The production binary is a stripped aarch64 ELF, built with the in-tree Arm GNU toolchain:

```sh
cmake -B build-aarch64 -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=Toolchains/aarch64-toolchain.cmake \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-aarch64
```

The `Toolchains/` directory (Arm GNU Toolchain 15.3 and the local `aarch64-toolchain.cmake` file) is not tracked in git. A native host build works without the toolchain file. The health engine and other pure-logic pieces are covered by host unit tests in `Tests/`.

## Scope

The tool targets a fixed hardware configuration:

- LVDS output only; resolutions `1920x1080` and `1024x768`
- No audio, no HDCP (protected sources show a black screen by design), no chip GPIO control beyond the reset pin
- Board: 25 MHz crystal, 2 kΩ REXT on pin 16, chip reset on GPIO 154
