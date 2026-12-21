static void Dump(Node& node) {
    std::printf("(%s %d %d %d [%s]",node.mName.c_str(),int(node.mType),
                int(node.mMode),int(node.mValue),node.mString.c_str());
    for (Node* child=node.FirstChild();child;child=child->NextSibling()) Dump(*child);
    std::putchar(')');
}
static void State(Session& session) {
    const auto& stats=session.stats;
    std::printf("%d %d [%s] [%s] [%s] %u\n",stats.mFrame,int(stats.mLogging),stats.mLogName.c_str(),
                stats.mLogPath.c_str(),perf::filename.c_str(),perf::calls);
}
static int Exercise(unsigned count) {
    floats::Random rng{0x419e10};
    _putenv_s("TZ","UTC0");
    _tzset();
    for (unsigned i=0;i<count;++i) {
        Session session;
        perf::iteration=i;
        perf::Start();
        if (!i) for (auto* name:{"PrintStats","ClearStats","BeginLoggingStats","EndLoggingStats"})
            Describe(session,name);
        Execute(session,"EndLoggingStats");
        if (i%3==0) Lookup(session,"Boogers_Farts").mMode=1;
        Lookup(session,"Temporary_Branch").mValue=int(rng.Next()%512);
        Execute(session,"printstats");
        Lookup(session,"Insert").mMode=1;
        if (i%2==0) Execute(session,"PrintStats ignored");
        Dump(*session.stats.Root());
        std::putchar('\n');
        const char* begin[]{"BeginLoggingStats","BeginLoggingStats ignored.log",
            "BeginLoggingStats selected.log extra","BeginLoggingStats \"long log name here.log\" end",
            "BeginLoggingStats \"\" 1"};
        Execute(session,begin[i%5]);
        State(session);
        for (unsigned frame=0;frame<i%7;++frame) {
            Lookup(session,"Temporary_Branch").mValue=int(rng.Next()%65536);
            Record(session);
        }
        if (i%4==0) Execute(session,begin[(i/4)%5]);
        const char* clear[]{"ClearStats Temporary 1","ClearStats Missing 0","ClearStats Boogers_Farts 1",
            "ClearStats Really 2","ClearStats Temporary_Branch extra","ClearStats Insert 0"};
        Clear(session,clear[i%6]);
        // On the x86 image reuse the cache only if its items survived.
        if (i%6==0 || i%6==1 || i%6==4) Execute(session,"PrintStats");
        Dump(*session.stats.Root());
        std::putchar('\n');
        State(session);
        Execute(session,"EndLoggingStats unused; EndLoggingStats");
        State(session);
        std::fwrite(perf::output.data(),1,perf::output.size(),stdout);
    }
    return 0;
}
