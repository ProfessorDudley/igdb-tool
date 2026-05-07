// C implementation of the IGDB tool

#include <stdio.h>
#include <stdlib.h>
#include <curl/curl.h>
#include <cjson/cJSON.h>
#include <string.h>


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

int main()
{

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

	printf("Endpoint:	%s\n", __game_endpoint);
	printf("Headers:\n	%s\n	%s\n	%s\n", __h_client_id, __h_token, __h_accept);


	// Build the request to search for game data
	struct memory chunk = { 0 };
	CURLcode result = CURLE_OK;
	CURL *request = curl_easy_init();

	if (request) {
		// Define endpoint
		curl_easy_setopt(request, CURLOPT_URL, __game_endpoint);

		// Define Headers
		struct curl_slist *headers = NULL;
		headers = curl_slist_append(headers, __h_client_id);
		headers = curl_slist_append(headers, __h_token);
		headers = curl_slist_append(headers, __h_accept); 
		curl_easy_setopt(request, CURLOPT_HTTPHEADER, headers);

		// Define POST fields
		char *data = "fields *; where game_type = (0,8); search \"Pragmata\";";
		curl_easy_setopt(request, CURLOPT_POSTFIELDS, data);
		
		// Define how to handle the response
		curl_easy_setopt(request, CURLOPT_WRITEFUNCTION, cb);
		curl_easy_setopt(request, CURLOPT_WRITEDATA, (void *)&chunk);

		// Request the data from the api
		result = curl_easy_perform(request);
		if (result != CURLE_OK)
		{
			printf("error: %s\n", curl_easy_strerror(result));
		}
		curl_easy_cleanup(request);
	}

	//printf("Result:\n%s", chunk.response);
		
	// Cleanup
	free(chunk.response);


	
	return 0;
}
