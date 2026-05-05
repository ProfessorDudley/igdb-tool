#!/bin/bash

GAME_ENDPOINT="https://api.igdb.com/v4/games/"
TIME_ENDPOINT="https://api.igdb.com/v4/game_time_to_beats/"

# Get game data from search query "$1"
RESPONSE=$(curl -s -X POST $GAME_ENDPOINT \
	-H "Client-ID: ${IGDB_CLIENT_ID}" -H "Authorization: Bearer ${IGDB_TOKEN}" \
	-H 'Accept: application/json' \
	-d "fields *; where game_type = (0,8); search \"$1\";")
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
	SELECTION=$((SELECTION - 1))
fi

DATA=$(jq -r ".[${SELECTION}]" <<< $RESPONSE)
ID=$(jq -r ".[${SELECTION}].id" <<< $RESPONSE)
echo "$DATA" > $(pwd)/data.log

# Get Time to Beat
TIME_DATA=$(curl -s -X POST $TIME_ENDPOINT \
	-H "Client-ID: ${IGDB_CLIENT_ID}" -H "Authorization: Bearer ${IGDB_TOKEN}" \
	-H 'Accept: application/json' \
	-d "fields completely, normally, hastily, count; where game_id = $ID;")
echo "$TIME_DATA" > $(pwd)/time.log

TTB_COUNT=$(jq -r '.[0].count' <<< $TIME_DATA)
H_TIME=$(($(jq -r '.[0].hastily' <<< $TIME_DATA) / 3600))
N_TIME=$(($(jq -r '.[0].normally' <<< $TIME_DATA) / 3600))
C_TIME=$(($(jq -r '.[0].completely' <<< $TIME_DATA) / 3600))


# Display the data
printf "Time to Beat aggregated from %s submissions:\n" "$TTB_COUNT"
printf "Hastily: %s hours\n" "$H_TIME"
printf "Normally: %s hours\n" "$N_TIME"
printf "Completely: %s hours\n" "$C_TIME"

exit 0
