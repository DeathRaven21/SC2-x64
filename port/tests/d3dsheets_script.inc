namespace sheets {
static int Run(U count) {
    Start();
    floats::Random random{0x7ad131f5u};
    for (U i=0; i<count; ++i) {
        numStreams = (i%97 == 0) ? MaxStreams : random.Next()%5;
        for (U s=0; s<numStreams; ++s) strides[s] = 4*(1+random.Next()%20);
        const U type = random.Next()%18;
        const U n = i%13 == 1 ? 0 : random.Next()%16000+1;
        const U usage = i%3 == 0 ? 0 : i%3 == 1 ? 1 : random.Next();
        const U first = random.Next(), size = random.Next();
        const bool noOverwrite = i&1, discard = i&2;
        const U loan = i%4 == 0 && numStreams ? random.Next()%numStreams : MaxStreams;
        nextId = 0;
        failNext = false;
        Begin(type,usage,n,loan);
        CheckIndices(first,size,noOverwrite,discard);
        CheckVertices(first,size,noOverwrite,discard);
        Resize(n);
        Resize(n+1);
        CheckVertices(first,size,discard,noOverwrite);
        Lose();
        Restore(true);
        Restore(false);
        CheckIndices(first,size,discard,noOverwrite);
        CheckVertices(first,size,noOverwrite,discard);
        Resize(0);
        End();
        std::putchar('\n');
    }
    Stop();
    return 0;
}
} // namespace sheets
