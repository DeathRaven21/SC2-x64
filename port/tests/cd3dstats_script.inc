static void Dump() {
    for (auto* path : paths) {
        if (auto* item = Lookup(path,false)) {
            floats::Print(U(item->mValue));
            floats::Print(U(item->mType));
            floats::Print(U(item->mMode));
        } else std::putchar('-');
    }
    std::putchar('\n');
}

static int Run(unsigned n) {
    auto* vertex = Lookup(paths[2],true);
    vertex->mType = 1;
    vertex->mMode = 1;
    vertex->mValue = -7;
    Lookup(paths[5],true)->mMode = 2;
    Dump();
    floats::Print(Increment(0,27,false));
    floats::Print(Increment(0,-30,true));
    floats::Print(Increment(1,100,true));
    Dump();
    floats::Random random{0x43be390fu};
    for (unsigned i = 0; i < n; ++i) {
        if (i % 29 == 8) Reset();
        if (i % 13 == 3) {
            auto* item = Lookup(paths[random.Next() % 10],true);
            item->mMode = 1 + int(random.Next() & 1);
            item->mValue = int(random.Next());
        }
        unsigned op = random.Next() & 3;
        int delta = int(random.Next());
        floats::Print(Increment(op,delta,(random.Next() & 1) != 0));
        Dump();
    }
    Finish();
    return 0;
}
