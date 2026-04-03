#pragma once
#include <unordered_map>
#include <vector>
#include <string>
#include <shared_mutex>
#include <utility>
#include <chrono>
#include <list>
#include <thread>

const int MAX_KEYS = 1000;

using namespace std;

class KVStore
{
private:
    unordered_map<string, string> store;
    unordered_map<string, chrono::steady_clock::time_point> expiry;
    list<string> lru;
    unordered_map<string, list<string>::iterator> lru_pos;
    thread cleanup_thread;
    bool stop_cleanup = false;
    int expired_count = 0;
    int total_requests = 0;
    chrono::steady_clock::time_point start_time;
    shared_mutex mtx;

public:
    void set(const string &key, const string &value, int ttl = -1);
    pair<bool, string> get(const string &key);
    bool del(const string &key);
    int count();
    vector<string> keys();

    void cleanup_expired_keys();

    string stats();
    void touch_key(const string &key);

    KVStore();
    ~KVStore();
};