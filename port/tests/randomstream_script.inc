#include <utility>

// Draw on the original and the restored stream after each record. The
// transcript keeps all archive bytes, raw draw results and both MD5 forms.
static void State(const Stream& s, bool split) {
    uint32_t mt[4], stream[4];
    Digest(s, mt, stream, split);
    floats::Print(mt);
    floats::Print(stream);
    std::printf("%d %d ", s.mTwister.mIndex, s.mHasSpare);
    floats::Print(s.mSpare);
}

static void Prepare(Stream& s, unsigned i, floats::Random& r) {
    const unsigned seed = (i % 17 == 0) ? 0 : (i % 17 == 1) ? ~0u : r.Next();
    Init(s, seed, i % 11 == 0);
    if (i % 13 == 3) ReSeed(s, seed ^ 0xffu, false);
    if (i % 13 == 4) ReSeed(s, seed ^ 0xf0u, true);
    if (i % 13 == 5) Twist(s);

    const unsigned n = (i & 15) >= 8 ? r.Next() % 1600 : 0;
    unsigned check = 0;
    for (unsigned j = 0; j < n; ++j) check = check * 16777619u ^ Next(s);
    floats::Print(check);
    switch (i % 16) {
    case 1: case 10: case 11:
        floats::Print(Gaussian(s));
        break;
    case 2: case 12:
        floats::Print(Gaussian(s)); floats::Print(Gaussian(s));
        break;
    case 3:
        s.mTwister.mIndex = 623; // twist between samples
        break;
    case 4:
        s.mTwister.mIndex = 624;
        break;
    case 5:
        s.mTwister.mIndex = 0x7fffffff;
        s.mHasSpare = true; s.mSpare = r.Finite();
        break;
    case 6:
        // Each word tempers to 0x80000000, so the first radius is zero.
        s.mTwister.mState[0] = s.mTwister.mState[1] = 0x80102204u;
        break;
    case 7:
        // Force two rejected points before reaching a valid one.
        for (unsigned j = 0; j < 4; ++j) s.mTwister.mState[j] = 0;
        break;
    case 9:
        s.mHasSpare = true; s.mSpare = floats::FromBits(0xffa12345);
        break;
    case 13:
        s.mSpare = floats::FromBits(0x7f800001);
        break;
    case 14:
        s.mSpare = r.Finite();
        break;
    case 15:
        s.mHasSpare = true; s.mSpare = floats::FromBits(r.Next());
        break;
    default:
        break;
    }
}

static void CompareDraws(Stream& src, Stream& loaded, floats::Random& rng) {
    for (unsigned j = 0; j < 16; ++j) {
        const unsigned op = j == 0 ? 0 : rng.Next() % 4;
        auto draw = [&](Stream& stream) -> double {
            if (op == 0 || op == 3) return Gaussian(stream);
            if (op == 1) return Unit(stream);
            return Next(stream);
        };
        const double expected = draw(src);
        const double actual = draw(loaded);
        if (std::memcmp(&expected, &actual, sizeof(double))) std::abort();
        floats::Print(actual);
    }
}

static int Run(unsigned count, const char* path) {
    Setup();
    FILE* file = std::fopen(path, "w+b");
    if (!file) return 2;
    floats::Random rng{0x4114a0};
    alignas(Stream) unsigned char storage[sizeof(Stream)]{};
    for (unsigned i = 0; i < count; ++i) {
        const unsigned mode = (i + i / 16) % 7;
        std::printf("%u %u ", i, mode);
        Stream src{}, copy{};
        Prepare(src, i, rng);
        State(src, false);
        Copy(src, copy); // copying quiets a signaling NaN, as does saving
        State(copy, true);

        std::rewind(file);
        Write(file, src, mode);
        const long n = std::ftell(file);
        if (n < 2505 || n > 3000) return 3;
        std::rewind(file);
        unsigned char bytes[3000];
        if (std::fread(bytes, 1, n, file) != static_cast<unsigned long>(n)) return 4;
        static const char hex[] = "0123456789abcdef";
        char text[6000];
        for (long j = 0; j < n; ++j) {
            text[j * 2] = hex[bytes[j] >> 4];
            text[j * 2 + 1] = hex[bytes[j] & 15];
        }
        std::fwrite(text, 2, n, stdout); std::putchar(' ');
        std::rewind(file);
        const bool heap = (i & 1) != 0;
        Stream* dst = Make(storage, heap);
        Read(file, *dst, mode);
        if (std::ftell(file) != n) return 5;
        State(*dst, false);
        if (std::memcmp(&copy.mTwister, &dst->mTwister, sizeof(copy.mTwister))
            || floats::Bits(copy.mSpare) != floats::Bits(dst->mSpare)
            || copy.mHasSpare != dst->mHasSpare) return 6;
        CompareDraws(src, *dst, rng);
        // Include equal endpoints, reversed ranges and wraparound.
        for (auto bounds : {std::pair{0u,1u}, std::pair{0u,~0u}, std::pair{i,i},
                            std::pair{i,i+13}, std::pair{~0u-i,i}, std::pair{7u,3u}}) {
            auto a = Integer(src,bounds.first,bounds.second);
            auto b = Integer(*dst,bounds.first,bounds.second);
            if (a != b) std::abort();
            floats::Print(a);
        }
        State(*dst, true);
        Drop(dst, heap);
        std::putchar('\n');
    }
    std::fclose(file);
    Finish();
    return 0;
}
