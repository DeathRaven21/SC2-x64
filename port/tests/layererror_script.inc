static int Run(int n) {
    Classes();
    floats::Random rng{0x938fb};
    auto random = [&](unsigned length) {
        std::string s(length,' ');
        for (char& c : s) c = char(32+rng.Next()%95);
        return s;
    };
    for (int i = 0; i < n; ++i) {
        auto file = random(i%65);
        auto msg = random(i%83);
        if (i%7 == 0 && !msg.empty()) msg[msg.size()/2] = 0;
        Errors(file, int(rng.Next()), msg);
    }
    return 0;
}
