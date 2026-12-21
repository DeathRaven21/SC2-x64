namespace gametime {
static int64_t timestamp;
static uint64_t sec;
static uint32_t millis;
static int64_t Now() { return timestamp; }
static void Sample(uint64_t& s,uint32_t& ms) { s=sec; ms=millis; }
static void Run(int count) {
    floats::Random random{0x19230u};
    for (int i=0;i<count;++i) {
        timestamp=100000000+int64_t(random.Next());
        sec=uint64_t(timestamp)+(i&1);
        millis=random.Next()%1000;
        auto a=Capture();
        Check(a.timestamp==timestamp && a.seconds==sec && a.milliseconds==millis);
        Print(a);
        ++timestamp;
        if ((i%7)==0) sec=(uint64_t(random.Next())<<32)|random.Next();
        else sec+=random.Next()%100;
        millis=random.Next()%1000;
        auto b=Capture();
        floats::Print(Since(b,a));
        floats::Print(Since(a,b));
        floats::Print(Ticks());
        floats::Print(Elapsed());
        std::putchar('\n');
    }
}
} // namespace gametime
