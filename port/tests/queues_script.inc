static int Run(int n) {
    dt.TestCooperativeLevel=Level;
    it.Release=DropIndex;
    vt.Release=DropVertex;
    tt.Release=DropTexture;
    for (int i=0;i<32;++i) {
        indices[i].lpVtbl=&it;
        vertices[i].lpVtbl=&vt;
        textures[i].lpVtbl=&tt;
    }
    constexpr HRESULT results[]{S_OK,S_FALSE,D3DERR_DEVICENOTRESET,D3DERR_DEVICELOST,E_FAIL};
    floats::Random r{0xb9d1a0};
    for (int i=0;i<n;++i) {
        U actions[32];
        for (auto& a:actions) a=r.Next()%3;
        status=results[i%5];
        Apply(actions,i%33,i%4);
        std::puts("");
    }
    return 0;
}
