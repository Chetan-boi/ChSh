#!/bin/bash

curr_folder=$(pwd)
failed=0
passed=0

temp_folder=$(mktemp -d)
HOME="$temp_folder" # so tests dont wrote to my real history
cd "$temp_folder" || exit

check_status() {
    local test_name=$1
    
    if diff -u chsh.txt expected.txt; then
        echo "[PASSED] $test_name"
        ((passed++))
    else
        echo "[FAILED] $test_name"
        ((failed++))
    fi
}

# > redirection
printf 'echo "HELLO MY NAME IS CHETAN" > chsh.txt' | "$curr_folder/build/ChSh" > /dev/null 2>&1 
echo "HELLO MY NAME IS CHETAN" > expected.txt

check_status "> redirection"

# >> redirection
printf 'echo "HELLO MY NAME IS ALSO CHETAN-BOI" >> chsh.txt' | "$curr_folder/build/ChSh" > /dev/null 2>&1 
echo "HELLO MY NAME IS ALSO CHETAN-BOI" >> expected.txt

check_status ">> redirection"

# ~/ (cd into a folder inside home)
mkdir -p "$temp_folder/Projects" # HOME is the temp folder so Projects has to exist here
printf 'cd ~/Projects\npwd > %s/chsh.txt\n' "$temp_folder" | "$curr_folder/build/ChSh" > /dev/null 2>&1
# pwd -P gives the real path (on macOS /var is a shortcut to /private/var)
(cd "$temp_folder/Projects" && pwd -P) > expected.txt

check_status "tilde-slash expansion"

# ~ alone
printf 'echo ~ > chsh.txt' | "$curr_folder/build/ChSh" > /dev/null 2>&1
echo "$HOME" > expected.txt

check_status "tilde expansion"

# ~bob should NOT expand
printf 'echo ~bob > chsh.txt' | "$curr_folder/build/ChSh" > /dev/null 2>&1
echo "~bob" > expected.txt

check_status "tilde-name stays as is"

printf 'Total  test cases : %s\nPassed : %s\nFailed : %s\n' $((passed+failed)) $passed $failed

rm -rf "$temp_folder"

# exit 1 if anything failed so scripts/CI know
if ((failed > 0)); then
    exit 1
fi
