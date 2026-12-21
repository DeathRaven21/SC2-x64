namespace udp {
inline void Run(int n) {
    floats::Random r{0xc5412345};
    for (int i=0;i<n;++i) {
        logCase=U(i);
        BeginLog(i%8!=5);
        for (U j=0;j<3;++j) {
            const U ip=r.Next();
            const U size=j==0?0:j==1?1200:r.Next()%1201;
            const Q stamp=epoch+(Q(r.Next())<<8)+j;
            const auto bytes=Payload(size,r.Next());
            Emit(j&1,stamp,ip,uint16_t(r.Next()),bytes);
        }
        EndLog();
        UDP_CHECK(opens==closes);
        Show('e',opens);
        std::putchar('\n');
    }
}
} // namespace udp
