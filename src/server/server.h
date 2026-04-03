#pragma once
#include "../storage/kv_store.h"
#include "../threadpool/thread_pool.h"
#include "../persistence/aof.h"

class Server {
private:
    int port;
    int server_fd;
    KVStore kv;
    ThreadPool pool;
    AOF aof;

public:
    Server(int port, int num_threads);
    void start();
};