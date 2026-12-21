static int Exercise(unsigned count) {
    Setup();
    floats::Random random{0x41a440};
    for (U k=0;k<count;++k) {
        if (k==0 || k==500) {
            _putenv_s("TZ",k ? "EST5EDT" : "UTC0");
            _tzset();
        }
        perf::iteration=k;
        perf::Start();
        Tree t;
        std::printf("%u ",k);
        Probe(random.Value());
        static const char* numbers[]{"1.5"," -2.25 ","1e3","0x7F","-0x11","0xFFFFFFFF","abc","0",
            "12bad","", "   ", "0.5e-5", "4294967296", "2\0abc", "0X80000001", "2147483647",
            "1.21e10","1d3","1e+","-inf","NaN","+nan(0x1)","0x1.5p2","0x42 ", "3e-38","5e-45",
            "6e55","-1.125","  .25","0x00x","027"," -0"};
        const auto* text=numbers[k%32];
        Numbers(random.Value(),text,k%32==13?5u:U(std::strlen(text)));
        const char* names[]={"","stats.txt","test report with a long name.log",nullptr};
        Begin(t,names[(k/7)%4],random.Value());
        std::printf("%d %d [%s]\n",int(t.stats.mLogging),t.stats.mFrame,t.stats.mLogName.c_str());
        for (unsigned i=0;i<k%6;++i) Record(t,random.Value());
        End(t,k%7);
        std::printf("%d %d [%s] [%s] %u\n",int(t.stats.mLogging),t.stats.mFrame,
                    t.stats.mLogPath.c_str(),perf::filename.c_str(),perf::calls);
        std::fwrite(perf::output.data(),1,perf::output.size(),stdout);
        if (k%3==0) End(t,(k/7)%7);
    }
    Finish();
    return 0;
}
