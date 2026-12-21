static int Run(unsigned count) {
    static const char* names[]{"", "Q", "q", "C:/Engine/Textures/Light", "c:/engine/Textures/LIGHT",
                               "Longer than a small string", "Longer than a small strinG!", "\x9a", "\xaf"};
    for (unsigned i = 0; i < count; ++i) {
        std::printf("%u ", i);
        Compare(names[(i / 9) % 9], names[i % 9]);
        Probe(i % 9, (i / 9) % 2, (i / 18) % 2, i % 7);
        std::putchar('\n');
    }
    return 0;
}
