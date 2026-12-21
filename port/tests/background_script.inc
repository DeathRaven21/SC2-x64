// Both runners schedule the same owner operations relative to checkpoints.
// The worker can release the owner in scenario 7 while the callback is live.
static bool Work(Control& control) {
    std::printf("%08x ", Color());
    State(control);
    SetProgress(control, 7.5f);
    if (scenario == 7) {
        DropFromWorker();
    } else if (scenario == 8) {
        // A request becomes a cancellation only at the next checkpoint.
        Abort(); Abort();
    } else if (scenario == 6 || scenario == 9 || scenario == 10) {
        const unsigned cycles = scenario == 10 ? 3 : 1;
        for (unsigned j = 0; j < cycles; ++j) {
            Pause(); Pause();
            State(control);
            WakeDuringCheckpoint(control, scenario == 9);
        }
    } else {
        if (scenario == 4) { Pause(); Start(); }
        if (scenario == 5) { Start(); Start(); }
        Checkpoint(control);
    }
    State(control);
    return (scenario & 1) != 0;
}

static int Run(unsigned count) {
    Control empty{};
    Checkpoint(empty);
    for (unsigned i = 0; i < count; ++i) {
        scenario = i % 12;
        const char* names[]{"", "loader", "task with a sufficiently long name", "x%y"};
        std::printf("%u ", i);
        Begin(names[(i / 12) % 4]);
        std::printf("%d ", Status());
        if (scenario == 1) { Abort(); Abort(); }
        if (scenario == 3) { Pause(); Pause(); }
        if (scenario == 7) Detached();
        else {
            if (scenario) StartAndWait();
            std::printf("%d ", Status());
            if (scenario == 11) { Abort(); StartAndWait(); }
            std::printf("%d ", Status());
            Drop();
        }
        Check(Released());
        std::putchar('\n');
    }
    silence = true;
    TestAbort();
    return 0;
}
