#!/bin/sh
#
# weston-watchdog: keep the display stack alive.
#
# Every CHECK_SECS seconds:
#
#   1. liveness: weston missing for MISSING_CHECKS consecutive checks
#      -> restart weston; the app (WATCHDOG_APP_PROCS) missing while
#      weston is up for APP_MISSING_CHECKS checks -> restart weston
#      (a cold boot legitimately takes the app up to 150 s to come up);
#   2. signal: the chips report no RX lock (lontium-config --check)
#      for SIGNAL_SECS while weston is running -> restart weston
#      (the compositor stopped scanning out, e.g. a GL fault after
#      a GPU spike). --check is run with CHECK_TIMEOUT so a hung
#      recoverer holding the 1.3.4+ per-chip flock cannot block the
#      watchdog itself; other chip DEGRADED states are logged only;
#   3. (DISABLED, MAX_HOURS=0) safety net: weston running continuously
#      for MAX_HOURS -> restart weston. Disabled on purpose (04.12): a
#      scheduled restart is a visible app disruption (the app takes
#      1-2.5 min to come back) and is not acceptable for the route
#      display; the other triggers cover the observed failure modes;
#   4. recoverer heartbeat stale: the lontium recoverer is HUNG
#      (alive but stuck, e.g. in a blocking I2C call) -> kill the
#      recoverer only (the S11 supervisor loop restarts it); weston
#      and the apps are untouched;
#   5. recoverer missing for RECOVERER_MISSING_CHECKS checks (the S11
#      supervisor loop died too) -> restart the S11 init script.
#
# "Restart weston" = kill weston; the /opt/bin/start supervisor loop
# brings the stack back within a couple of seconds. The watchdog is
# not in that loop's killall list, so weston restarts leave it running.
#
# Logging (the log is the unattended/overnight timeline):
#   WATCHDOG started ...  once, at startup (also the boot marker)
#   STATE: ...            every STATE_EVERY ticks: full stack snapshot
#   WARN: ...             each missed check while a problem builds up
#   OK: ...               the problem healed before it became an action
#   ACTION: ...           what the watchdog did and why
#   cooldown: ...         the quiet period after an action
#
# Required environment:
#   WATCHDOG_APP_PROCS  space-separated app process names
#
# The variable comes from the app env file, sourced here (the watchdog
# may be started by a system-level init script that does not source it).
#
set -u

LOG="/opt/log/weston-watchdog.log"
mkdir -p /opt/log 2>/dev/null || true
CHECK_SECS=15
MISSING_CHECKS=3
APP_MISSING_CHECKS=10
SIGNAL_SECS=60
# 0 = disabled: no scheduled restarts (04.12). A periodic restart is a
# visible app disruption (1-2.5 min without content) - not acceptable
# for the route display. Set >0 only where a maintenance window exists.
MAX_HOURS=0
COOLDOWN_SECS=90
HB_FILE="/var/run/lontium-recover.heartbeat"
HB_STALE_SECS=90
CHECK_TIMEOUT=25 # hard limit for one --check run (s): two devices settle <=5 s each
RECOVERER_MISSING_CHECKS=8 # 8 x 15 s = 120 s absent recoverer -> restart S11
S11_SCRIPT="/etc/init.d/S11lontium-config"
START_SCRIPT="/opt/bin/start"
STATE_EVERY=20   # STATE line every 20 ticks (20 x 15 s = 5 min)
# Resident recoverer only: "--recover-once" must not look like a running
# recoverer (heartbeat/missing checks and pkill would otherwise target it).
RECOVERER_RE='lontium-config.*--recover( |$)'

[ -f /opt/bin/env ] && . /opt/bin/env

APP_PROCS="${WATCHDOG_APP_PROCS:?WATCHDOG_APP_PROCS is not set (check /opt/bin/env)}"

log() { echo "$(date '+%m-%d %H:%M:%S') $*" >> "$LOG"; }

# Escape a pgrep -f basic/ERE pattern (process names may contain '.').
re_escape() {
    printf '%s' "$1" | sed 's/[][\\.^$*+?(){}|]/\\&/g'
}

# Process start time in clock ticks since boot. Field 22 of /proc/<pid>/stat,
# parsed after the final ')' so a comm containing spaces cannot shift fields.
proc_start_ticks() {
    sed 's/^.*) //' "/proc/$1/stat" 2>/dev/null | awk '{print $20}'
}

# True while <pid> exists and is not a zombie. kill -0 succeeds for a
# zombie, which can persist if the parent shell has not reaped it.
pid_running() {
    kill -0 "$1" 2>/dev/null || return 1
    [ "$(sed 's/^.*) //' "/proc/$1/stat" 2>/dev/null | awk '{print $1}')" = "Z" ] && return 1
    return 0
}

# <pid> -> process age in seconds ("?" if the process is gone)
proc_age_s() {
    s=$(proc_start_ticks "$1")
    [ -n "$s" ] || { echo "?"; return 0; }
    awk -v s="$s" -v hz="$(getconf CLK_TCK)" \
        'NR == 1 { print int(($1 * hz - s) / hz) }' /proc/uptime
}

# seconds -> "1d2h" / "3h12m" / "45m" / "30s" / "?"
fmt_s() {
    case "$1" in
        "" | "?") echo "?" ;;
        *) awk -v t="$1" 'BEGIN {
               d = int(t / 86400); h = int(t / 3600) % 24;
               m = int(t / 60) % 60; s = t % 60;
               if (d > 0)      print d "d" h "h";
               else if (h > 0) print h "h" m "m";
               else if (m > 0) print m "m" s "s";
               else            print s "s";
           }' ;;
    esac
}

# First matching app pid (any of WATCHDOG_APP_PROCS)
app_pid() {
    for p in $APP_PROCS; do
        a=$(pgrep -f "$(re_escape "$p")" 2>/dev/null | head -1)
        [ -n "$a" ] && { echo "$a"; return 0; }
    done
    return 1
}

# Run --check with a hard timeout. 1.3.4+ holds a per-chip cross-process
# flock during every bank-scoped operation; if the recoverer is wedged
# while holding it, a bare lontium-config --check would block forever and
# the watchdog would stop checking both weston and the heartbeat.
# Sets CHECK_OUT and returns lontium-config's status (0 ok / 1 degraded /
# 2 unreachable), or 124 on timeout.
run_check() {
    CHECK_OUT=""
    if command -v timeout >/dev/null 2>&1; then
        CHECK_OUT=$(timeout "$CHECK_TIMEOUT" lontium-config --dev /dev/i2c-2 --dev /dev/i2c-4 --check 2>&1)
        return $?
    fi
    # No timeout applet (BusyBox may omit it): poll the child ourselves.
    CHECK_TMP="/tmp/weston-watchdog-check.$$"
    lontium-config --dev /dev/i2c-2 --dev /dev/i2c-4 --check >"$CHECK_TMP" 2>&1 &
    cpid=$!
    waited=0
    timedout=0
    while pid_running "$cpid"; do
        if [ "$waited" -ge "$CHECK_TIMEOUT" ]; then
            timedout=1
            kill "$cpid" 2>/dev/null
            sleep 1
            kill -9 "$cpid" 2>/dev/null
            break
        fi
        sleep 1
        waited=$((waited + 1))
    done
    wait "$cpid" 2>/dev/null
    rc=$?
    CHECK_OUT=$(cat "$CHECK_TMP" 2>/dev/null)
    rm -f "$CHECK_TMP"
    if [ "$timedout" -eq 1 ]; then
        return 124
    fi
    return "$rc"
}

# First heartbeat field if it is a non-empty integer, else empty.
read_hb_ts() {
    v=$(cut -d' ' -f1 "$HB_FILE" 2>/dev/null)
    case "$v" in
        '' | *[!0-9]*) echo "" ;;
        *) echo "$v" ;;
    esac
}

# One-line snapshot of the whole display stack
state_line() {
    st="STATE: sys=$(fmt_s "$(awk '{print int($1)}' /proc/uptime)")"
    st="$st load=$(awk '{print $1}' /proc/loadavg)"
    wp2=$(pgrep -x weston 2>/dev/null | head -1)
    if [ -n "$wp2" ]; then
        st="$st weston=${wp2}($(fmt_s "$(proc_age_s "$wp2")"))"
    else
        st="$st weston=-"
    fi
    ap2=$(app_pid)
    if [ -n "$ap2" ]; then
        st="$st app=${ap2}($(fmt_s "$(proc_age_s "$ap2")"))"
    else
        st="$st app=-"
    fi
    rp2=$(pgrep -f "$RECOVERER_RE" 2>/dev/null | head -1)
    if [ -n "$rp2" ]; then
        st="$st recoverer=${rp2}"
    else
        st="$st recoverer=-"
    fi
    run_check >/dev/null 2>&1
    case $? in
        0) st="$st check=ok" ;;
        124 | 137 | 143) st="$st check=TIMEOUT" ;;
        *) st="$st check=FAIL" ;;
    esac
    if [ -f "$HB_FILE" ]; then
        hb2=$(read_hb_ts)
        if [ -n "$hb2" ]; then
            st="$st hb=$(( $(date +%s) - hb2 ))s"
        else
            st="$st hb=?"
        fi
    else
        st="$st hb=none"
    fi
    echo "$st"
}

log "WATCHDOG started (pid $$, app=[$APP_PROCS], weston ${MISSING_CHECKS}x${CHECK_SECS}s, app ${APP_MISSING_CHECKS}x${CHECK_SECS}s, signal ${SIGNAL_SECS}s, max ${MAX_HOURS}h, hb ${HB_STALE_SECS}s)"
log "$(state_line)"

# Weston uptime in whole hours: system uptime minus the process start
# time (/proc/<pid>/stat field 22, clock ticks since boot).
weston_uptime_hours() {
    s=$(proc_start_ticks "$1")
    [ -n "$s" ] || return 1
    awk -v s="$s" -v hz="$(getconf CLK_TCK)" \
        'NR == 1 { print int(($1 * hz - s) / hz / 3600) }' /proc/uptime
}

# pgrep -f (full command line), NOT pgrep -x: the kernel truncates the
# process name to 15 chars, so -x never matches a longer name
# (Swop.MV.Backend.Service -> comm "Swop.MV.Backend"). Field-verified
# 03.12: -x made the watchdog permanently blind to the app and it killed
# the display stack every ~4 min.
app_running() {
    for p in $APP_PROCS; do
        pgrep -f "$(re_escape "$p")" >/dev/null 2>&1 && return 0
    done
    return 1
}

restart_weston() {
    wpid=$(pgrep -x weston 2>/dev/null | head -1)
    log "ACTION: restart weston ($1)"
    if [ -n "$wpid" ]; then
        kill "$wpid" 2>/dev/null
    else
        nohup "$START_SCRIPT" >/dev/null 2>&1 &
    fi
    # Cooldown: give the supervisor loop time to bring the stack back.
    log "cooldown: ${COOLDOWN_SECS} s"
    sleep "$COOLDOWN_SECS"
}

missing=0
appmiss=0
nosig=0
recmiss=0
tick=0
while :; do
    reason=""
    wpid=$(pgrep -x weston 2>/dev/null | head -1)

    # 1. liveness. Weston missing = the stack is down: act fast.
    #    App-only missing = it may still be starting: longer grace.
    #    Every missed check is logged (WARN), the healing one too (OK):
    #    in the morning the log says exactly when a problem started.
    if [ -z "$wpid" ]; then
        # The app-missing streak is only meaningful while weston runs; after
        # a weston restart the app gets the full grace period again.
        appmiss=0
        missing=$((missing + 1))
        log "WARN: weston missing ($missing/$MISSING_CHECKS)"
        if [ "$missing" -ge "$MISSING_CHECKS" ]; then
            reason="weston missing x$missing"
        fi
    elif ! app_running; then
        if [ "$missing" -gt 0 ]; then
            log "OK: weston back (after $missing missing check(s))"
            missing=0
        fi
        appmiss=$((appmiss + 1))
        log "WARN: app missing ($appmiss/$APP_MISSING_CHECKS)"
        if [ "$appmiss" -ge "$APP_MISSING_CHECKS" ]; then
            reason="app missing x$appmiss"
        fi
    else
        [ "$missing" -gt 0 ] && log "OK: weston back (after $missing missing check(s))"
        [ "$appmiss" -gt 0 ] && log "OK: app back (after $appmiss missing check(s))"
        missing=0
        appmiss=0
    fi

    # 2. chip RX lock while weston is running
    if [ -z "$reason" ] && [ -n "$wpid" ]; then
        run_check
        check_rc=$?
        check_out=$CHECK_OUT
        if [ "$check_rc" -eq 0 ]; then
            [ "$nosig" -gt 0 ] && log "OK: chip lock back (after $nosig failed check(s))"
            nosig=0
        elif [ "$check_rc" -eq 124 ] || [ "$check_rc" -eq 137 ] || [ "$check_rc" -eq 143 ]; then
            # Usually a wedged recoverer holding the per-chip flock; the
            # heartbeat trigger below will restart the recoverer. Do not
            # mistake this for a lost chip lock and do not restart weston.
            # 137/143 cover BusyBox timeout returning 128+signal instead of
            # GNU timeout's 124.
            nosig=0
            log "WARN: lontium-config --check timed out after ${CHECK_TIMEOUT}s (recoverer busy/hung?)"
        else
            case "$check_out" in
                *no\ RX\ lock* | *failed\ reads* | *UNREACHABLE*)
                    nosig=$((nosig + 1))
                    log "WARN: no chip lock ($nosig)"
                    if [ $((nosig * CHECK_SECS)) -ge "$SIGNAL_SECS" ]; then
                        reason="no chip lock x${nosig}"
                    fi
                    ;;
                *no\ LVDS\ TX\ lock*)
                    # 1.3.5: RX is healthy, the LVDS TX side is not locked.
                    # C21 is Warn-only (the lock bit is field-unreliable) and
                    # restarting weston cannot fix the output stage, so leave
                    # weston untouched and log the actual check output.
                    nosig=0
                    summary=$(printf '%s' "$check_out" | tr '\n' ' ')
                    log "WARN: no LVDS TX lock (weston untouched, recoverer owns config escalation): $summary"
                    ;;
                *)
                    # RX is locked but some other chip check is DEGRADED
                    # (C13/C17/C23/C50/...), or the check command itself
                    # failed: weston is not the cause. Drop any partial
                    # no-RX-lock streak and log the real check output.
                    nosig=0
                    summary=$(printf '%s' "$check_out" | tr '\n' ' ')
                    log "WARN: chip degraded with RX lock (weston untouched): $summary"
                    ;;
            esac
        fi
    fi

    # 3. max-uptime safety net (skipped when MAX_HOURS=0)
    if [ -z "$reason" ] && [ -n "$wpid" ] && [ "$MAX_HOURS" -gt 0 ]; then
        if up=$(weston_uptime_hours "$wpid"); then
            # Implausible value: do not act on a bad measurement.
            if [ "$up" -ge "$MAX_HOURS" ] && [ "$up" -lt 100000 ]; then
                reason="weston uptime ${up}h >= ${MAX_HOURS}h"
            fi
        fi
    fi

    # 4. recoverer heartbeat stale (hung, not dead)
    if [ -z "$reason" ]; then
        rp=$(pgrep -f "$RECOVERER_RE" 2>/dev/null | head -1)
        hb_bad=""
        if [ -f "$HB_FILE" ]; then
            hb_ts=$(read_hb_ts)
            if [ -z "$hb_ts" ]; then
                # The recoverer truncates and rewrites the file every
                # 500 ms; retry once before treating it as unreadable.
                sleep 1
                hb_ts=$(read_hb_ts)
            fi
            if [ -n "$hb_ts" ]; then
                hb_age=$(( $(date +%s) - hb_ts ))
                if [ "$hb_age" -gt "$HB_STALE_SECS" ]; then
                    reason="recoverer heartbeat stale ${hb_age}s"
                fi
            else
                hb_bad="unreadable"
            fi
        else
            hb_bad="missing"
        fi
        # No usable heartbeat yet: act only if a recoverer process is
        # actually alive longer than HB_STALE_SECS (hung during startup,
        # before its first poll cycle). If none is running, the S11
        # supervisor owns the restart.
        if [ -z "$reason" ] && [ -n "$hb_bad" ] && [ -n "$rp" ]; then
            rpage=$(proc_age_s "$rp")
            case "$rpage" in
                '' | '?') ;;
                *)
                    if [ "$rpage" -gt "$HB_STALE_SECS" ]; then
                        reason="recoverer heartbeat ${hb_bad} for ${rpage}s"
                    fi
                    ;;
            esac
        fi
    fi

    # 5. recoverer missing entirely (dead, not hung): the S11 supervisor
    # loop that normally restarts it is also gone or broken. Debounce so the
    # supervisor's normal 2 s restart gap never triggers it.
    if [ -z "$reason" ] && [ -n "$wpid" ]; then
        rp=$(pgrep -f "$RECOVERER_RE" 2>/dev/null | head -1)
        if [ -n "$rp" ]; then
            [ "$recmiss" -gt 0 ] && log "OK: recoverer back (after $recmiss missing check(s))"
            recmiss=0
        else
            recmiss=$((recmiss + 1))
            log "WARN: recoverer missing ($recmiss/$RECOVERER_MISSING_CHECKS)"
            if [ "$recmiss" -ge "$RECOVERER_MISSING_CHECKS" ]; then
                reason="recoverer missing x$recmiss"
            fi
        fi
    fi

    if [ -n "$reason" ]; then
        case "$reason" in
            "recoverer heartbeat"*)
                # Kill the recoverer only: the S11 supervisor loop
                # restarts it within ~2 s. Weston and the apps are
                # untouched.
                log "ACTION: restart recoverer ($reason)"
                pkill -f "$RECOVERER_RE" 2>/dev/null
                # Do not judge the restarted instance by the old timestamp.
                rm -f "$HB_FILE"
                ;;
            "recoverer missing"*)
                # No recoverer and no working supervisor: restart the S11
                # init script (it starts init, then the supervised loop).
                log "ACTION: restart lontium supervisor ($reason)"
                pkill -f '^(/bin/sh )?([^ ]*/)?S11lontium-config start' 2>/dev/null
                pkill -f "$RECOVERER_RE" 2>/dev/null
                rm -f "$HB_FILE"
                sleep 1
                if [ -x "$S11_SCRIPT" ]; then
                    "$S11_SCRIPT" start </dev/null >/dev/null 2>&1 &
                else
                    log "ERROR: $S11_SCRIPT is not executable; cannot restart recoverer"
                fi
                log "cooldown: ${COOLDOWN_SECS} s"
                sleep "$COOLDOWN_SECS"
                ;;
            *)
                restart_weston "$reason"
                ;;
        esac
        missing=0
        appmiss=0
        nosig=0
        recmiss=0
    fi

    tick=$((tick + 1))
    [ $((tick % STATE_EVERY)) -eq 0 ] && log "$(state_line)"

    sleep "$CHECK_SECS"
done
