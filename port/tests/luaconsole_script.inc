static bool fail;
static bool Observe(unsigned id, const char* text) {
    std::printf("%u[%s]", id, text ? text : "(nil)");
    return !fail;
}

static int Run(unsigned count) {
    Setup();
    const char* messages[]{"", "Hello, commander.", "100% drained", "Line\nbreak",
                           "Long string payload for a suspended console receiver."};
    for (unsigned i = 0; i < count; ++i) {
        std::printf("%u ", i);
        Pad(i % 5);
        Check(!Subscribe(0, false));
        Check(Subscribe(1, (i & 1) != 0));
        Check(Subscribe(2, (i & 1) == 0));
        Emit(messages[i % 5]);
        unsigned first = 1 + (i % 2);
        Unsubscribe(first, (i / 2) % 3);
        fail = (i % 7) == 5;
        Emit("survivor");
        fail = false;
        Unsubscribe(3 - first, (i / 6) % 3);
        Emit("empty");
        CheckIdle();
        std::putchar('\n');
    }
    return 0;
}
