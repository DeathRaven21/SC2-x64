namespace texture_test {
static int Run(U count) {
    Start();
    floats::Random rng{0x4408107};
    for (U i=0; i<count; ++i) {
        number=0;
        length=i%23 ? rng.Next()%257 : 0;
        for (U j=0; j<length; ++j) payload[j]=char(rng.Next());
        option=rng.Next();
        failLock=i&2;
        failUnlock=i&4;
        failCreate=i%17==1;
        U width=rng.Next(),height=rng.Next(),format=rng.Next()%21,usage=i%4;
        Box rect{int(rng.Next()),int(rng.Next()),int(rng.Next()),int(rng.Next())};
        Begin(width,height,format,usage,i&1);
        const U available=i%3==0 ? 0 : i%3==1 ? 4 : 320;
        Transfer(available);
        Inspect(rect);
        failCreate=false;
        Read(available);
        Inspect(rect);
        Write(available,false,false);
        Write(available,true,(i%12)==0);
        failCreate=i%11==1;
        Read(320);
        Clear();
        Recreate();
        End();
        std::putchar('\n');
    }
    Stop();
    return 0;
}
} // namespace texture_test
