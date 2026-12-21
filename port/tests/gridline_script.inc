static_assert(sizeof(Grid) == 44 && sizeof(Samples) == 20 && sizeof(Point) == 8);

static int Run(unsigned n) {
    using namespace floats;
    Random random{0xb0984419};
    constexpr unsigned edge[] = {0, 1, 0x80000000, 0x80000001, 0x3effffff, 0x3f000000,
                                 0x3fc00000, 0xbfc00000, 0x4effffff, 0x4f000000, 0xcf000000,
                                 0x7f7fffff, 0x7f800000, 0xff800000, 0x7fc00003, 0xffc00004};
    for (unsigned i = 0; i < n; ++i) {
        float a = i < 16 ? FromBits(edge[i]) : FromBits(random.Next());
        float b = i < 16 ? FromBits(edge[15-i]) : random.Value();
        Print(Pair(Floor(a), Round(a)));
        Print(Maximum(a, b));
        if (i < 16 || (Bits(a) & 0x7f800000) != 0x7f800000) Print(Absolute(a));
        float x0 = random.Value(), y0 = random.Value(), x1 = random.Value(), y1 = random.Value();
        switch (i % 11) {
          case 0: x1 = x0; y1 = y0; break;
          case 1: x1 = x0; break;
          case 2: y1 = y0; break;
          case 3: x0 = y0 = -0.5f; x1 = y1 = 511.5f; break;
          case 4: x0 = y0 = 2.5f; x1 = y1 = -1.5f; break;
          case 5: x0 = -0.f; y0 = 0.f; x1 = -0.f; y1 = 0.f; break;
          case 6: x0 = float(int(random.Next()) / 32); y1 = -x0; break;
          case 7: x0 = 0; y0 = 0; x1 = FromBits(0x800000u); y1 = -x1; break;
          case 8: x0 = -1024.f; y0 = 128.f; x1 = 1024.f; y1 = 129.f; break;
        }
        int size = 1 << (random.Next() % 9);
        auto grid = StartGrid(x0, y0, x1, y1, size);
        Print(grid);
        SetSize(grid, 1 << (random.Next() % 9));
        Print(grid);
        // Move the cursor as the caller does before requesting a finer cell.
        if (i & 1) grid.cellX += grid.cellSize;
        if (i & 2) grid.cellY += grid.cellSize;
        SetSize(grid, 1);
        Print(grid);
        SetSize(grid, 64);
        Print(grid);
        float step = float(random.Next() % 1234 + 1) / 103.f;
        if (i % 7 == 0) step = 1.f;
        if (i % 13 == 0) step = 0.5f;
        auto samples = StartSamples(x0, y0, x1, y1, step);
        Print(samples);
        Print(Rounded(samples));
        for (unsigned j = 0; j < i % 11; ++j) Advance(samples);
        Print(samples);
        Print(Rounded(samples));
        std::putchar('\n');
    }
    return 0;
}
