static int Run(unsigned n) {
    floats::Random r{0x822eee32};
    for (U i = 0; i < n; ++i) {
        const U w = 1 + r.Next() % 41, h = 1 + r.Next() % 35;
        const U row = ((w + 3) / 4) * 16, rows = (h + 3) / 4;
        const U pad = (w >= 5 && h >= 5) ? i % 3 : 0;
        const U pitch = row + ((i & 1) ? 1 + r.Next() % 21 : 0);
        const U dest = row + r.Next() % 26;
        Bytes blocks(pitch * rows);
        for (auto& b : blocks) b = Byte(r.Next());
        std::printf("%u ", i);
        RoundTrip(w, h, pitch, dest, pad, blocks);
        Bytes dds(128 + row * rows);
        std::memcpy(dds.data(), "DDS ", 4);
        std::memcpy(dds.data() + 12, &h, 4);
        std::memcpy(dds.data() + 16, &w, 4);
        std::memcpy(dds.data() + 84, i % 11 ? "DXT5" : "DXT1", 4);
        std::memcpy(dds.data() + 128, blocks.data(), row * rows);
        Load(i % 7 ? "ui/font.dds" : nullptr, i % 9 != 0, dds);
        std::putchar('\n');
    }
    return 0;
}
