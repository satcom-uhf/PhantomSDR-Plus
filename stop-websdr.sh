#!/bin/bash
# ─────────────────────────────────────────────────────────────────────────────
#  PhantomSDR-Plus  –  stop-websdr.sh
#  Universal stop for the server started by ANY of the start-*.sh scripts
#  (rx888mk2 / airspyhf / rtl / rsp1a / rsp1a-soapymiri / rsp1a-mirisdr /
#  fobos / fobos-hf / hackrf) — one shared
#  stop for all receivers.
#
#  Usage:
#    ./stop-websdr.sh            stop EVERY receiver of this installation
#    ./stop-websdr.sh main       stop only the main receiver (started without
#                                INSTANCE=…), leaving any other one running
#    ./stop-websdr.sh vhf        stop only the receiver started with INSTANCE=vhf
#
#  Stops a launcher still running from an earlier start and the watchdog FIRST
#  (so nothing can auto-restart), then the receiver and server processes, the
#  log mirrors (tail) and anything else still holding the watchdog lock, and
#  says what — if anything — is left. Self-contained: no absolute or user paths.
# ─────────────────────────────────────────────────────────────────────────────

PHANTOMDIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

TARGET="${1:-}"
case "$TARGET" in
    ""|all) TARGET="" ;;
    -h|--help)
        echo "usage: $(basename "$0") [instance]   (no instance = stop every receiver)"
        exit 0 ;;
    *[!A-Za-z0-9_-]*)
        echo "usage: $(basename "$0") [instance]   (no instance = stop every receiver)" >&2
        exit 1 ;;
esac

# Never touch ourselves or whoever called us: a start-*.sh runs this script
# before it starts, and start-all.sh runs those launchers.
PROTECT=" $$ "
p=$PPID
while [ -n "$p" ] && [ "$p" -gt 1 ] 2>/dev/null; do
    PROTECT="$PROTECT$p "
    p=$(ps -o ppid= -p "$p" 2>/dev/null | tr -d ' ')
done

# Which instance a process belongs to: the start-*.sh scripts export
# PHANTOMSDR_INSTANCE to everything they start. No tag means it was started
# before instances existed (or by hand), which counts as the main receiver.
# A launcher itself only carries the INSTANCE=… it was started with (it sets
# the tags for its children), so that counts too.
instance_of() {
    local env v
    env=$(tr '\0' '\n' < "/proc/$1/environ" 2>/dev/null)
    v=$(sed -n 's/^PHANTOMSDR_INSTANCE=//p' <<< "$env")
    [ -z "$v" ] && v=$(sed -n 's/^INSTANCE=//p' <<< "$env")
    [ "$v" = "main" ] && v=""
    echo "${v:-main}"
}

# Which installation: a second copy of PhantomSDR-Plus on this computer (a test
# tree, another station) may use the same instance names, and its receivers
# are none of this script's business. No tag = started before the tag existed.
tree_of() {
    tr '\0' '\n' < "/proc/$1/environ" 2>/dev/null | sed -n 's/^PHANTOMSDR_TREE=//p'
}

# Print each given PID that belongs to this installation and the target.
select_pids() {
    local pid tree
    for pid in "$@"; do
        case "$PROTECT" in *" $pid "*) continue ;; esac
        tree="$(tree_of "$pid")"
        [ -z "$tree" ] || [ "$tree" = "$PHANTOMDIR" ] || continue
        if [ -z "$TARGET" ] || [ "$(instance_of "$pid")" = "$TARGET" ]; then
            echo "$pid"
        fi
    done
}

# SIGKILL each given PID of this installation that belongs to the target.
kill_selected() {
    local pid
    for pid in $(select_pids "$@"); do
        kill -9 "$pid" 2>/dev/null
    done
}

kill_name() {
    # shellcheck disable=SC2046
    kill_selected $(pgrep -x "$1" 2>/dev/null)
}

# The receiver programs, writer first: killing the reader (spectrumserver)
# first would hand the writer a Broken-Pipe panic on the FIFO. cf32_to_real
# sits between rx_sdr and the FIFO on the Fobos HF path; miri_sdr is the
# libmirisdr test tool, which holds an RSP1A just like rx_sdr does.
WRITERS="rx888_stream rx_sdr miri_sdr rtl_sdr hackrf_transfer cf32_to_real"

watchdog_pids() {
    # Anchored to the end of the command line so it matches only the real
    # "…start-<rx>.sh --watchdog" process (and its subshells), never a launcher
    # or an unrelated shell that merely mentions the string.
    # shellcheck disable=SC2046
    select_pids $(pgrep -f "start-[^ /]*\.sh --watchdog$" 2>/dev/null)
}

launcher_pids() {
    # A launcher (bash start-<rx>.sh [start|restart|-q]) still in its start-up
    # wait from an earlier run could spawn a fresh watchdog behind our back.
    # Only bash/sh running the script count, never an editor that has it open.
    # start-all.sh is spared unless every receiver is being stopped.
    local pid script
    for pid in $(pgrep -f "^(/usr)?(/bin/)?(ba)?sh [^ ]*start-[^ /]*\.sh( (start|restart|-q|--quiet))?$" 2>/dev/null); do
        script=$(tr '\0' '\n' < "/proc/$pid/cmdline" 2>/dev/null | sed -n 2p)
        [ -n "$TARGET" ] && [ "${script##*/}" = "start-all.sh" ] && continue
        # Only launchers of this installation (a launcher has no tree tag yet).
        case "$script" in /*) ;; *) script="$(readlink "/proc/$pid/cwd")/$script" ;; esac
        [ "$(cd "$(dirname "$script")" 2>/dev/null && pwd -P)" = "$(cd "$PHANTOMDIR" && pwd -P)" ] || continue
        echo "$pid"
    done | { mapfile -t l; select_pids "${l[@]}"; }
}

tail_pids() {
    # The log mirror of a launcher, or a tail -f started in this folder: any
    # tail following a file of this installation. Also the tee that copies
    # spectrumserver's output into spectrumserver.log, should it outlive it.
    local pid
    for pid in $(pgrep -x tail 2>/dev/null) $(pgrep -x tee 2>/dev/null); do
        if tr '\0' ' ' < "/proc/$pid/cmdline" 2>/dev/null | grep -qF "$PHANTOMDIR/" \
           || [ "$(readlink "/proc/$pid/cwd" 2>/dev/null)" = "$PHANTOMDIR" ]; then
            echo "$pid"
        fi
    done | { mapfile -t l; select_pids "${l[@]}"; }
}

lock_files() {
    if [ -z "$TARGET" ]; then
        ls "$PHANTOMDIR"/.watchdog*.lock 2>/dev/null
    elif [ "$TARGET" = "main" ]; then
        ls "$PHANTOMDIR/.watchdog.lock" 2>/dev/null
    else
        ls "$PHANTOMDIR/.watchdog-$TARGET.lock" 2>/dev/null
    fi
}

lock_holder_pids() {
    # Whatever still holds a watchdog lock keeps the next watchdog from
    # starting (it exits as "already running"), so it has to go too.
    local f
    for f in $(lock_files); do
        fuser "$f" 2>/dev/null
    done | tr -s ' ' '\n' | grep -E '^[0-9]+$' | sort -u | { mapfile -t l; select_pids "${l[@]}"; }
}

# 1) Earlier launchers and the watchdog, so nothing can restart what we stop.
#    Repeated a few times: a launcher killed in the middle of starting one may
#    just have spawned it.
# shellcheck disable=SC2046
kill_selected $(launcher_pids)
for i in 1 2 3 4 5; do
    w=$(watchdog_pids)
    [ -z "$w" ] && break
    # shellcheck disable=SC2086
    kill_selected $w
    sleep 1
done

# 2) The receivers, writer before reader.
for n in $WRITERS; do kill_name "$n"; done
sleep 1
kill_name spectrumserver

# 3) The RADE sidecar and any lpcnet_demo child it spawned, and the DRM helper
#    with its decoders. They belong to the main receiver, so stopping another
#    instance leaves them alone. Harmless when they were never started.
if [ -z "$TARGET" ] || [ "$TARGET" = "main" ]; then
    # shellcheck disable=SC2046
    kill_selected $(pgrep -f "rade_helper\.py" 2>/dev/null) $(pgrep -x lpcnet_demo 2>/dev/null) \
                  $(pgrep -f "autorun/drm-helper\.js" 2>/dev/null) $(pgrep -f "drm/bin/ubersdr-drm" 2>/dev/null)
fi

# 4) Log mirrors, and anything else still holding a watchdog lock.
# shellcheck disable=SC2046
kill_selected $(tail_pids)
# shellcheck disable=SC2046
kill_selected $(lock_holder_pids)

# 5) Wait until everything is really gone (a USB receiver can take a moment to
#    let go), then say what — if anything — is left.
left_pids() {
    local n
    {
        launcher_pids
        watchdog_pids
        for n in $WRITERS spectrumserver; do
            # shellcheck disable=SC2046
            select_pids $(pgrep -x "$n" 2>/dev/null)
        done
        tail_pids
        lock_holder_pids
    } | sort -u | while read -r pid; do
        # Zombies are already dead; their parent just has not reaped them.
        [ "$(awk '{print $3}' "/proc/$pid/stat" 2>/dev/null)" = "Z" ] || echo "$pid"
    done
}

for i in 1 2 3 4 5; do
    left=$(left_pids)
    [ -z "$left" ] && break
    # shellcheck disable=SC2086
    kill_selected $left
    sleep 1
done

if [ -z "$left" ]; then
    echo "PhantomSDR-Plus ${TARGET:-(all receivers)} stopped — nothing left running."
    exit 0
fi
echo "PhantomSDR-Plus ${TARGET:-(all receivers)}: these processes would not stop:" >&2
for pid in $left; do
    echo "    $(ps -o pid=,stat=,args= -p "$pid" 2>/dev/null | cut -c1-100)" >&2
done
echo "  A process in state D is stuck in the USB driver: unplug the receiver and" >&2
echo "  plug it back in (or reboot)." >&2
exit 1
