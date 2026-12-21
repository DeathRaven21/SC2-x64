namespace bartest {
static uint32_t Hash(uint32_t hash,int64_t word) {
    return (hash*33+uint32_t(word))*33+uint32_t(uint64_t(word)>>32);
}
template<class T> static void Print(const T& vector) {
    uint32_t hash=0;
    for (auto* entry=vector.begin();entry!=vector.end();++entry) {
        hash=Hash(Hash(Hash(hash,entry->start),entry->end),entry->color);
        for (const char* c=entry->name;*c;++c) hash=hash*33+unsigned(*c);
    }
    std::printf(" %u:%u:%08x",unsigned(vector.size()),unsigned(vector.capacity()),hash);
}
static void Run(int count) {
    static const char* names[]={"Main","Build","simulate","Submit","main","wait for resources"};
    static const float periods[]={-1,0,0.125f,0.25f,1.f,3.f,100.f};
    Snapshot(-1);
    for (int i=0;i<count;++i) {
        if (i%3) Color(unsigned(i)*0x534321u);
        Show(i%3==0);
        std::printf("\n%d",i);
        {
            Scope outer(names[i%6]);
            if (i%11==0) Snapshot(periods[i%7]);
            if (i%5) {
                Scope inner(names[(i+1)%6]);
                if (i&1) Color(0xff440044u);
                if (i%4==1) {
                    Scope nested(names[2]);
                    if (i%13==1) Snapshot(periods[(i+2)%7]);
                }
                if (i%7==0) Mark(names[5]);
            }
            if (i%4==2) Mark(names[0]);
        }
        Snapshot(i%173==0 ? -1.f : 0.375f);
    }
    Snapshot(-1);
    Show(false);
    Clear();
    Snapshot(-1);
}
} // namespace bartest
