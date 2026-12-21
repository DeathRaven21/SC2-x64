static int Run(unsigned n) {
    Prepare();
    Messages();
    for (int tag : {-1, 0, 1, 2, 3, 4, 5, 7}) Specials(tag);
    constexpr Tick minimum = (std::numeric_limits<Tick>::min)();
    constexpr Tick maximum = (std::numeric_limits<Tick>::max)();
    constexpr Tick special[]{minimum, minimum + 1, -1, 0, 1, maximum - 2, maximum - 1, maximum};
    constexpr U days[]{0, 1, 2440588, ~2u, ~1u, ~0u};
    for (Tick a : special) {
        for (Tick b : special) Difference(a, b);
        for (U day : days) Combine(day, a);
        Parts(0, 0, 0, a);
    }
    for (Wide x : {0ULL, 1ULL, 116444735999999999ULL, 116444736000000000ULL, ~0ULL})
        Print(UnixUs(x));
    std::putchar('\n');

    floats::Random random{0xc10c4a7u};
    constexpr Wide dates[] = {0, 1, 9999999, 10000000, 9517824000000000ULL, 21474836470000000ULL};
    for (unsigned i = 0; i < n; ++i) {
        // 8601 cases cover every admitted year, including year 10000.
        Small year = Small(1400 + i % 8601);
        for (Small month = 1; month <= 12; ++month)
            CheckDate(year, month, random.Next());
        CheckDate(year, 2, 0);
        Tick a = Tick(RandomBits(random));
        Tick b = Tick(RandomBits(random));
        Difference(a, b);
        Combine(random.Next(), a);
        int hour = int(random.Next() % 100) - 50;
        int minute = int(random.Next() % 120) - 60;
        int second = int(random.Next() % 120) - 60;
        if (!(i % 17)) hour = int(0x80000000u);
        Parts(hour, minute, second, a);
        Parts(12, 34, 56, Tick(random.Next() % 1000000));
        const Wide ft = 116444736000000000ULL +
                        (i < 6 ? dates[i] : RandomBits(random) % 315360000000000000ULL);
        auto now = Clock(ft);
        constexpr Tick deltas[]{-1000, -1, 0, 1, 999, 1000, 1001, 999999, 1000000, 4294967296000LL};
        Wait(now + deltas[i % 10], now);
        Wait(special[i % 8], now);
        std::putchar('\n');
    }
    return 0;
}
