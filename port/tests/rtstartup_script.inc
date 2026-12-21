static const char* const extraNames[]={"null key","middle","earlier","later","duplicate"};
static const char* const extraKeys[]={nullptr,".?AVMiddle@@",".?AVEarlier@@",".?AVSecond@@",".?AVMiddle@@"};
static void Add(unsigned);
static void OnInit(unsigned i) {
    if (i==1) {
        Add(3);
        Add(2);
    }
}
static int Run(unsigned trials) {
    Register();
    Initialize();
    auto count=Count();
    if (count!=40) std::abort();
    for (unsigned i=0;i<count;++i) {
        auto type=At(i);
        const char* name=Name(type);
        if (Find(name)!=type) std::abort();
        std::printf("%u %s %u ",i,name,Flags(type));
        for (unsigned j=0;j<count;++j)
            std::printf("%d",int(InstanceOf(type,At(j))));
        std::putchar('\n');
    }
    Initialize();
    if (Count()!=count) std::abort();
    for (unsigned i=0;i<trials;++i) {
        auto t=At((i*7+3)%count);
        auto b=At((i*13+i/count)%count);
        ExerciseBase(t,b,i);
        std::printf("%u %d %d\n",i,int(IsClass(t,b)),int(InstanceOf(t,b)));
    }
    // Register a duplicate descriptor, a null key, and a pair of new
    // entries straddling the current key during iteration.
    Add(1);
    Add(0);
    Add(4);
    for (unsigned pass=0;pass<3;++pass) {
        Initialize();
        std::printf("pass %u",pass);
        for (unsigned i=count;i<Count();++i) std::printf(" [%s]",Name(At(i)));
        std::putchar('\n');
    }
    if (Count()!=count+4 || Find(extraNames[4])) std::abort();
    return 0;
}
