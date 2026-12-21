static int Run(U count) {
    Setup();
    floats::Random rng{0x4ee72baa};
    Ptr keep[9]{};
    for (U i = 0; i < count; ++i) {
        std::printf("%u ", i);
        Rect a{}, b{};
        for (auto* p : {&a, &b})
            *p = {int(rng.Next() % 15) - 5, int(rng.Next() % 15) - 5,
                  int(rng.Next() % 15), int(rng.Next() % 15)};
        RectOps(a, b);
        const U index = i % 9;
        auto& tex = keep[index];
        if (i % 4 || !Valid(tex)) {
            Drop(tex);
            const U w = i % 97 ? 8 + rng.Next() % 263 : 1031;
            const U h = 9 + rng.Next() % 202;
            const U pad = rng.Next() % 4;
            auto bytes = Blocks(w, h, rng.Next());
            tex = New(w, h, pad, bytes);
        }
        Place(tex);
        Place(tex);
        if (i % 19 == 0) {
            GetSheet();
            GetSheet();
        }
        if (i % 7 == 1) {
            Direct(tex);
            Direct(tex);
        }
        if (i % 23 == 2) {
            Broadcast(0, true);
            Broadcast(1, false);
        }
        if (i % 29 == 3) Broadcast(1, true);
        if (i % 73 == 71) Clear();
        std::printf("live%u\n", live);
    }
    for (auto& tex : keep) Drop(tex);
    GetSheet();
    Clear();
    Broadcast(1, true);
    Teardown();
    Check(!live);
    std::putchar('\n');
    return 0;
}
