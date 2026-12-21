static void Delivered(unsigned key) {
    Check(IsCurrent());
    std::printf("deliver %u %d\n", key, live);
}
static int Run(unsigned count) {
    Check(!ThreadId() && !IsCurrent());
    for (unsigned i = 0; i < count; ++i) {
        if (i % 29 == 1) Register();
        const unsigned id = ThreadId();
        std::printf("%u %d %d ", i, id != 0, IsCurrent());
        bool other = (i % 4 == 2);
        auto target = i % 7 == 3 ? id ^ 0x80000000u : (i % 3 == 1 ? id : 0u);
        const bool queued = Post(i * 347u + 5, target, other);
        std::printf("%d %d\n", queued, live);
        if (i % 9 == 5 || i % 11 == 3) {
            Drain();
            Check(!live);
        }
    }
    Drain();
    Check(!live);
    return 0;
}
