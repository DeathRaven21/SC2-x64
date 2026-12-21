static int Exercise(unsigned count) {
    static const char* const names[]{"con_TestVarBool","con_TestVar","con_TestVarUByte",
        "con_TestVarFloat","con_TestVarStr","uint"};
    static const char* const words[]{"ON","off","True","FaLse","ToG","show","junk","007","123abc",
        "0xFa3b","-345","0","-0","2.5","0XFFFFFFFF","1.25e-2","1.2d2","-0x1","+27",
        "2147483647","-2147483648","4294967295","-98273.1234567","0x2f.8","\"two words\"","\"\""};
    static const char* const ops[]{"=","+=","-=","*=","/=","%=","&=","|=","^="};
    static const char* const values[]{"27","2","-13","-7","15.99","-999999","123456789","3.14159","00123",
        "\"4690 with additional words\"","23.654399","-256","42","5e2"};
    floats::Random rng{0x421340};
    for (auto* name:names) Execute(name);
    Status();
    for (unsigned i=0;i<count;++i) {
        unsigned index=(i/5+i%5)%6;
        const char* name=names[index];
        SetNumbers(rng);
        std::string line=name;
        unsigned mode=(i/6)%13;
        if (mode<9) {
            line+=" "; line+=ops[mode]; line+=" "; line+=values[rng.Next()%14];
        } else if (mode<12) {
            line+=" "; line+=words[rng.Next()%26];
        }
        if (mode==11) line+=" ignore extra";
        std::printf("%u %s ",i,line.c_str());
        Execute(line.c_str());
        if (i%23==0) Execute(name);
        Status();
    }
    return 0;
}
