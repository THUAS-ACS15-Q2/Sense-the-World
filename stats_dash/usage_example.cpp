#include <stdio.h>
#include <curl/curl.h>

#define SERVER_URL "http://localhost:8000/sortsessions"
#define API_PASSWORD "changeplsalsobedecentlylongotherwisesecurityissue!"

int main(void)
{
    // example data to send
    const char *json =
        "{"
        "\"started\": \"2026-12-08T10:00:00Z\","
        "\"ended\": null,"
        "\"red\": 3,"
        "\"orange\": 5,"
        "\"yellow\": 2,"
        "\"green\": 7,"
        "\"purple\": 1,"
        "\"rejects\": 4"
        "}";

    curl_global_init(CURL_GLOBAL_DEFAULT);
    CURL *curl = curl_easy_init();
    if (!curl) {
        printf("ERROR: curl failed!\n");
        return 1;
    }

    // curl headers
    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, "X-API-Password: " API_PASSWORD);

    // set them as option for upcoming request
    curl_easy_setopt(curl, CURLOPT_URL, SERVER_URL);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json);

    // send request! also prints error to stdio, or http status if got reply
    CURLcode res = curl_easy_perform(curl);
    if (res != CURLE_OK) {
        printf("\nrequest failed: %s\n", curl_easy_strerror(res));
    } else {
        long code = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &code);
        printf("\nReceived HTTP status %ld\n", code);
    }

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    curl_global_cleanup();
    // return err 1 if error in curl, or 0 if not
    return res == CURLE_OK ? 0 : 1;
}