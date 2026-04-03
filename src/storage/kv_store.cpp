#include "kv_store.h"
#include <bits/stdc++.h>
#include <shared_mutex>

KVStore::KVStore()
{
    start_time = chrono::steady_clock::now();
    cleanup_thread = thread(&KVStore::cleanup_expired_keys, this);
}

KVStore::~KVStore()
{
    stop_cleanup = true;

    if (cleanup_thread.joinable())
    {
        cleanup_thread.join();
    }
}

void KVStore::touch_key(const string &key)
{
    if (lru_pos.count(key))
    {
        lru.erase(lru_pos[key]);
    }

    lru.push_front(key);
    lru_pos[key] = lru.begin();
}

void KVStore::cleanup_expired_keys()
{
    while (!stop_cleanup)
    {
        {
            unique_lock<shared_mutex> lock(mtx);

            auto now = chrono::steady_clock::now();

            vector<string> expired_keys;

            for (auto &entry : expiry)
            {
                if (now > entry.second)
                {
                    expired_keys.push_back(entry.first);
                }
            }

            for (const string &key : expired_keys)
            {
                store.erase(key);
                expiry.erase(key);

                if (lru_pos.count(key))
                {
                    lru.erase(lru_pos[key]);
                    lru_pos.erase(key);
                }

                expired_count++;
            }
        }

        this_thread::sleep_for(chrono::seconds(1));
    }
}

int KVStore::count()
{
    shared_lock<shared_mutex> lock(mtx);
    total_requests++;

    int cnt = 0;

    for (auto &entry : store)
    {
        const string &key = entry.first;

        if (expiry.count(key) &&
            chrono::steady_clock::now() > expiry[key])
        {
            continue;
        }

        cnt++;
    }

    return cnt;
}

vector<string> KVStore::keys()
{
    shared_lock<shared_mutex> lock(mtx);
    total_requests++;

    vector<string> result;

    for (auto &entry : store)
    {
        const string &key = entry.first;

        // Skip expired keys
        if (expiry.count(key) &&
            chrono::steady_clock::now() > expiry[key])
        {
            continue;
        }

        result.push_back(key);
    }

    return result;
}

void KVStore::set(const string &key, const string &value, int ttl)
{
    unique_lock<shared_mutex> lock(mtx);
    total_requests++;

    bool existed = store.count(key);

    store[key] = value;

    touch_key(key);

    if (!existed && store.size() > MAX_KEYS)
    {
        string victim = lru.back();
        lru.pop_back();
        lru_pos.erase(victim);

        store.erase(victim);
        expiry.erase(victim);
    }

    if (ttl != -1)
    {
        expiry[key] = chrono::steady_clock::now() + chrono::seconds(ttl);
    }
    else
    {
        expiry.erase(key);
    }
}

pair<bool, string> KVStore::get(const string &key)
{
    unique_lock<shared_mutex> lock(mtx);
    total_requests++;

    // check expiry
    if (expiry.count(key) &&
        chrono::steady_clock::now() > expiry[key])
    {
        store.erase(key);
        expiry.erase(key);

        if (lru_pos.count(key))
        {
            lru.erase(lru_pos[key]);
            lru_pos.erase(key);
        }

        expired_count++;

        return {false, ""};
    }

    auto it = store.find(key);

    if (it == store.end())
    {
        return {false, ""};
    }
    touch_key(key);
    return {true, it->second};
}

bool KVStore::del(const string &key)
{
    unique_lock<shared_mutex> lock(mtx);
    total_requests++;

    auto it = store.find(key);

    if (it == store.end())
    {
        return false;
    }
    if (lru_pos.count(key))
    {
        lru.erase(lru_pos[key]);
        lru_pos.erase(key);
    }

    store.erase(it);
    expiry.erase(key);

    return true;
}

string KVStore::stats()
{
    shared_lock<shared_mutex> lock(mtx);

    auto uptime = chrono::duration_cast<chrono::seconds>(
                      chrono::steady_clock::now() - start_time)
                      .count();

    int live_keys = 0;

    for (auto &entry : store)
    {
        const string &key = entry.first;

        if (expiry.count(key) &&
            chrono::steady_clock::now() > expiry[key])
        {
            continue;
        }

        live_keys++;
    }

    string result;
    result += "Keys: " + to_string(live_keys) + "\n";
    result += "Expired Keys: " + to_string(expired_count) + "\n";
    result += "Total Requests: " + to_string(total_requests) + "\n";
    result += "Uptime: " + to_string(uptime) + " sec\n";

    return result;
}