static int Run(unsigned count) {
    Setup();
    floats::Random rng{0x227b3241};
    const char* faces[]{"Arial", "Times New Roman", "Courier New", "arial", "Microsoft Sans Serif", "Arial"};
    const int sizes[]{11, 14, 19, 11, 13, 18};
    const char* strings[]{"", " ", "WAV", "AV", "i", "  W", "\xC3\xA9!", "\xCE\xA9",
                          "\xE2\x98\x83!", "g&j", "A\nB", "a\tb", "YV ", "\xD0\x96\x41"};
    const wchar_t glyphs[]{L'A', L' ', L'g', L'&', L'W', 0x03a9, 0x20ac, 0x4e2d, 0x00e9, 0x0416};
    const float limits[]{0.f, 1.f, -1.f, 19.f, 8.f, floats::FromBits(0x7fc00000),
                         floats::FromBits(0x7f800000), floats::FromBits(0xff800000)};
    for (unsigned i = 0; i < count; ++i) {
        std::printf("%u ", i);
        if (i % 23 == 0) Check(!Get(12, "!failure"));
        const unsigned face = i % 6;
        auto font = Get(sizes[face], faces[face]);
        auto copy = Get(sizes[face], faces[face]);
        Check(font && Same(copy, font));
        std::printf("refs%u ", Refs(font));
        Drop(copy);
        Check(Refs(font) == 2);
        if (i < 6) Metrics(font);
        const auto code = glyphs[i / 6 % 10];
        Glyph(font, code);
        auto before = draws;
        Glyph(font, code);
        Check(draws == before);
        Params params{};
        for (auto* v : {params.position, params.x, params.y})
            for (int j = 0; j < 3; ++j) v[j] = rng.Value();
        params.limit = limits[i % 8];
        params.color = rng.Next();
        VectorOps(params, i, floats::FromBits(rng.Next()));
        Text(font, strings[(i + i / 6) % 14], params);
        Drop(font);
        std::printf("cache%u draw%u\n", Entries(), draws);
    }
    Teardown();
    Check(made && made == released);
    return 0;
}
