// Compare valid ring contents and every output rate bit. Padding in the
// original 24-byte record is uninitialized and is intentionally excluded.
template<class Entry>
void Summarize(const Entry* entries,unsigned count,uint64_t begin,uint64_t end) {
    uint32_t a=2166136261u,b=0;
    auto mix=[&](uint32_t word) {
        a=(a^word)*16777619u;
        b=((b<<7)|(b>>25))+(word^a);
    };
    for (unsigned i=0;i<count;++i) {
        mix(entries[i].direction);
        mix(uint32_t(entries[i].time));
        mix(uint32_t(entries[i].time>>32));
        mix(uint32_t(entries[i].bytes));
    }
    std::printf("%016llx %016llx %u %08x%08x ",(unsigned long long)begin,
                (unsigned long long)end,count,a,b);
}

void RunStats(int runs) {
    floats::Random rng{0x391f73e2};
    History history;
    Snapshot snapshot;
    Rates rates;
    uint64_t time=0;
    for (int i=0;i<runs;++i) {
        if (i%64==0) {
            history.Clear();
            static const uint64_t bases[]={0,0xffff0000u,0x7ffffffffffff000ULL,0x8000000000000000ULL};
            time=bases[(i/64)%4];
        }
        unsigned n=rng.Next()%130;
        switch (i%64) {
        case 0: n=0; break;
        case 1: n=1; break;
        case 2: n=4094; break;
        case 3: n=1; break;
        case 4: n=1; break;
        case 5: n=4096; break;
        }
        for (unsigned j=0;j<n;++j) {
            unsigned direction=rng.Next()&1;
            time+=(j%8)?rng.Next()%800:0;
            unsigned bytes=rng.Next();
            if (i%8!=7) bytes&=65535;
            history.Record(direction,time,int32_t(bytes));
        }
        uint64_t now=time;
        uint64_t duration=rng.Next()%1800000;
        switch (i%8) {
        case 0: duration=0; break;
        case 1: duration=now+1; break;          // unsigned subtraction underflows
        case 2: duration=now; break;            // the whole logical ring
        case 3: duration=now; --now; --duration; break;
        case 4: now+=100; duration=100; break;
        case 5: duration=now; break;
        }
        history.Get(snapshot,now,duration);
        snapshot.Summary();
        int count=i%41+1;
        uint64_t window=1+rng.Next()%300000;
        uint64_t from=now-(rng.Next()%850000),to=now+100;
        switch (i%13) {
        case 0: window=1; from=now; break;
        case 1: window=1000000; break;
        case 2: from=now; to=now; break;
        case 3: window=0x8000000000000000ULL; break;
        case 4: from=now; to=from-1; break;
        case 5: window=0; break;
        }
        rates.Compare(snapshot,count,from,to,window);
        std::putchar('\n');
    }
}
