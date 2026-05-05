#!/bin/bash

GAME_ENDPOINT="https://api.igdb.com/v4/games/"
TIME_ENDPOINT="https://api.igdb.com/v4/game_time_to_beats/"

# Get game data from search query "$1"
RESPONSE=$(curl -s -X POST $GAME_ENDPOINT \
	-H "Client-ID: ${IGDB_CLIENT_ID}" -H "Authorization: Bearer ${IGDB_TOKEN}" \
	-H 'Accept: application/json' \
	-d "fields name, first_release_date; where game_type = (0,8); search \"$1\";")
echo "$RESPONSE" > $(pwd)/api.log

RESULTS=$(jq 'length' <<< "$RESPONSE")
ITERATOR=0
while [ $((ITERATOR)) -lt $((RESULTS)) ]; do
	printf "%s:	%s (%s)\n" \
		"$((ITERATOR + 1))" \
		"$(jq -r ".[${ITERATOR}].name" <<< $RESPONSE)" \
		"$(date -d @$(jq -r ".[${ITERATOR}].first_release_date" <<< $RESPONSE) +%Y)"
	ITERATOR=$((ITERATOR + 1))
done

SELECTION=0
if [ $((RESULTS)) -gt 1 ]; then
	read -p "Choose a game: " SELECTION
	SELECTION=$((SELECTION -1))
fi

DATA=$(jq -r ".[${SELECTION}]" <<< $RESPONSE)
jq -r <<< $DATA

#printf "%s (%s)" "$(jq -r '.[0].name' <<< $RESPONSE)" "$(date -d @$(jq -r '.[0].first_release_date' <<< $RESPONSE) +%Y)"
exit 0
