static void Event(unsigned code, unsigned flags, unsigned type, const char* name, unsigned id, unsigned extra) {
    printf("%08x %x %x %s %x %x\n", code,flags,type,name,id,extra);
}
static int Run() {
    const unsigned cases[] = {0,1,2,3,5,6,8,13,14,18,32,50,87,112,123,145,183,206,258,995,997,10061,
                              0xdeadbeef,0xf1234567,0xffffffff};
    for (auto value : cases) {
        auto text = Message(value);
        printf("%08x ",value);
        for (unsigned char c : text) printf("%02x",c);
        putchar('\n');
    }
    Name("sim");
    Name("render worker");
    Name("");
    Disable();
    Name("disabled");
    Disable();
    return 0;
}
