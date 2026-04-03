#include <bits/stdc++.h>
#include "storage/kv_store.h"
#include "server/server.h"

using namespace std;



int main() {
    Server server(8080,4);
    server.start();
    return 0;
}