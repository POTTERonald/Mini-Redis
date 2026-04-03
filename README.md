# Mini Redis

A Redis-like in-memory key-value store built in C++.

## Features

- TCP-based client-server architecture
- Multithreading with a custom thread pool
- `shared_mutex` based synchronization
- Commands: `SET`, `GET`, `DEL`, `COUNT`, `KEYS`, `STATS`
- TTL-based key expiration:
  - `SET key value EX <seconds>`
- Background cleanup of expired keys
- LRU eviction when the number of keys exceeds `MAX_KEYS`
- Append-only persistence with crash recovery
- Interactive terminal client with `HELP` and `EXIT`
- Benchmarking with up to ~68K requests/sec

---

## Project Structure

```text
.
├── client.cpp
├── README.md
├── run.sh
├── src
│   ├── main.cpp
│   ├── persistence
│   │   ├── aof.cpp
│   │   └── aof.h
│   ├── server
│   │   ├── server.cpp
│   │   └── server.h
│   ├── storage
│   │   ├── kv_store.cpp
│   │   └── kv_store.h
│   └── threadpool
│       ├── thread_pool.cpp
│       └── thread_pool.h
└── data
    └── appendonly.aof
```

---

## Build

```bash
g++ src/main.cpp \
    src/server/server.cpp \
    src/storage/kv_store.cpp \
    src/threadpool/thread_pool.cpp \
    src/persistence/aof.cpp \
    -o kvstore

g++ client.cpp -o client
```

---

## Run

```bash
chmod +x run.sh
./run.sh
```

This launches the server in the background and opens the interactive Mini Redis shell.

---

## Supported Commands

```text
SET <key> <value>
SET <key> <value> EX <seconds>
GET <key>
DEL <key>
COUNT
KEYS
STATS
HELP
EXIT
```

---

## Example Session

```text
========================================
      Welcome to Mini Redis v1.0
========================================
Connected to local server on port 8080
Type HELP to see supported commands
Type EXIT to quit
========================================

mini-redis> SET user alice
OK

mini-redis> GET user
alice

mini-redis> SET token abc EX 5
OK

mini-redis> GET token
abc

(wait 5 seconds)

mini-redis> GET token
Key not found

mini-redis> COUNT
1

mini-redis> KEYS
user

mini-redis> STATS
Keys: 1
Expired Keys: 1
Total Requests: 6
Uptime: 12 sec
```

---

## Benchmark Results

| Concurrent Clients | Throughput |
| ------------------ | ---------- |
| 1                  | ~17K req/sec |
| 5                  | ~40K req/sec |
| 10                 | ~57K req/sec |
| 20                 | ~68K req/sec |
| 50                 | ~9K req/sec |

The system scales up to around 20 concurrent clients before throughput decreases due to lock contention and thread scheduling overhead.

---

## Technical Highlights

- Built an in-memory key-value store using `unordered_map`
- Added concurrency using a custom thread pool and `shared_mutex`
- Implemented TTL support with a background cleanup thread
- Added LRU eviction using a doubly linked list and hashmap
- Implemented append-only file persistence with recovery on restart
- Benchmarked the system under concurrent load with up to ~68K requests/sec

---

## Future Improvements

- Replication
- Sharding
- Snapshotting
- Async I/O with `epoll`
- Distributed cache support

