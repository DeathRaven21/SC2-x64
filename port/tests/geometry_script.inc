static int Run(int count) {
    using namespace floats;
    Random r{0xb84170};
    for (int i = 0; i < count; ++i) {
        auto f = [&] { return i%4 == 3 ? r.Finite() : r.Value(); };
        auto v = [&]() -> Vector3 { return {f(),f(),f()}; };
        Vector3 a = v();
        Scale(a,f());
        Print(a);
        Quaternion q{f(),f(),f(),f()}, dest{8,9,10,11};
        static const unsigned special[] = {0,0x80000000,1,0x7f800000,0x7f812345,0xffc12345,
                                            0x3b4f3e36,0x3b4f3e37,0x3b4f3e38};
        if (i%23 < 9) q = {FromBits(special[i%23]),0,-0.f,0};
        Normalize(dest,q);
        Print(dest);
        Normalize(q,q);
        Print(q);
        Sphere one{v(),f()}, two{v(),f()};
        if (i%11 == 0) two = one;
        if (i%11 == 1) two.center = one.center;
        if (i%11 == 2) {
            one = {{0,0,0},1};
            two = {{float(i%20)*1.e-6f,0,0},1};
        }
        if (i%11 == 5) two.radius = FromBits(0x7fc12345);
        auto copy = one;
        Merge(one,two);
        Grow(copy,two);
        Print(one);
        Print(copy);
        AxisAlignedBox box{v(),v()}, other{v(),v()};
        if (i%23 < 9) { box.low.x = FromBits(special[i%23]); other.low.y = -0.f; box.low.y = 0; }
        Vector3 middle, corners[8];
        Center(middle,box);
        Corners(corners,box);
        Merge(box,other);
        Print(box);
        Print(middle);
        Print(corners);
        OrientedBox ob{v(),{{v(),v(),v()}},v()};
        Corners(corners,ob);
        Print(corners);
        putchar('\n');
    }
    return 0;
}
