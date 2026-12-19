#include <cstdio>
#include <iostream>
#include <cstring>
#include <unistd.h>
#include "pf.h"
#include "pf_internal.h"
#include "pf_hashtable.h"

using namespace std;

#define FILE1 "file1"
#define FILE2 "file2"

// RC WriteFile

int main() {
    RC rc;

    cerr.flush();
    cout.flush();
    cout << "Starting PF layer test.\n";
    cout.flush();

    unlink(FILE1);
    unlink(FILE2);
    
}