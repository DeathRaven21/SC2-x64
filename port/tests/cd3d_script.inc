static int Run(unsigned n) {
    NoDevice();
    Initialize();
    // Exercise every branch in the PCI ID tables, including the holes.
    for (U vendor : {0x1002u,0x10deu,0x8086u,0x1234u}) {
        for (U id = 0; id < 65536; ++id)
            std::putchar('0' + int(Adapter(id & 1, vendor, id)));
        for (U id : {0x10040u,0x17100u,~0u}) Trace('v',Adapter(0,vendor,id));
        std::putchar('\n');
    }
    floats::Random random{0x4341d039u};
    for (unsigned i = 0; i < n; ++i) {
        ownThread = (i & 1) != 0;
        fillView = (i & 2) != 0;
        U w = random.Next(), h = i % 97 ? random.Next() : 0;
        Display(i & 1,w,h);
        Cursor(i % 4, int(random.Next()), int(random.Next()), (i & 4) != 0);
        View v{random.Next(),random.Next(),random.Next(),random.Next(),random.Value(),random.Value()};
        Frame(v,i & 1,random.Next(),random.Value(),random.Next(),i);
        Batch batch{random.Next(),random.Next(),random.Next(),random.Next(),random.Next(),random.Next(),
                    random.Next() % 9, random.Next(),random.Next(),random.Next()};
        if (!(i % 7)) batch.last = batch.first - 1;
        Draws(batch);
        RECT a{LONG(random.Next()),LONG(random.Next()),LONG(random.Next()),LONG(random.Next())};
        RECT b{LONG(random.Next()),LONG(random.Next()),LONG(random.Next()),LONG(random.Next())};
        Transfers((i & 1) ? &a : nullptr, (i & 2) ? &b : nullptr, (i & 4) != 0);
        Counts();
        std::putchar('\n');
    }
    Finish();
    return 0;
}
} // namespace device_test
