static int Exercise(unsigned count) {
    floats::Random rng{0x441500};
    Setup();
    {
        Owner buffers;
        for (unsigned i=0;i<count;++i) {
            if (i%200==0) buffers.Reset();
            Pair(rng.Finite(),rng.Finite());
            Batch batch(buffers);
            unsigned n=1+rng.Next()%12;
            batch.Init(n);
            batch.Init(n+1);
            batch.LockBuffer();
            for (unsigned j=0;j<n;++j) {
                Point p[4];
                for (auto& v:p) v={rng.Value(),rng.Value(),rng.Value()};
                if ((i+j)%2) batch.Push(p);
                else batch.Push(p[0],p[1],p[2]);
            }
            if (i%3==0) batch.UnlockBuffer();
            if (i%4) batch.Draw(i%7==0?0:n);
            std::putchar('\n');
        }
    }
    Finish();
    return 0;
}
