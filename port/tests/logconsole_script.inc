#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

static void CheckHistory() {
    auto text=History();
    std::printf("%zu ",text.size());
    std::fwrite(text.data(),1,text.size(),stdout);
    std::putchar('\n');
}

static int Run(unsigned count) {
    CheckHistory();
    StartHistory();
    CheckHistory();
    for (unsigned i=0;i<count;++i) {
        if (i%12==0) Open();
        if (i%12==9) Close();
        auto token=std::to_string(i)+std::string((i*19)%97,'z');
        std::vector<std::string> args;
        for (unsigned k=0;k<i%7;++k) args.push_back(k%2 ? "" : token);
        auto text=Join(args,i%2 ? "::" : "");
        std::printf("%zu:%s\n",text.size(),text.c_str());
        switch (i%7) {
        case 0: Execute("Log"); break;
        case 1: Execute("lOg abc %s %d %%"); break;
        case 2: Execute("Log \"quoted words\" third; Log ok"); break;
        case 3: Execute(("Log \""+token+"\" x").c_str()); break;
        case 4: Execute("Log one \"\" two"); break;
        case 5: Execute("Log \"left\nright\""); break;
        case 6: Write(i%4,token.c_str()); break;
        }
        if (i%29==0) CheckHistory();
    }
    if (count && (count-1)%12<9) Close();
    CheckHistory();
    return 0;
}
