#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
static void Print(const std::vector<std::string>& parts) {
    for (auto& part:parts) std::printf("[%s]",part.c_str());
}
static void Inspect(const char* s,const char* append);
static int Run(int n) {
    static const char* cases[]{
        "",".","..","A:/","A:","C:relative","//","/","///","////","\\\\server\\share",
        "//server","//server/","//server//sub///path","C://Windows/foo/../dir///",
        "//:prefix//path","./\\",".//..","./../a","./a/./../b","a/../../b",
        "a/b/../.","a/../b/./c/.","a/.a/../b","./aa/../","a\\..\\","a//././",
        "a//b/c/.../../","/../../b","../foo/./b.txt","../../../SC2 Game Copy/",
        "D:Example\\data.scd\\","C:/bar/..","a/../../../a","c:/../a","a/.b/.."
    };
    unsigned x = 0x47b420;
    auto pick = [&](unsigned count) {
        x = 1664525*x + 1013904223;
        return (x >> 12) % count;
    };
    const char* prefixes[]{"","./","../","/","//host/","///","c:","D:/","//:C:/","//server//"};
    const char* tokens[]{"a",".","..","foo",".x","ab.","x.","long_filename","x.a","file.symlink","dir"};
    const char* slash[]{"/","//","\\","\\/","///"};
    for (int i=0; i<n; ++i) {
        std::string s;
        if (unsigned(i)<sizeof(cases)/sizeof(*cases)) s=cases[i];
        else {
            s=prefixes[pick(10)];
            unsigned count=pick(10);
            for (unsigned j=0; j<count; ++j) {
                s+=tokens[pick(11)];
                if (j+1<count || pick(2)) s+=slash[pick(5)];
            }
        }
        auto suffix=cases[pick(unsigned(sizeof(cases)/sizeof(*cases)))];
        std::printf("%s %s ",s.c_str(),suffix);
        Inspect(s.c_str(),suffix);
        std::putchar('\n');
    }
    return 0;
}
