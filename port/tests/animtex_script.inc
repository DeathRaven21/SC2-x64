static int Run(unsigned count) {
    Setup();
    floats::Random rng{0x4887b9a6};
    const char* paths[]{"x00.dds", "x09.dds", "x99.dds", "Textures/long-path/anim0999.dds",
                        "", "static.dds", "frame1a.dds", "entry4.", "path2/frame.png",
                        "frame034", "abc5.f9", "1234", "abc019.test.blp", "alt-90.DDS"};
    for (unsigned i = 0; i < count; ++i) {
        const auto* name = paths[i % 14];
        std::printf("%u ", i);
        Increment(name);
        Increment(i & 1 ? "999" : "/effects/lighting/99999.dds");
        float values[]{0.f, -0.f, 9.f, -9.f, 1.375f, -1.375f, rng.Finite(), rng.Value()};
        float modulus = (i & 1) ? -3.f : float(1 + (i % 7));
        for (float x : values) Numbers(x, modulus);
        float position[3]{rng.Value(), floats::FromBits(rng.Next()), floats::FromBits(0x7f800001u + i)};
        float uv[2]{rng.Finite(), floats::FromBits(rng.Next())};
        Vertex(position, rng.Next(), uv);

        remaining = (i / 14) % 10;
        auto a = Get(name), b = Get(name);
        Check(a == b && Name(a) == name);
        std::printf(" [%u,%u]", Count(a), Frames(a));
        auto c = Get("alternate"), d = Get("ALTERNATE");
        Check(c != d);
        for (float x : values) Fetch(a, x);
        Fetch(d, -0.5f);
        Drop(a);
        std::printf(" [%u,%u]", Count(b), live);
        if (i % 2) { Drop(d); Drop(c); }
        else { Drop(c); Drop(d); }
        Drop(b);
        Check(live == 0);
        remaining = 0;
        auto after = Get(name);
        std::printf(" [%u,%u]", Count(after), Frames(after));
        Drop(after);
        Check(!live);
        std::putchar('\n');
    }
    Teardown();
    return 0;
}
