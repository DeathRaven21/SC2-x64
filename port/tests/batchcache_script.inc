static int Run(U n) {
    Setup();
    floats::Random rng{0xbaa3f987};
    Solid colors[7]{};
    File images[9]{};
    for (U i = 0; i < n; ++i) {
        std::printf("%u ", i);
        auto& color = colors[i % 7];
        Release(color);
        U argb = i % 5 ? rng.Next() : i % 2 ? 0 : 0xffffffff;
        color = GetColor(argb);
        auto second = GetColor(argb);
        Check(Equal(color, second));
        Inspect(color);
        Release(second);

        auto& file = images[i % 9];
        Release(file);
        U key = i < 52 ? i : rng.Next() % 49;
        const U pad = key % 3;
        std::string name;
        if (i % 31 == 4) name = "!missing.dds";
        else if (i % 11 == 5) name = "ui/test.dds";
        else if (i % 11 == 6) name = "ui/Test.dds";
        else name = "textures/large/cache-entry-" + std::to_string(key) + ".dds";
        file = GetFile(name.c_str(), pad);
        auto same = GetFile(name.c_str(), pad);
        Check(Equal(file, same));
        Inspect(file);
        Release(same);
        if (i % 5 == 0) {
            Release(file);
            file = GetFile(name.c_str(), pad);
            Inspect(file);
        }
        Counts();
        std::printf("loads%u missing%u\n", loads, misses);
    }
    for (auto& c : colors) Release(c);
    for (auto& f : images) Release(f);
    Counts();
    Teardown();
    std::putchar('\n');
    return 0;
}
