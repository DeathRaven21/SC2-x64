static int Run(int n) {
    deviceTable.CreateQuery=Create;
    queryTable.Issue=Issue;
    queryTable.GetData=Read;
    queryTable.Release=Release;
    floats::Random r{0xbaace0};
    constexpr HRESULT results[]{S_OK,S_FALSE,2,E_FAIL,D3DERR_DEVICELOST};
    for (int i=0;i<n;++i) {
        supported=(i&1)!=0;
        status=results[i%5];
        QueryContext context{r.Next(),r.Next()};
        U data=r.Next();
        bool ok=Apply(context,(i&2) ? &data : nullptr,(i&4) ? 4 : r.Next()%4,(i&8)!=0,(i&16)!=0);
        std::printf(" %d %08x\n",ok,data);
    }
    return 0;
}
