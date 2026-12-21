#pragma once
#include <cstdlib>
#include <string>
#include <vector>

struct Result {
    std::string bytes;
    int attached = 0, deleted = 0, syncs = 0, bad = 0;
};
