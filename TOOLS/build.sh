#!/bin/sh
# Run a build and always collect diagnostic evidence, including failure logs.
set -u
action=$1
make_cmd=$2
collect() {
    rm -f BUILD/OUTPUT.tmp.zip
    # Store current evidence only. No local tool binaries or fixtures.
    set -- BUILD/STATUS.TXT
    for f in BUILD/BUILD.LOG BUILD/AUDIT.LOG BUILD/SETUP.LOG BUILD/symbols.txt BUILD/disassembly.txt BUILD/RUNTIME.LOG BUILD/stub.sym BIN/NOWSHL.EXE BIN/NOWSHLB.EXE; do
        [ ! -f "$f" ] || set -- "$@" "$f"
    done
    if [ -x BUILD/ne.exe ] && ./BUILD/ne.exe collect BUILD/OUTPUT.tmp.zip "$@"; then
        mv -f BUILD/OUTPUT.tmp.zip OUTPUT.ZIP
    elif command -v zip >/dev/null 2>&1; then
        rm -f BUILD/OUTPUT.tmp.zip
        zip -q BUILD/OUTPUT.tmp.zip "$@" && mv -f BUILD/OUTPUT.tmp.zip OUTPUT.ZIP || return 1
    elif command -v powershell.exe >/dev/null 2>&1; then
        # Compiler/bootstrap failure only: collect logs with Windows built-in ZIP support.
        powershell.exe -NoProfile -Command '$f = Get-ChildItem BUILD -File | Where-Object { $_.Name -match "^(STATUS\.TXT|BUILD\.LOG|AUDIT\.LOG|SETUP\.LOG|RUNTIME\.LOG)$" }; Compress-Archive -LiteralPath $f.FullName -DestinationPath OUTPUT.ZIP -Force -ErrorAction Stop' || return 1
    else
        rm -f OUTPUT.ZIP BUILD/OUTPUT.tmp.zip
        echo 'OUTPUT.ZIP collection failed: native collector unavailable; install zip or use Windows PowerShell.' >&2
        return 1
    fi
}
mkdir -p BUILD BIN || exit 1
case "$action" in
    output) [ -f BUILD/STATUS.TXT ] || printf 'No build has been run.\n' > BUILD/STATUS.TXT; collect; exit $?;;
    clean) rm -rf BUILD BIN; rm -f OUTPUT.ZIP; exit $?;;
esac
rm -f OUTPUT.ZIP BUILD/BUILD.LOG BUILD/AUDIT.LOG BUILD/SETUP.LOG BUILD/RUNTIME.LOG BUILD/symbols.txt BUILD/disassembly.txt BUILD/first.exe BUILD/first-native.exe BIN/NOWSHL.EXE BIN/NOWSHLB.EXE
rc=0
case "$action" in
    setup) "$make_cmd" --no-print-directory _setup > BUILD/SETUP.LOG 2>&1 || rc=$?; cat BUILD/SETUP.LOG;;
    all|audit|check|preflight|test)
        "$make_cmd" --no-print-directory _build > BUILD/BUILD.LOG 2>&1 || rc=$?
        cat BUILD/BUILD.LOG
        if [ "$rc" = 0 ] && [ "$action" != all ]; then
            (
                set -e
                "$make_cmd" --no-print-directory _audit || exit $?
                cp BIN/NOWSHL.EXE BUILD/first.exe || exit $?
                cp BIN/NOWSHLB.EXE BUILD/first-native.exe || exit $?
                rm BIN/NOWSHL.EXE BIN/NOWSHLB.EXE || exit $?
                "$make_cmd" --no-print-directory _build || exit $?
                cmp BUILD/first.exe BIN/NOWSHL.EXE || exit $?
                cmp BUILD/first-native.exe BIN/NOWSHLB.EXE || exit $?
                "$make_cmd" --no-print-directory _audit || exit $?
                echo 'PASS: independent source rebuild is byte-identical.'
            ) > BUILD/AUDIT.LOG 2>&1 || rc=$?
            cat BUILD/AUDIT.LOG
        fi
        if [ "$rc" = 0 ] && [ "$action" = preflight ]; then
            echo 'Static preflight passed. Native Windows fixtures are supplied and launched separately.'
        fi
        if [ "$rc" = 0 ] && [ "$action" = test ]; then
            if [ -z "${NS_TEST_COMMAND:-}" ]; then
                echo 'No native test command configured. See DOCS/TESTING.md.' > BUILD/RUNTIME.LOG
                rc=1
            else
                sh -c "$NS_TEST_COMMAND" > BUILD/RUNTIME.LOG 2>&1 || rc=$?
                printf '\nNative test command exit: %s; inspect evidence before qualification.\n' "$rc" >> BUILD/RUNTIME.LOG
            fi
            cat BUILD/RUNTIME.LOG
        fi;;
    *) echo "Unknown target: $action" >&2; rc=1;;
esac
if [ "$rc" = 0 ]; then result=PASS; else result=FAIL; fi
printf 'Target: %s\nResult: %s\nExit code: %s\nNative Windows qualification: not established by this build.\n' "$action" "$result" "$rc" > BUILD/STATUS.TXT
[ "$rc" = 0 ] || rm -f BIN/NOWSHL.EXE BIN/NOWSHLB.EXE
collect || rc=1
exit "$rc"
