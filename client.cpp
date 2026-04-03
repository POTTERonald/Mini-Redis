#include <arpa/inet.h>
#include <cstring>
#include <iostream>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

using namespace std;

int main()
{
    // 1. Create socket
    int sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        cerr << "Failed to create socket\n";
        return 1;
    }

    // 2. Server address setup
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);

    if (inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr) <= 0)
    {
        cerr << "Invalid server address\n";
        return 1;
    }

    // 3. Connect to server
    if (connect(sock, (sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        cerr << "Could not connect to Mini Redis.\n";
        cerr << "Make sure the server is running.\n";
        return 1;
    }

    // 4. Welcome message
    cout << "========================================\n";
    cout << "      Welcome to Mini Redis v1.0\n";
    cout << "========================================\n";
    cout << "Connected to local server on port 8080\n";
    cout << "Type HELP to see supported commands\n";
    cout << "Type EXIT to quit\n";
    cout << "========================================\n\n";

    string input;
    char buffer[4096];

    // 5. Main shell loop
    while (true)
    {
        cout << "mini-redis> ";
        getline(cin, input);

        if (input.empty())
        {
            continue;
        }

        // Add newline because server expects commands ending with \n
        input += "\n";

        // Send command to server
        int sent = send(sock, input.c_str(), input.size(), 0);

        if (sent < 0)
        {
            cerr << "Failed to send command\n";
            break;
        }

        // Read server response
        memset(buffer, 0, sizeof(buffer));

        int bytes = read(sock, buffer, sizeof(buffer) - 1);

        if (bytes <= 0)
        {
            cout << "\nDisconnected from server\n";
            break;
        }

        cout << buffer;

        // If user typed EXIT, leave shell
        if (input == "EXIT\n")
        {
            break;
        }
    }

    close(sock);
    return 0;
}