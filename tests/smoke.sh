#!/usr/bin/env bash

set -euo pipefail

repo="$(cd "$(dirname "$0")/.." && pwd)"
work=$(mktemp -d)
port="${PORT:-59001}"
pid=""
failures=0

mkdir "$work/server" "$work/owner" "$work/guest"

cleanup() {
    if [ -n "$pid" ]; then
        kill -INT "$pid" 2>/dev/null || true
        wait "$pid" 2>/dev/null || true
    fi
}

trap cleanup EXIT

start_server() {
    (cd "$work/server" && exec "$repo/server/ES" -p "$port" -v) \
        >> "$work/server.log" 2>&1 &
    pid=$!
    sleep 1
    kill -0 "$pid"
}

stop_server() {
    kill -INT "$pid"
    wait "$pid"
    pid=""
}

run_client() {
    printf '%s\n' "$@" | timeout 20s "$repo/client/user" -n 127.0.0.1 -p "$port"
}

check() {
    if grep -Fq "$2" "$3"; then
        echo "PASS: $1"
    else
        echo "FAIL: $1"
        failures=$((failures + 1))
    fi
}

make -C "$repo"
start_server

cd "$work/owner"
printf 'Portfolio demonstration event\n' > demo.txt
event_date=$(date -d '+30 days' '+%d-%m-%Y')

run_client \
    'login 111111 Demo1234' \
    "create Demo demo.txt $event_date 15:00 20" \
    'myevents' \
    'logout' \
    'exit' > "$work/owner.log"

cd "$work/guest"

run_client \
    'login 222222 Seat1234' \
    'list' \
    'reserve 001 3' \
    'myreservations' \
    'show 001' \
    'logout' \
    'exit' > "$work/guest.log"

cd "$work/owner"

run_client \
    'login 111111 Demo1234' \
    'close 001' \
    'logout' \
    'exit' > "$work/close.log"

cd "$work/guest"

run_client \
    'login 222222 Seat1234' \
    'reserve 001 1' \
    'logout' \
    'exit' > "$work/rejected.log"

stop_server
start_server

run_client \
    'login 222222 Seat1234' \
    'show 001' \
    'myreservations' \
    'logout' \
    'exit' > "$work/restart.log"

stop_server

echo
echo '=== TEST RESULTS ==='

check 'Event creation' 'Event created successfully' "$work/owner.log"
check 'Reservation' 'Reservation completed successfully' "$work/guest.log"
check 'Seat count' 'Attendance: 3 / 20' "$work/guest.log"
check 'Reservation history' '3 seat(s)' "$work/guest.log"
check 'Event closure' 'Event closed successfully' "$work/close.log"
check 'Closed event rejection' 'The event was manually closed' "$work/rejected.log"
check 'Persistence after restart' 'Attendance: 3 / 20' "$work/restart.log"

if cmp -s "$work/owner/demo.txt" "$work/guest/event_files/demo.txt"; then
    echo 'PASS: File transfer integrity'
else
    echo 'FAIL: File transfer integrity'
    failures=$((failures + 1))
fi

if grep -Fq '[Warning]' "$work/guest.log" "$work/restart.log"; then
    echo 'FAIL: Reservation response validation'
    failures=$((failures + 1))
else
    echo 'PASS: Reservation response validation'
fi

echo "Passed: $((9 - failures))/9"
echo "Failed: $failures"
echo "Logs: $work"

[ "$failures" -eq 0 ]
