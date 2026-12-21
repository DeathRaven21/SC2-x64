static int Run(unsigned n) {
    Setup();
    Start();
    Interface();
    Invalidate();
    Defaults();
    Defaults();
    D3DXMATRIX transform;
    for (int j=0;j<4;++j) for (int k=0;k<4;++k) transform.m[j][k]=float(j==k);
    D3DXVECTOR3 point(10.0f,-2.0f,0.25f);
    for (float x:{0.0f,-0.0f,0x1p-24f,0x1p-23f,0x1p-22f,1.0f,-1.0f,65.0f}) {
        D3DXVECTOR3 normal(x,0.0f,0.0f);
        SetClipPlane(0,true,&point,&normal,nullptr);
        SetClipPlane(0,false,&point,&normal,&transform);
    }
    transform._41=120.0f; transform._42=-130.0f; transform._43=0.5f;
    SetClipPlane(1,true,&point,&point,&transform);
    SetClipPlane(1,false,nullptr,nullptr,nullptr);
    std::puts("");
    floats::Random r{0xba9660};
    for (U i=0;i<n;++i) {
        errors=i%3;
        U key=r.Next();
        if ((i%149)==3) Invalidate();
        if ((i%157)==5) Defaults();
        if ((i%47)==0) ClearTextures();
        ClearTexture(i%18);
        Apply(key);
        SetWireframe(key&2);
        SetColorWrite(key&1,key&4);
        D3DXMATRIX m{};
        for (int j=0;j<4;++j) for (int k=0;k<4;++k) m.m[j][k]=r.Value();
        SetFog(i&1,&m,r.Value(),r.Value(),key);
        D3DXVECTOR3 a,b;
        a.x=r.Value(); a.y=r.Value(); a.z=r.Value();
        b.x=r.Value(); b.y=r.Value(); b.z=r.Value();
        SetClipPlane(key%6,(key&4)!=0,(key&8) ? &a : nullptr,(key&16) ? &b : nullptr,(key&32) ? &m : nullptr);
        Technique();
        std::puts("");
    }
    Finish();
    return 0;
}
