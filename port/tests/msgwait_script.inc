static void Modify() {
    if (add) Add(Token(0x98));
    else Remove(Token(0x81));
}

static int Run(unsigned count) {
    for (unsigned i = 0; i < count; ++i) {
        unsigned masks[]{0u, 1u, 0x80000000u, 0xffffffffu, (i + 173u) * 2654435761u,
                         1u << ((i / 6) % 32u)};
        available = masks[i % 6];
        selected = 0;
        SetAffinity(true);
        std::printf("%u %08x ", i, static_cast<unsigned>(selected));
        selected = 0;
        SetAffinity(false);
        std::printf("%08x", static_cast<unsigned>(selected));

        creates = closes = signals = waits = 0;
        scenario = i;
        Begin();
        for (unsigned j = 0; j < i % 17; ++j) Add(Token(0x80 + (j * 3) % 5));
        Add(Token(0x81));
        Add(Token(0x82));
        Add(Token(0x81));
        Remove(Token(0x81));
        Remove(Token(0x9f));
        if (i & 1) Remove(Token(0x83));
        repeats = i % 3;
        add = i % 2 == 0;
        change = i % 7 < 2;
        const DWORD times[]{0, 17, 1, 0x80000004u, INFINITE};
        Wait(times[(i / 3) % 5]);
        Finish();
        End();
        std::printf(" %u/%u/%u\n", creates, closes, signals);
        Check(creates == 1 && closes == 1 && !repeats && !change);
    }
    return 0;
}
