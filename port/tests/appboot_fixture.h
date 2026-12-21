#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace appboot {
static unsigned trial,opened,reads;
static bool fail;
static void Check(bool value) {
    if (!value) {
        std::fprintf(stderr,"app boot check failed in trial %u\n",trial);
        std::abort();
    }
}
static const wchar_t* Command() { return L"\"mock_appboot\\app fixture.exe\" /test"; }
static bool Open(const char* path) {
    ++opened;
    std::printf("O[%s]",path);
    return !fail;
}
static const char* Read(const char* path) {
    ++reads;
    auto root=std::strstr(path,"mock_appboot\\");
    Check(root!=nullptr);
    std::printf("R[%s]",root);
    switch (trial%7) {
    case 0: return "";
    case 1: return "path=false";
    default: return "path={}";
    }
}
static void Exercise(int argc,const char* const* argv);
static int Run(unsigned count) {
    const char* names[]{"test","one.sclog","dir\\long test name without an extension",
                        "dir.name/sub.log","leaf.","file.test.old","","log with spaces"};
    for (trial=0;trial<count;++trial) {
        opened=reads=0;
        fail=trial%3==1;
        std::vector<const char*> args{"app","/foo"};
        if (trial%4==1) {
            args.push_back("/INIT");
            args.push_back("other.lua");
        }
        if (trial%11) {
            args.push_back(trial%2?"/Log":"/LOG");
            if (trial%11!=1) args.push_back(names[trial%8]);
            if (trial%11==2) { args.push_back("/log");args.push_back("second"); }
        }
        std::printf("%u ",trial);
        Exercise(int(args.size()),args.data());
        Check(reads==1 && opened==unsigned(trial%11>1));
        std::putchar('\n');
    }
    return 0;
}
} // namespace appboot
