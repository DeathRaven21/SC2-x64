static int Run(int count) {
    Setup();
    floats::Random r{0xbab480};
    for (int i=0;i<count;++i) {
        desc={r.Next(),r.Next(),8,1,DXGI_FORMAT_R8G8B8A8_UNORM,{1,0},D3D10_USAGE_DEFAULT,
              r.Next(),(i&4) ? D3D10_CPU_ACCESS_READ : 0u,r.Next()};
        pitch=r.Next();
        lockResult=(i&8) ? E_FAIL : S_OK;
        unlockResult=(i&16) ? E_FAIL : S_OK;
        Rect2i rect{int(r.Next()),int(r.Next()),int(r.Next()),int(r.Next())};
        if (i&32) rect.x1=rect.x0;
        if (i&64) rect.y1=rect.y0;
        U flags=(r.Next() & ~3u) | (i&3);
        U n=r.Next()%8;
        Apply(rect,flags,n,r.Next(),(i&128)!=0);
        std::putchar('\n');
    }
    return 0;
}
