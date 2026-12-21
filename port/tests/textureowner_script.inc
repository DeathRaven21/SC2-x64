static int Run(int n) {
    vt9.Release=Drop9;
    vt9.LockRect=Lock;
    vt9.UnlockRect=Unlock;
    vt10.Release=Drop10;
    vt10.GetDesc=GetDesc;
    vtView.Release=DropView;
    floats::Random r{0xbab350};
    for (int i=0;i<n;++i) {
        U code=i<256 ? i : i<272 ? U(D3DFMT_DXT1)+((i-256)<<24) : r.Next();
        Formats(code);
        desc.Width=r.Next()%2048+1;
        desc.Height=r.Next()%2048+1;
        desc.MipLevels=i%11 ? 1+r.Next()%14 : 0;
        desc.Format=desc.MipLevels ? DXGI_FORMAT(r.Next()%89) : DXGI_FORMAT_UNKNOWN;
        const char* name=(i&1) ? "owner.dds" : "a/longer/path/to/the/test/texture.dds";
        Apply(name,1+i%3,r.Next(),r.Next()%12,i%13==0,(i&2)!=0);
        std::putchar('\n');
    }
    return 0;
}
