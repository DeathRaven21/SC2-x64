#include <cstring>
static unsigned Hash(const char* p, int n) {
    unsigned h = 0;
    for (int i = 0; i < n; ++i) h = (h ^ static_cast<unsigned char>(p[i])) * 16777619u;
    return h;
}
static void Capture(const char* p) {
    int n = int(strlen(p));
    printf("debug %d %08x\n", n, Hash(p,n));
}
static unsigned seed = 0xb7b330;
static unsigned Pick(unsigned n) {
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
    return seed % n;
}
static int Run(int count) {
    {
        Debug d;
        printf("flush %d\n", d.Flush());
        for (int i = 0; i < 2103; ++i) {
            int c = i == 934 ? 0 : int(1 + Pick(255));
            int result = i % 700 == 0 ? d.Overflow(-1) : i % 599 == 0 ? d.Overflow(c) : d.Put(c);
            printf("%d %d\n", result, d.Left());
        }
    }
    {
        Pipe p;
        p.Write("abc", 3);
        p.Flush();
        printf("peek %d\n", p.Peek());
        p.Write("de", 2);
        p.Flush();
        char out[10]{};
        int n = p.Read(out, 9);
        printf("extended %d %s\n", n, out);
    }
    Pipe p;
    static const int sizes[] = {0,1,2,127,4095,4096,4097,8191,8192,8193,22000};
    char input[22000], output[22000];
    for (char& c : input) c = char(Pick(256));
    for (int i = 0; i < count; ++i) {
        int op = Pick(10);
        if (p.Ready() > 65536) op = 9;
        int n = sizes[Pick(sizeof sizes / sizeof *sizes)];
        int result;
        if (op < 2) result = p.Overflow(int(Pick(257)) - 1);
        else if (op < 4) result = p.Write(input,n);
        else if (op < 6) result = p.Flush();
        else if (op == 6) result = p.Peek();
        else {
            memset(output, 0x5a, n);
            result = p.Read(output, n);
            printf("%08x ", Hash(output, n));
        }
        printf("%d %d %d %d %d %d\n", op,n,result,p.Ready(),p.Visible(),p.Left());
    }
    return 0;
}
