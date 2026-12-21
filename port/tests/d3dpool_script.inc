namespace pool {
static int Run(unsigned cycles) {
    Start();
    floats::Random rng{0x9ce4ab05};
    for (U i=0; i<cycles; ++i) {
        id=sheets::nextId=0;
        fail=sheets::failNext=false;
        sheets::numStreams=2;
        sheets::strides[0]=12;
        sheets::strides[1]=8;
        Begin(i&1);
        U w=rng.Next()%2048+1,h=rng.Next()%1536+1,fmt=rng.Next()%19+1;
        BuildGeometry(i%18,16+(rng.Next()%8192),i%3);
        BuildTargets(w,h,fmt);
        BuildTextures(w,h,fmt,i%6,bool(i&2));
        Inspect();
        Transfer(i%3);
        Lose();
        Inspect();
        fail=i%4==0;
        Restore(i&8);
        fail=false;
        Inspect();
        Restore(false);
        RemoveOne();
        Lose();
        Restore(true);
        Inspect();
        End();
        std::putchar('\n');
    }
    Stop();
    return 0;
}
} // namespace pool
