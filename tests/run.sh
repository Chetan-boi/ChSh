#!/bin/bash

set -e 
# IDK What set -e does i wrote it cuz AI in review said

curr_folder=`pwd`

temp_folder=`mktemp -d`
cd "$temp_folder"

printf 'echo "HELLO MY NAME IS CHETAN" > name.txt' | "$curr_folder/build/ChSh" > /dev/null 2>&1 
echo "HELLO MY NAME IS CHETAN" > expected.txt

if diff -u name.txt expected.txt; then
    echo "PASSED > redirection"
else 
    echo "FAILED > redirection"
fi

printf 'echo "HELLO MY NAME IS ALSO CHETAN-BOI" >> name.txt' | "$curr_folder/build/ChSh" > /dev/null 2>&1 
echo "HELLO MY NAME IS ALSO CHETAN-BOI" >> expected.txt

if diff -u name.txt expected.txt; then
    echo "PASSED >> redirection"
else 
    echo "FAILED >> redirection"
fi

rm -rf "$temp_folder"
