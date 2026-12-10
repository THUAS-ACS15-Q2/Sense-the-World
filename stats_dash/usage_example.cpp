#include <cstdlib>
#include <iostream>

#include <curl/curl.h>
#include "stats_client.h"

using namespace std;

int main()
{
    const char *password = getenv("API_PASSWORD");
    if (!password) {
        cerr << "set API_PASSWORD first with API_PASSWORD=<passwd>\n";
        return 1;
    }

    // example data
    SortSession session;
    session.started = "2026-12-08T10:00:00Z";
    session.red = 3;
    session.orange = 5;
    session.yellow = 2;
    session.green = 7;
    session.purple = 1;
    session.rejects = 4;

    curl_global_init(CURL_GLOBAL_DEFAULT);
    long status = postSession("http://localhost:8000/sortsessions", password, session);
    curl_global_cleanup(); // clean buf

    if (status == STATS_NO_REPLY) {
        cout << "ERROR: no reply from server\n";
        return 1;
    }
    cout << "Received HTTP status " << status << "\n";
    // return 0 if OK or 1 if got 201 from server
    return status == 201 ? 0 : 1;
}