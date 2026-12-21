namespace worker {
static void OnCallbacks() {
    VerifyWorker(++pumps<100);
    Out('P',pumps);
    if (pumps==1 && !stopping) {
        Session(false,peer,0,test&1);
        Session(true,peer^0x4000000000000000ULL,uint8_t(test%5),test&4);
    }
}
static void OnWait(unsigned delay) {
    VerifyWorker(++waits<100 && delay<=5);
    ticks+=21000+delay*1000;
    Out('W',delay);
    if (!stopping) {
        if (waits==1) DrainFailures();
        Poll();
        if (waits==2+(test%3)) {
            if (test&8) Session(true,peer,uint8_t(test%5),false);
            stopping=true;
            Release();
        }
    }
}
static int Run(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    U n=argc>1 ? U(std::atoi(argv[1])) : 256;
    floats::Random rng{0x4ad440};
    for (test=0;test<n;++test) {
        ticks=start;
        peer=(Q(rng.Next())<<32)|rng.Next();
        response.clear();
        stopping=false;
        waits=pumps=posts=requests=registered=removed=wakes=notices=0;
        Create();
        VerifyWorker(registered==2);
        if (test%7) {
            Connect(peer);
            if (test%3==0) Connect(peer+1);
        }
        if (test%11==0) {
            stopping=true;
            Release();
        }
        RunWorker();
        VerifyWorker(pumps==waits+1 && removed==2);
        VerifyWorker(!requests || requests==1);
        DrainFailures();
        Dispose();
        Out('E',pumps,waits,registered,removed,requests,posts,wakes,notices);
        std::putchar('\n');
    }
    std::fprintf(stderr,"workers=%u submissions=%llu\n",n,static_cast<unsigned long long>(sent));
    return 0;
}
} // namespace worker
