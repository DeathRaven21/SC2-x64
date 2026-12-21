static int Run(U count,const char* path) {
    Register();
    Check(helpers==13);
    {
        Set a,b;
        Check(!Different(a,b));
        First(b)=1;
        Check(Different(a,b));
        First(a)=1;
        Resize(a,5);
        Check(Different(a,b));
        Resize(b,5);
        for (U i : {0u,1u,0x7fffffffu,0x80000000u,~0u}) {
            Fill(Element(a,0),Element(a,4),i);
            for (U j=0; j<4; ++j) *Element(b,j)=i;
            Check(!Different(a,b));
            *Element(b,4)=1;
            Check(Different(a,b));
            *Element(b,4)=0;
            std::printf("bounds %u %u %u %u\n",Min(i,1),Max(i,1),Min(1,i),Max(1,i));
        }
    }
    std::printf("helpers %u\n",helpers);
    Metadata(false);
    FILE* f=std::fopen(path,"w+b");
    Check(f!=nullptr);
    {
        Writer out(f);
        Metadata(true);
        Set s;
        for (U i=0; i<count; ++i) {
            Record r(i);
            First(s)=r.first;
            auto old=Size(s);
            Resize(s,r.n);
            Check(Size(s)==r.n);
            for (U j=old; j<r.n; ++j) Check(!*Element(s,j));
            for (U j=0; j<r.n; ++j) *Element(s,j)=r.words[j];
            if (!(i%31) || i<15) Inspect(s);
            out.Write(s,i%8);
        }
    }
    Bytes(f);
    {
        Reader in(f);
        Set s;
        Resize(s,13);
        Pad(s)=0xdeadbeefu;
        for (U i=0; i<count; ++i) {
            Record r(i);
            First(s)=~r.first;
            in.Read(s,i%8);
            Check(First(s)==r.first && Pad(s)==0xdeadbeefu);
            Check(Size(s)==r.n);
            for (U j=0; j<r.n; ++j) Check(*Element(s,j)==r.words[j]);
            std::printf("%u %u %u\n",First(s),Size(s),Capacity(s));
            if (i<15) Inspect(s);
        }
        Check(std::fgetc(f)==EOF && !std::ferror(f));
    }
    std::fclose(f);
    std::remove(path);
    Finish();
    return 0;
}
