static int Run(int n) {
    floats::Random random{0x7a0b93};
    Defaults();
    for (int i = 0; i < n; ++i) {
        Parameters p{unsigned(i%10), i%32 < 8 ? unsigned(i%8) : random.Next(), random.Next(),
                     random.Next(),random.Next(),unsigned((i/10)%24),int(random.Next())};
        if (i%37 == 36) p.topology = p.format = random.Next();
        Draws(p);
        Targets(p);
        char name[53]{}, data[28]{};
        for (unsigned j = 0; j < unsigned(i%52); ++j) name[j] = char(33+random.Next()%94);
        for (auto& b : data) b = char(random.Next());
        Shared(p,name,data, i%3 ? 3 + i%25 : 0, i%12);
    }
    return 0;
}
