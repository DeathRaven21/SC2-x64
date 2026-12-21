#pragma once
#include <string>

// Keep results independent of the actual test checkout and current drive.
static int TestDrive() { return 5; }
static std::string TestCwd() { return "E:\\SC2 root\\cwd"; }
static std::string TestDriveCwd(int drive) {
    return "X:\\per-drive\\" + std::to_string(drive);
}
