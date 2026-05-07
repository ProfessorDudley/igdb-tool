#!/bin/bash

# Build the project
# __Copy the script to the users .local/bin directory__
if [[ ${1} = "pure" ]]; then
	cp $(pwd)/main.sh ~/.local/exe/igdb-search
	chmod u+x ~/.local/exe/igdb-search
	exit 0
fi


# Build the C project
if gcc "src/main.c" -lcurl -lcjson -o "bin/main"; then
	echo "C Project built successfully"
	exit 0
else
	echo "Could not build C Project"
	exit 1
fi
