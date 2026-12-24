#!/usr/bin/env bash
# run_tests.sh - automatic checks for minishell.
# Prints PASS/FAIL for each case and saves a full transcript in logs/.
cd "$(dirname "$0")" || exit 1
shell="$PWD/minishell"
[ -x "$shell" ] || { echo "Build first: make"; exit 1; }

logs="$PWD/logs"
mkdir -p "$logs"
: > "$logs/transcript.log"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work" || exit 1

pass=0
fail=0

# check "description" "input lines" "text that must appear in the output"
check() {
    local output
    output=$(printf '%s\n' "$2" | timeout 10 "$shell" -e 2>&1)
    printf '===== %s =====\n%s\n\n' "$1" "$output" >> "$logs/transcript.log"
    # Ignore the echoed input lines when looking for the expected text.
    if printf '%s\n' "$output" | grep -v '^minishell> ' | grep -qF -- "$3"; then
        echo "PASS  $1"; pass=$((pass + 1))
    else
        echo "FAIL  $1"; fail=$((fail + 1))
    fi
}

check "external command with arguments" 'echo one two three' 'one two three'
check "path containing a slash"         '/bin/echo slash-ok' 'slash-ok'
check "empty and blank lines"           $'\n   \t  \necho still-here' 'still-here'
check "comments"                        $'# a comment\necho visible # hidden' 'visible'
check "command not found"               $'nosuchcmd\necho status=$?' 'status=127'
check "not executable"                  $'/etc/hostname\necho status=$?' 'status=126'
check "cd and pwd"                      $'cd /tmp\npwd' '/tmp'
check "cd without argument"             $'cd\npwd' 'going to HOME'
check "cd to missing directory"         'cd /no/such/dir' 'No such file or directory'
check "cd with too many arguments"      'cd a b' 'too many arguments'
check "variable expansion"              'echo home=$HOME' "home=$HOME"
check "braces in expansion"             $'X=ab\necho ${X}cd' 'abcd'
check "undefined variable is empty"     'echo [$NOPE_UNDEFINED]' '[]'
check "several assignments"             $'A=1 B=$A\necho $A$B' '11'
check "exported to children"            $'GREETING=hi\nprintenv GREETING' 'hi'
check "= inside an argument"            'echo key=value' 'key=value'
check "output redirection"              $'echo first > o.txt\ncat o.txt' 'first'
check "output truncates"                $'echo old > t.txt\necho new > t.txt\nwc -l < t.txt' '1'
check "append redirection"              $'echo a > a.txt\necho b >> a.txt\nwc -l < a.txt' '2'
check "input redirection"               $'echo from-file > i.txt\ncat < i.txt' 'from-file'
check "built-in with redirection"       $'cd /tmp\npwd > '"$work"$'/p.txt\ncat '"$work"'/p.txt' '/tmp'
check "missing input file"              'cat < missing.txt' 'No such file or directory'
check "pipeline"                        'echo hello | tr a-z A-Z' 'HELLO'
check "pipeline with redirections"      $'echo abc > in.txt\ncat < in.txt | tr a-z A-Z > out.txt\ncat out.txt' 'ABC'
check "built-in in a pipeline"          $'cd /tmp\npwd | cat' '/tmp'
check "pipeline ends early"             'yes | head -n 1' 'y'
check "background command"              'sleep 1 &' '[background] pid'
check "syntax: missing command"         $'| ls\necho recovered' 'recovered'
check "syntax: missing file name"       'ls >' 'syntax error'
check "syntax: two pipes"               'echo a | cat | cat' 'syntax error'
# Count what ls normally sees here (some terminals pass on extra descriptors).
baseline=$(ls /proc/self/fd | wc -l)
check "no descriptor leaks"             $'echo x | cat > f.txt\npwd > g.txt\nls /proc/self/fd | wc -l' "$baseline"
check "child reads remaining input"     $'cat\nleft-over' 'left-over'

output=$(printf 'exit 3\necho not-reached\n' | "$shell" 2>&1)
status=$?
if [ "$status" -eq 3 ] && ! printf '%s' "$output" | grep -q not-reached; then
    echo "PASS  exit with a status"; pass=$((pass + 1))
else
    echo "FAIL  exit with a status"; fail=$((fail + 1))
fi

echo
echo "$pass passed, $fail failed. Transcript: logs/transcript.log"
[ "$fail" -eq 0 ]
