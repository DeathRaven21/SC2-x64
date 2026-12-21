static int Exercise(unsigned count) {
    Setup();
    floats::Random random{0x41f790};
    const char* const args[]={"game.exe","/HELP","-RUN","/run","/run","name with spaces",
        "","0123456789abcdef","very_long_parameter_value_that_uses_the_heap","0","42","/x","/y",
        "mixedCASE","a\tb","-1","value%08x","/End"};
    for (unsigned k=0;k<count;++k) {
        const char* argv[21]={"game.exe"};
        int argc=k%21;
        const char* key=argc>1?"/RuN":"game.exe";
        for (int i=1;i<argc;++i) argv[i]=args[1+random.Next()%17];
        if (argc>1) {
            if (k%3==0) argv[1]="/run";
            if (k%4==0) argv[argc-1]="/RUN";
            if (k%3==1) key=argv[argc-1];
            if (k%3==2) key=args[random.Next()%18];
        }
        std::printf("%u ",k);
        Query(argc,argv,key,(k/3)%7,random.Next()%6);
        std::putchar('\n');
    }
    Finish();
    return 0;
}
