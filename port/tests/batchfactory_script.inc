static int Run(U n) {
    Setup();
    floats::Random r{0x86fe71a7};
    for (U i = 0; i < n; ++i) {
        U w = 1 + r.Next() % 25, h = 1 + r.Next() % 32;
        file.assign(128 + ((w + 3) / 4) * ((h + 3) / 4) * 16, 0);
        std::memcpy(file.data(), "DDS ", 4);
        std::memcpy(file.data() + 12, &h, 4);
        std::memcpy(file.data() + 16, &w, 4);
        std::memcpy(file.data() + 84, i % 8 ? "DXT5" : "DXT3", 4);
        for (std::size_t j = 128; j < file.size(); ++j) file[j] = Byte(r.Next());
        const auto* name = i % 3 ? "icons/factory.dds" : "other.dds";
        std::printf("%u ", i);
        Exercise(name);
        std::printf("reads%u gets%u\n", reads, lookups);
    }
    Teardown();
    return 0;
}
