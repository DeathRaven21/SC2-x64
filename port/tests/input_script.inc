static int Run(int count) {
    ContextTest();
    std::printf(" releases %u\n",releases);
    Finish();
    if (Start(0) || Start(77) || !Start(1) || !Start(1) || Start(2) || !Start(1)) return 3;
    std::puts("");
    floats::Random rng{0x95a1e0};
    for (int i = 0; i < count; ++i) {
        if (i%511 == 510 && !Start(1)) return 4;
        for (unsigned j = 0; j < 4; ++j) {
            auto& p = packets[j];
            if ((i+j)%7) ++p.number;
            p.buttons = uint16_t(4*i+j);
            p.leftTrigger = uint8_t(rng.Next());
            p.rightTrigger = uint8_t(rng.Next());
            p.left = {int16_t(rng.Next()),int16_t(rng.Next())};
            p.right = {int16_t(rng.Next()),int16_t(rng.Next())};
            errors[j] = (i+j)%9 == 2 || (i+j)%13 == 1 ? 1167 : 0;
            if ((i+j)%3) {
                auto l = uint16_t(rng.Next()), r = uint16_t(rng.Next());
                Request(j,l,r);
            }
        }
        changeOnRead = i%6 == 0;
        writeError = i%4 == 1;
        auto changed = Poll();
        if (i%3 == 0) Refresh();
        if (i%5 != 2) Vibrate();
        if (i%15 == 0) Vibrate();
        std::printf("%u ",changed);
        floats::Print(readTrace);
        floats::Print(writeTrace);
        floats::Print(motors);
        floats::Print(reads);
        floats::Print(writes);
        for (unsigned j = 0; j < 4; ++j) {
            floats::Print(Current(j));
            floats::Print(Previous(j));
        }
        std::puts("");
    }
    Finish();
    Finish();
    return 0;
}
