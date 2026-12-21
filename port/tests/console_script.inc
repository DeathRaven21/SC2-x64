static int Run(unsigned count) {
    Setup();
    Listing(true);
    Listing(false);
    Execute("CON_Echo; con_EchO hello \"a;b\"; CON_ExecuteLastCommand",0);
    Execute("CON_ListCommands",0);
    Execute("CON_DumpCommandsForWiki",0);
    Execute("copy \"a b\" \"//h\" \"\" end",0);
    Execute("copy",0);
    Execute("CAP foo; copy bar;#bye",0);
    Execute("cap \"quoted text\" ; unknown; next",1);
    Execute("CON_ExecuteLastCommand",0);
    Execute("",1);
    Execute("",2);
    Execute("",3);
    Repeat();

    constexpr unsigned N=24;
    const char* names[N]={"a","Ab","ace","Z","ABC","aBc","Echo","b","long_name_over_15_bytes",
        "x1","x11","X2","X","X1234567890123456789012345678","foo","FOO1","foo2","foo3","foo4",
        "eCho","cop","ZERO","42","bb"};
    const char* prefixes[]={"a","A","abc","foO","x","x1","CON_","c","",nullptr,"z","absent","ECh","LO"};
    bool live[N]{};
    floats::Random rng{0x420dc0};
    for (unsigned i=0;i<count;++i) {
        unsigned j=rng.Next()%N;
        std::printf("%u ",i);
        if (live[j]) Remove(j);
        else Add(j,names[j],j&1?"help":"a long help string with many words");
        live[j]=!live[j];
        Find(names[j]);
        Find(names[rng.Next()%N]);
        Complete(prefixes[rng.Next()%14]);
        if (i%109==0) Listing((i/109)&1);
        if (i%311==0) Execute("con_dumpcommandsforwiki",0);
        if (i%151==0) Execute("CON_LISTCOMMANDS",0);
        std::string text=names[rng.Next()%N];
        text+=" arg "; text+=std::to_string(i);
        if (i%6==1) text+=";copy \"a b\" \"\"";
        if (i%7==3) text+=";con_echo text //comment";
        if (i%5==1) text+="; unknown \"abc def\" ; ";
        Execute(text.c_str(),i%6);
        if (i%13==0) Repeat();
        if (i%19==0) Execute("con_executelastcommand",0);
        History();
        std::putchar('\n');
    }
    for (unsigned i=0;i<N;++i) if (live[i]) Remove(i);
    Listing(true);
    Finish();
    return 0;
}
