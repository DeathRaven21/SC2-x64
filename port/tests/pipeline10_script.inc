static int Run(unsigned n) {
    Setup();
    floats::Random r{0xbb7700};
    for (U i=0;i<n;++i) {
        missing=i&127; calls=0;
        Test(r.Next()%128);
        Check(!refs && calls==7);
        std::puts("");
    }
    return 0;
}
