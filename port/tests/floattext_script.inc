static int Run(unsigned n) {
    constexpr unsigned special[]{
        0,0x80000000,0x7fc01234,0xffc01234,0xffc00000,0x7f800123,0xff800123,0x7f800000,
        0xff800000,1,0x7fffff,0x7f7fffff,0x8dbf99a5,0xff4e0be7,0x0737b913
    };
    for (auto b:special) Print(floats::FromBits(b));
    for (float v:{0.00000045f,0.0000005f,0.00000095f,0.0000095f,0.00009999995f,
                   0.03125f,0.0078125f,999999.5f,99999.953125f,1e14f,1e17f,1e30f}) {
        Print(v);
        Print(-v);
    }
    floats::Random rng{0xf263f4};
    for (unsigned i=0;i<n;i++) Print(floats::FromBits(rng.Next()));
    return 0;
}
