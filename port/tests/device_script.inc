static int Run(int n) {
    floats::Random rng{0xb95e10};
    if (Start(0) || Start(99) || !Start(1)) return 3;
    for (int i=0; i<n; ++i) {
        if (i%19 == 0) {
            if (i%57 == 0 && Start(7)) return 4;
            if (!Start(1 + i%2)) return 5;
        }
        Request q{unsigned(i%4),rng.Next()%7,rng.Next()%7,rng.Next()%7,rng.Next()%6,
                  rng.Next(),rng.Next(),rng.Next()};
        if (i%9 == 0) q.second = q.first;
        wanted = rng.Next()%7;
        op = i%9 + 9;
        auto key = rng.Next();
        if (Make(key) != wanted) return 6;
        Apply(q);
        Counts();
        floats::Print(events);
        std::puts("");
    }
    Finish();
    Finish();
    Counts();
    floats::Print(events);
    std::puts("");
    return 0;
}
