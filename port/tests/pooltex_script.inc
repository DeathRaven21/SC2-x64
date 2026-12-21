namespace pool {
static int Archives() {
    real=true;
    Start();
    {
        char pack[1024],member[1024];
        Check(std::fgets(pack,sizeof pack,stdin));
        pack[std::strcspn(pack,"\r\n")]=0;
        auto mounted=MountPack(pack);
        Check(bool(mounted));
        while (std::fgets(member,sizeof member,stdin)) {
            member[std::strcspn(member,"\r\n")]=0;
            auto name=std::string(pack)+"/"+member;
            uploads=0;
            LoadPackFile(name.c_str());
            Check(uploads==1);
        }
    }
    Stop();
    return 0;
}
static int Run(U cases) {
    Start();
    floats::Random rng{0x2bb1c480};
    for (U n=0;n<cases;++n) {
        bytes=1+rng.Next()%blob.size();
        for (U i=0;i<bytes;++i) blob[i]=char(rng.Next());
        U flags=rng.Next(),skip=rng.Next()%8;
        ready=readFailed=requestFailed=dropFallback=false;
        BeginFiles();
        Dump();
        Stage(path,0);
        Stage(path,1);
        Load(0,0x28,alias,flags,false);
        Load(1,0x28,path,flags,true);
        Load(2,0x38,path);
        Load(3,0x3c,"from_bytes.dds");
        Load(4,0x28,absent,flags,false);
        Load(5,0x28,absent,flags,true);
        Load(6,0x2c,absent,flags,bool(n&1));
        Load(7,0x30,path,flags,false);
        Load(8,0x30,other,~flags,true);
        Load(9,0x30,absent,0,false);
        Load(10,0x30,"/MISSING.DDS",flags,true);
        Load(11,0x38,absent);
        Load(12,0x28,alias,flags,false);
        Compare(0,12);
        Compare(1,2);
        Compare(7,8);
        Compare(9,10);
        Dump();
        Request(path);
        requestFailed=true;
        Request(alias);
        requestFailed=false;
        Load(13,0x2c,path,flags,true);
        Ready(13);
        ready=true;
        Ready(13);
        if (n&1) Ready(6);
        Dump();
        DropFile(1);
        DropFile(8);
        DropFile(12);
        DropFile(0);
        Dump();
        for (U action=0;action<7;++action) {
            Notify(other,action);
            Notify("my/light.HlSl",action);
        }
        Notify("not_present.png",1);
        Notify("from_bytes.dds",3);
        Dump();
        readFailed=bool(n&2);
        SetSkip(skip);
        Dump();
        readFailed=false;
        SetSkip(skip);
        Dump();
        dropFallback=true;
        Load(14,0x28,absent,flags,true);
        Load(15,0x2c,absent,flags,true);
        Load(16,0x38,absent);
        // Rotations in the original name tree, SSO boundaries and retained failures.
        for (auto* name : {"s.dds","1.dds","C.dds","12345678901.dds","123456789012.dds",
                           "c.DDS","D.DDS","z.dds","b.dds","/q.dds","_a.dds","../s.dds",
                           "\xc3\xa9.dds","\xc3\x89.DDS",""}) {
            DropFile(16);
            Load(16,0x30,name,flags,false);
        }
        Dump();
        EndFiles();
        std::putchar('\n');
    }
    Stop();
    return 0;
}
} // namespace pool
