namespace resourceconsole {
static const char* names[]={"res_SpewLoadSpam","res_EnablePrefetching","res_PrefetcherActivityDelay",
                            "res_AfterPrefetchDelay"};
static void Run(int count) {
    const char* boolean[]={"", "show","on","Off","True","false","tog","4","= 0","= -10"};
    const char* arithmetic[]={"","= ","+= ","-= ","*= ","/= ","%= ","&= ","|= ","^= "};
    floats::Random random{0x1065690};
    Status();
    for (int i=0;i<count;++i) {
        char line[128];
        std::snprintf(line,sizeof(line),"res_SpewLoadSpam %s",boolean[random.Next()%10]);
        Execute(line);
        std::snprintf(line,sizeof(line),"res_enableprefetching %s",boolean[random.Next()%10]);
        Execute(line);
        std::snprintf(line,sizeof(line),"res_PrefetcherActivityDelay %s%u.%04u",
                      arithmetic[random.Next()%6],1+random.Next()%6,random.Next()%10000);
        Execute(line);
        std::snprintf(line,sizeof(line),"res_AfterPrefetchDelay %s%u",arithmetic[random.Next()%10],
                      1+random.Next()%5000);
        Execute(line);
        if (i%17==0) Execute("res_AfterPrefetchDelay");
        if (i%19==0) Execute("res_PrefetcherActivityDelay");
        Status();
    }
}
} // namespace resourceconsole
