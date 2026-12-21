static unsigned seed = 0xb825c0;
static unsigned Pick(unsigned n) {
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
    return seed % n;
}
static void State(Pipe& p) {
    printf(" r%d,%d w%d,%d b%u e%d\n", int(p.mReadPos-p.mReadStart),
        int(p.mReadEnd-p.mReadPos), int(p.mWritePos-p.mWriteStart),
        int(p.mWriteEnd-p.mWritePos), p.Buffered(), p.VirtAtEnd());
}
static int Run(int count) {
    const unsigned sizes[] = {0,1,2,127,4095,4096,4097,8191,8192,8193,16384};
    char source[16384], dest[16384];
    for (char& c : source) c = char(Pick(256));
    for (int i = 0; i < count; ++i) {
        Pipe p;
        bool closed = false;
        p.VirtWrite(source, sizes[i%11]);
        State(p);
        for (unsigned step = 0; step < 60; ++step) {
            unsigned n = sizes[Pick(11)], op = Pick(10);
            if (step == 51) op = 9;
            if (op < 3) printf("W%u %d", n, p.VirtWrite(source,n));
            else if (op == 3) {
                unsigned bytes = Pick(17);
                for (unsigned j = 0; j < bytes; ++j) p.PutByte(source[j]);
                printf("put%u",bytes);
            } else if (op == 4) printf("flush %d",p.VirtFlush());
            else if (op == 5 && (closed || p.Buffered())) printf("byte %d",p.GetByte());
            else if (op == 9) {
                unsigned flags = step < 51 ? Pick(2) : 2 + Pick(2);
                printf("close%u %d",flags,p.Close(flags));
                if (flags & 2) closed = true;
            } else {
                bool wait = closed || (op == 6 && n <= p.Buffered());
                memset(dest,0x6c,n);
                unsigned got = wait ? p.VirtRead(dest,n) : p.VirtReadNonBlocking(dest,n);
                unsigned h = 0;
                for (unsigned j = 0; j < n; ++j) h = h * 31 + static_cast<unsigned char>(dest[j]);
                printf("r%d %u %u %08x",wait,n,got,h);
            }
            State(p);
        }
    }
    return 0;
}
