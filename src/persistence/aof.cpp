#include "aof.h"
#include<iostream>

using namespace std;

AOF::AOF(const string &filename)
{
    file.open(filename, ios::app); // append mode
    if (!file.is_open())
    {
        cerr << "Failed to open AOF file\n";
    }
}

void AOF::log(const string &command)
{
    lock_guard<mutex> lock(mtx);
    file << command;
    file.flush(); // ensure it's written to disk
}