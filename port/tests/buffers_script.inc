static int Run(int n) {
    Setup();
    floats::Random r{0xb9c740};
    for (int i=0;i<n;++i) {
        IndexBufferContext a(r.Next());
        a.format=(i/8)%4;
        a.usage=(i/32)%4;
        VertexBufferContext b(r.Next()%5,r.Next(),r.Next(),r.Next()%4);
        seq=0;
        fail=(i%3==0) ? (r.Next()&63) : 0;
        result=i&1 ? S_OK : E_FAIL;
        Apply(a,b,r.Next()%1024,r.Next(),(r.Next()&~7u)|(i&7),i%31==0);
        Check(seq==4);
        std::putchar('\n');
    }
    return 0;
}
