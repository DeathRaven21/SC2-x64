namespace scrtabs {
static int Run(unsigned n) {
    Start();
    const char* paths[]={"/a.lua","/A.LUA","/subdir/file.lua","/b.lua","C:\\test\\longer-name.lua",
                         "/folder.with.dot/file","/x/a.lua","/x/y/z.lua","missing","cannot-open",""};
    U random=0x54d3a442;
    auto Next=[&] { random=random*1664525u+1013904223u;return random>>8; };
    for (U i=0;i<n;++i) {
        const U op=i<12?0:Next()%19;
        const char* path=paths[i<11?i:Next()%11];
        int line=int(Next()%9)-1;
        if (!(i%93)) content=i%2?"needle\nb\nneedle\n":"needle\nb\nc\nneedle\ntext\n";
        std::printf("\n%u",i);
        Act(op,path,line);
        Show();
    }
    Finish();
    std::putchar('\n');
    return 0;
}
} // namespace scrtabs
