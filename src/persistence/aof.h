#pragma once
#include <string>
#include <fstream>
#include <mutex>

using namespace std;

class AOF {
private:
    ofstream file;
    mutex mtx;

public:
    AOF(const string& filename);
    void log(const string& command);
};