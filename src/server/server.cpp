#include "server.h"
#include <bits/stdc++.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

using namespace std;

void load_from_aof(KVStore &kv)
{
    ifstream file("data/appendonly.aof");
    string line;

    while (getline(file, line))
    {
        stringstream ss(line);
        string cmd;
        ss >> cmd;

        if (cmd == "SET")
        {
            string key, value;
            ss >> key >> value;

            int ttl = -1;
            string extra;

            if (ss >> extra)
            {
                if (extra == "EX")
                {
                    ss >> ttl;
                }
            }

            kv.set(key, value, ttl);
        }
        else if (cmd == "DEL")
        {
            string key;
            ss >> key;
            kv.del(key);
        }
    }
}

Server::Server(int port, int num_threads) : pool(num_threads), aof("data/appendonly.aof")
{
    this->port = port;
}

void Server::start()
{
    // 1. Create socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == 0)
    {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // 2. Bind
    sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0)
    {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }

    // 3. Listen
    if (listen(server_fd, 3) < 0)
    {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    load_from_aof(kv);

    cout << "Server listening on port " << port << endl;

    int addrlen = sizeof(address);

    while (true)
    {
        // 4. Accept client
        int new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t *)&addrlen);

        if (new_socket < 0)
        {
            perror("accept");
            continue;
        }

        pool.enqueue([this, new_socket]()
                     {

    char buffer[1024] = {0};

    while (true) {
        memset(buffer, 0, sizeof(buffer));
        int valread = read(new_socket, buffer, 1024);

        if (valread <= 0) {
            cout << "Client disconnected\n";
            close(new_socket);
            break;
        }

        string input(buffer);
        stringstream ss(input);
        string command;
        ss >> command;

        string response;

if (command == "SET") {
    string key, value;
    ss >> key >> value;

    int ttl = -1;
    string extra;

    if (ss >> extra) {
        if (extra == "EX") {
            ss >> ttl;
        }
    }

    kv.set(key, value, ttl);

    string cmd = "SET " + key + " " + value;
    if (ttl != -1) {
        cmd += " EX " + to_string(ttl);
    }
    cmd += "\n";

    aof.log(cmd);

    response = "OK\n";
}
        else if (command == "GET") {
            string key;
            ss >> key;
            auto res = kv.get(key);

            response = res.first ? res.second + "\n" : "Key not found\n";
        }
        else if (command == "DEL") {
            string key;
            ss >> key;
            bool success = kv.del(key);

            response = success ? "OK\n" : "Key not found\n";
                        if (success) {
    string cmd = "DEL " + key + "\n";
    aof.log(cmd);
}
        }
        else if (command == "COUNT") {
    response = to_string(kv.count()) + "\n";
}
else if (command == "KEYS") {
    vector<string> all_keys = kv.keys();

    if (all_keys.empty()) {
        response = "No keys\n";
    } else {
        for (const string& key : all_keys) {
            response += key + " ";
        }
        response += "\n";
    }
}

else if (command == "STATS") {
    response = kv.stats();
}

else if (command == "HELP")
{
    response =
        "Supported Commands:\n"
        "SET <key> <value>\n"
        "SET <key> <value> EX <seconds>\n"
        "GET <key>\n"
        "DEL <key>\n"
        "COUNT\n"
        "KEYS\n"
        "STATS\n"
        "HELP\n"
        "EXIT\n";
}
else if (command == "EXIT")
{
    response = "Goodbye from Mini Redis!\n";
    send(new_socket, response.c_str(), response.size(), 0);
    close(new_socket);
    return;
}
        else {
            response = "Invalid command\n";
        }

        send(new_socket, response.c_str(), response.size(), 0);
    } });
    }
}