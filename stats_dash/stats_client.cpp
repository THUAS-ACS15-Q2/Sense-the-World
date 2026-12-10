#include "stats_client.h"

#include <curl/curl.h>
#include <iostream>

using namespace std;

string sessionToJson(const SortSession &s)
{
    // ended is null while the session is still running
    string ended = s.ended.empty() ? "null" : "\"" + s.ended + "\"";

    return "{\"started\": \"" + s.started + "\","
           "\"ended\": " + ended + ","
           "\"red\": " + to_string(s.red) + ","
           "\"orange\": " + to_string(s.orange) + ","
           "\"yellow\": " + to_string(s.yellow) + ","
           "\"green\": " + to_string(s.green) + ","
           "\"purple\": " + to_string(s.purple) + ","
           "\"rejects\": " + to_string(s.rejects) + "}";
}

long postSession(const string &url, const string &password, const SortSession &session)
{
    CURL *curl = curl_easy_init();
    if (!curl) {
        return -1;
    }

    const string body = sessionToJson(session);
    const string passwordHeader = "X-API-Password: " + password;

    // curl headers
    struct curl_slist *headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, passwordHeader.c_str());

    // set them as option for upcoming request (curl copies POSTFIELDS with COPYPOSTFIELDS)
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_COPYPOSTFIELDS, body.c_str());
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 5L); // convert long int to long here

    long status = -1;
    CURLcode res = curl_easy_perform(curl);
    if (res == CURLE_OK) {
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    } else {
        cerr << "request failed: " << curl_easy_strerror(res) << "\n";
    }

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    return status;
}
