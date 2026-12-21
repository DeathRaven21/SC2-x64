static void Dump(const Text& t) {
    if (!t.Data()) { std::printf("- "); return; }
    std::printf("+");
    for (auto p = reinterpret_cast<const unsigned char*>(t.Data()); *p; ++p)
        std::printf("%02x", unsigned(*p));
    std::printf(" ");
}
static void Compare(const char* a, const char* b) {
    std::printf("%d%d%d ", Text::Equal(a,b), Text::StartsWithNoCase(a,b), Text::StartsWithNoCase(b,a));
}
static int Run(int count) {
    floats::Random rng{0x399511u};
    const char* samples[] = {nullptr, "", "f", "F", "Foo", "foo", "fooX", "A\x80", "\xe9", "\xc9"};
    for (auto a : samples) for (auto b : samples) {
        Compare(a,b);
        Text l, r;
        l.Assign(a);
        r.Assign(b);
        std::printf("%d%d ", l < r, r < l);
    }
    std::puts("");
    for (int i = 0; i < count; ++i) {
        char a[32]{}, b[24]{};
        unsigned n = rng.Next() % 30, m = rng.Next() % 22;
        for (unsigned j = 0; j < n; ++j) a[j] = char(1 + rng.Next()%255);
        for (unsigned j = 0; j < m; ++j) b[j] = char(32 + rng.Next()%95);
        Text t;
        t.Assign(a, rng.Next() % (n+1));
        Dump(t);
        t.Lower();
        Dump(t);
        if (t.Data()) t.Assign(t.Data() + std::strlen(t.Data())/2);
        t.Append(i%4 ? b : nullptr);
        Dump(t);
        if (t.Data()) t.Append(t.Data(), rng.Next() % (std::strlen(t.Data())+1));
        unsigned size = t.Data() ? unsigned(std::strlen(t.Data())) : 0;
        t.Insert(rng.Next() % (size+1), a, rng.Next() % (n+1));
        Dump(t);
        if (t.Data()) t.Insert(0, t.Data(), 1);
        Dump(t);
        unsigned len = rng.Next() % 22;
        bool wasNull = !t.Data();
        char* w = t.Resize(len);
        if (w[len]) return 4;
        if (wasNull) std::memset(w, 'X', len);
        Dump(t);
        t.Assign(nullptr);
        Dump(t);
        t.Format("%08x:%s", rng.Next(), b);
        t.AppendFormat("-%03u/%s", rng.Next()%800, b);
        Dump(t);
        Dump(Text::Formatted("0x%x %s", rng.Next(), b));
        Dump(Text::Concat(a,b));
        int start = int(rng.Next()%34)-2;
        Dump(Text::Substring(a, start, i%4 ? int(rng.Next()%19)-2 : 0));
        wchar_t wide[10]{};
        for (unsigned j = 0; j < unsigned(i%10); ++j) wide[j] = wchar_t(1 + rng.Next()%65535);
        Dump(Text::FromWide(i%17 ? wide : nullptr));
        char out[4]{3,4,5,6};
        int written = Encode(wide[0], int(rng.Next()%6)-1, out);
        std::printf("%d ", written);
        floats::Print(out);
        std::puts("");
    }
    return 0;
}
