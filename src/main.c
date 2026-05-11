// C implementation of the IGDB tool

#include <stdio.h>
#include <stdlib.h>
#include <curl/curl.h>
#include <cjson/cJSON.h>
#include <string.h>
#include <time.h>


// Defines a container to hold what we get back from the request.
struct memory {
	char *response;
	size_t size;
};


// This is a magic function.
// Copied from https://curl.se/libcurl/c/CURLOPT_WRITEFUNCTION.html
static size_t cb(char *data, size_t size, size_t nmemb, void *clientp)
{
	size_t realsize = nmemb;
	struct memory *mem = (struct memory *)clientp;

	char *ptr = realloc(mem->response, mem->size + realsize + 1);
	if(!ptr)
		return 0;

	mem->response = ptr;
	memcpy(&(mem->response[mem->size]), data, realsize);
	mem->size += realsize;
	mem->response[mem->size] = 0;

	return realsize;
}

int main(int argc, char *argv[])
{

	if (argc < 2)
	{
		printf("Missing search term.");
		return 0;
	}

	// Validate that the IGDB environment variables are set.
	char *__client_id = getenv("IGDB_CLIENT_ID");
	char *__token = getenv("IGDB_TOKEN");
	if (!__client_id || ! __token)
	{
		printf("Missing Client ID or Token");
		return 1;
	}
	
	// Define endpoints and global headers
	char __game_endpoint[] = "https://api.igdb.com/v4/games/";
	char __time_endpoint[] = "https://api.igdb.com/v4/game_time_to_beats/";

	int header_size = strlen("Client-ID : ") + strlen(__client_id);	
	char __h_client_id[header_size];
	strcpy(__h_client_id, "Client-ID: ");
	strcat(__h_client_id, __client_id);
	
	header_size = strlen("Authorization: Bearer ") + strlen(__token);
	char __h_token[header_size];
	strcpy(__h_token, "Authorization: Bearer ");
	strcat(__h_token, __token);

	char *__h_accept = "Accept: application/json";

	//printf("Endpoint:	%s\n", __game_endpoint);
	//printf("Headers:\n	%s\n	%s\n	%s\n", __h_client_id, __h_token, __h_accept);


	// Build the request to search for game data
	CURLcode result = CURLE_OK;
	CURL *request = curl_easy_init();
	cJSON *root;

	if (request) {
		struct memory chunk = { 0 };

		// Define endpoint
		curl_easy_setopt(request, CURLOPT_URL, __game_endpoint);

		// Define Headers
		struct curl_slist *headers = NULL;
		headers = curl_slist_append(headers, __h_client_id);
		headers = curl_slist_append(headers, __h_token);
		headers = curl_slist_append(headers, __h_accept); 
		curl_easy_setopt(request, CURLOPT_HTTPHEADER, headers);

		// Define POST fields
		char* prefix = "fields *; where game_type = (0,8); search \"";
		char* suffix = "\";";
		int data_size = strlen(prefix) + strlen(argv[1]) + strlen(suffix);
		char __data[data_size];
		strcpy(__data, prefix);
		strcat(__data, argv[1]);
		strcat(__data, suffix);
		curl_easy_setopt(request, CURLOPT_POSTFIELDS, __data);
		
		// Define how to handle the response
		curl_easy_setopt(request, CURLOPT_WRITEFUNCTION, cb);
		curl_easy_setopt(request, CURLOPT_WRITEDATA, (void *)&chunk);

		// Request the data from the api
		result = curl_easy_perform(request);
		if (result != CURLE_OK)
		{
			printf("error: %s\n", curl_easy_strerror(result));
		}
	
		root = cJSON_Parse(chunk.response);
		if (root == NULL)
			return 1;
	
		// Cleanup
		free(chunk.response);

	}


	// Check if we actually found a game.
	if (cJSON_GetArraySize(root) < 1)
	{
		printf("No games found with search <put search term here>");
		return 0;
	}

	int selection = 0;
	if (cJSON_GetArraySize(root) > 1)
	{
		// Print each games name in a list unless there is only one game.
		for (int i = 0; i < cJSON_GetArraySize(root); i++)
		{
			cJSON *name = 
				cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(root, i), "name");
			cJSON *first_release_date = 
				cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(root, i), "first_release_date");


			// Convert release date into a time structure.
			struct tm *tm_info = NULL;
			if(first_release_date) {
				time_t timestamp = first_release_date->valueint;
				tm_info = localtime(&timestamp);
			}
			
			if (tm_info) {
				printf("%d. %s (%d)\n", i + 1, name->valuestring, tm_info->tm_year + 1900);
			} else {
				printf("%d. %s (%s)\n", i + 0, name->valuestring, "N/A");
			}
		}
		printf("Choose a game: ");
		scanf("%d", &selection);
		selection--;
		printf("Selected: ");
	} else
	{
		printf("Found: ");
	}

	cJSON *cJSON_id = 
		cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(root, selection), "id");
	char id[sizeof(cJSON_id->valueint)];
		sprintf(id, "%d", cJSON_id->valueint);
	cJSON *name = 
		cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(root, selection), "name");
	cJSON *date = 
		cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(root, selection), "first_release_date");

	// Convert release date into a time structure.
	time_t timestamp = date->valueint;
	struct tm *tm_info;
	tm_info = localtime(&timestamp);

	printf("%s (%d)\n", name->valuestring, tm_info->tm_year + 1900);


	// Build the request to search for game time to beat
	if (request) {
		struct memory chunk = { 0 };

		// Define endpoint
		curl_easy_setopt(request, CURLOPT_URL, __time_endpoint);

		// Define Headers
		struct curl_slist *headers = NULL;
		headers = curl_slist_append(headers, __h_client_id);
		headers = curl_slist_append(headers, __h_token);
		headers = curl_slist_append(headers, __h_accept); 
		curl_easy_setopt(request, CURLOPT_HTTPHEADER, headers);

		// Define POST fields
		char* prefix = "fields completely, normally, hastily, count; where game_id = ";
		char* suffix = ";";
		int data_size = strlen(prefix) + strlen(id) + strlen(suffix);
		char __data[data_size];
		strcpy(__data, prefix);
		strcat(__data, id);
		strcat(__data, suffix);
		curl_easy_setopt(request, CURLOPT_POSTFIELDS, __data);
		
		// Define how to handle the response
		curl_easy_setopt(request, CURLOPT_WRITEFUNCTION, cb);
		curl_easy_setopt(request, CURLOPT_WRITEDATA, (void *)&chunk);

		// Request the data from the api
		result = curl_easy_perform(request);
		if (result != CURLE_OK)
		{
			printf("error: %s\n", curl_easy_strerror(result));
		}

		root = cJSON_Parse(chunk.response);
		if (root == NULL)
			return 1;
	
		// Cleanup
		free(chunk.response);
	}

	cJSON *count =
		cJSON_GetObjectItemCaseSensitive(root->child, "count");
	cJSON *hastily =
		cJSON_GetObjectItemCaseSensitive(root->child, "hastily");
	cJSON *normally =
		cJSON_GetObjectItemCaseSensitive(root->child, "normally");
	cJSON *completely =
		cJSON_GetObjectItemCaseSensitive(root->child, "completely");

	if (count)
		printf("Time to beat agreggated from %d submissions:\n", count->valueint);
	else
		printf("No times found");
	if (hastily)
		printf("Hastily:	%d hours\n", hastily->valueint / 3600);
	if (normally)
		printf("Normally:	%d hours\n", normally->valueint / 3600);
	if (completely)
		printf("Completely:	%d hours\n", completely->valueint / 3600);



	curl_easy_cleanup(request);
	return 0;
}
