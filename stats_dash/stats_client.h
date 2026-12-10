#ifndef STATS_CLIENT_H
#define STATS_CLIENT_H

#include <string>

using namespace std;

// struct for stats
struct SortSession {
    string started;   // ISO datetime with Z or +hh:mm offset, e.g. "2026-12-08T10:00:00Z"
    string ended;     // can be left empty
    int red = 0;
    int orange = 0;
    int yellow = 0;
    int green = 0;
    int purple = 0;
    int rejects = 0;
};

// build json
string sessionToJson(const SortSession &session);

long postSession(const string &url, const string &password, const SortSession &session);

#endif
