static void State() {
    const auto s = Snapshot();
    std::printf("%u/%u/%d ", s.readers, s.waiting, s.writer);
}

// The original's condition wait hook, or the native releasing thread,
// performs this part of the script while an acquisition is outstanding.
static void ReleaseOwners() {
    State();
    if (Snapshot().writer) ReleaseWriter();
    else {
        while (Snapshot().readers > 1) {
            ReleaseReader();
            State();
        }
        ReleaseReader();
    }
}
static int Run(unsigned count) {
    for (unsigned i = 0; i < count; ++i) {
        std::printf("%u ", i);
        Begin();
        State();
        unsigned scenario = i % 5;
        if (scenario < 3) {
            for (unsigned j = 0; j <= (i * 7u) % 12; ++j) {
                Read();
                State();
            }
        } else {
            Write();
            State();
        }
        if (!scenario) ReleaseOwners();
        else if (scenario == 1) {
            ReleaseOwners();
            Write();
            State();
            ReleaseWriter();
        } else {
            AcquireBlocked(scenario != 4);
            State();
            if (scenario == 4) ReleaseReader();
            else ReleaseWriter();
        }
        State();
        End();
        std::putchar('\n');
    }
    return 0;
}
