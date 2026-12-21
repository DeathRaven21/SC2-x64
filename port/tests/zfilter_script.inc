static unsigned rng = 0xb83730;
static unsigned Pick(unsigned n) {
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng % n;
}
static unsigned Hash(const std::string& s) {
    unsigned h = 0;
    for (unsigned char b : s) h = 16777619u * (h ^ b);
    return h;
}
bool Sink::VirtWrite(const char* p, unsigned n) {
    printf(" s%u",n);
    committed.append(mWriteStart, mWritePos);
    mWritePos = mWriteStart;
    committed.append(p,n);
    return !fail;
}
static std::string Feed(int i, int mode, const std::string& input, bool exhaust = true) {
    static const unsigned sizes[] = {0,1,37,1023,1024,1025,2049};
    Sink sink(sizes[i%7], i%4 == 1);
    printf("case%d/%d size%u",i,mode,unsigned(input.size()));
    {
        Filter f(sink,mode);
        auto show = [&](int result) {
            printf(" %d.%d%d:%d:%d",result, f.Ended(),f.Closed(),
                int(f.mWritePos-f.mWriteStart), int(sink.mWritePos-sink.mWriteStart));
        };
        show(f.Close(1));
        unsigned at = 0;
        while (at < input.size()) {
            unsigned n = 1 + Pick(6000);
            if (n > input.size()-at) n = unsigned(input.size())-at;
            if (Pick(8) == 0) {
                for (unsigned j = 0; j < n; ++j) f.PutByte(input[at+j]);
                show(2);
            } else show(f.VirtWrite(input.data()+at,n));
            at += n;
            if (Pick(5) == 0) show(f.VirtFlush());
        }
        if (exhaust) {
            show(f.Close(2));
            show(f.VirtFlush());
            show(f.VirtWrite("x",1));
            show(f.Close(3));
        }
    }
    sink.committed.append(sink.mWriteStart,sink.mWritePos);
    printf(" out%u %08x\n", unsigned(sink.committed.size()),Hash(sink.committed));
    if (mode == 1) {
        printf("data%d ",i);
        static const char digits[] = "0123456789abcdef";
        std::string hex;
        for (unsigned char x : sink.committed) {
            hex += digits[x >> 4];
            hex += digits[x & 15];
        }
        fwrite(hex.data(),1,hex.size(),stdout);
        putchar('\n');
    }
    return sink.committed;
}
static int Run(int count) {
    Feed(0,0,"");
    Feed(1,0,std::string("\x03\x00xyz",5));
    Feed(2,0,std::string("\xff\x01\x04",3));
    Feed(3,2,"invalid filter");
    {
        Sink sink(0,false);
        Filter f(sink,1);
        for (int i = 0; i < 3; ++i) {
            printf(" empty%d", f.VirtFlush());
            printf(" write%d", f.VirtWrite("",0));
            printf(" sync%d", f.VirtFlush());
            printf(" again%d", f.VirtFlush());
        }
        printf(" finish%d", f.Close(2));
        printf(" out%u %08x\\n", unsigned(sink.committed.size()), Hash(sink.committed));
    }
    for (int i = 0; i < count; ++i) {
        static const unsigned lengths[] = {0, 1, 15, 1023, 1024, 1025, 16383, 16384, 16385, 32769, 65536, 81200};
        std::string raw(lengths[i%12],0);
        for (unsigned j = 0; j < raw.size(); ++j) {
            unsigned v = Pick(256);
            switch ((i/12)%5) {
            case 0: raw[j] = char(v); break;
            case 1: raw[j] = char(j); break;
            case 2: raw[j] = char(v%4); break;
            case 3: raw[j] = 0; break;
            case 4: raw[j] = j > 4096 && v < 247 ? raw[j-4096] : char(v); break;
            }
        }
        if (i >= 400) {
            raw.resize(i == 400 ? 1048577 : 1+Pick(160000));
            unsigned alphabet = 1 + Pick(256);
            unsigned repeat = 1 + Pick(16135);
            for (unsigned j = 0; j < raw.size(); ++j) {
                unsigned p = Pick(256);
                if (i%4 == 0) raw[j] = char(p);
                else if (i%4 == 1) raw[j] = char(p%alphabet);
                else if (i%4 == 2) raw[j] = char((p & 127) ? j/10000 : p);
                else raw[j] = j >= repeat && p < 253 ? raw[j-repeat] : char(p);
            }
        }
        auto compressed = Feed(i,1,raw,i%8 != 0);
        auto decoded = Feed(i,0,compressed,i%7 != 0);
        if (decoded != raw) return 4;
        if (compressed.size() > 10 && i%9 == 0) {
            compressed.resize(compressed.size()/2);
            Feed(i,0,compressed);
        }
    }
    return 0;
}
