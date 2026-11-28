#!/bin/bash

curr_folder=`pwd`

temp_folder=`mktemp -d`
HOME=$(temp_folder) # so tests dont wrote to my real historu7
cd "$temp_folder"

check_status() {
    local test_name=$1
    
    if diff -u chsh.txt expected.txt; then
        echo "[PASSED] $test_name"
    else
        echo "[FAILED] $test_name"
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

# ~ and ~/
printf 'cd ~/Projects\npwd > %s/chsh.txt\n' "$temp_folder" | "$curr_folder/build/ChSh" > /dev/null 2>&1
echo "$HOME/Projects" > expected.txt

check_status "~/ expansion"

rm -rf "$temp_folder"
