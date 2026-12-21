static void Sync(unsigned i) {
    std::string path="map."+std::to_string(i);
    auto spelling=path;
    spelling[0]='M';
    auto full="mount/"+path;
    auto alias="/"+path;
    auto upper="MOUNT/"+spelling;
    Value a,b,c;
    Watch first(1),second(2);
    Read(a,path.c_str(),1,&first);
    Read(b,spelling.c_str(),1,&first);
    Read(c,spelling.c_str(),1,&second);
    Read(c,path.c_str(),2,&first);
    Read(a,alias.c_str(),1,&first);
    Read(b,upper.c_str(),1,&second);
    Notify("not present");
    if ((i&3)==1) first.detach=&second;
    if ((i&3)==2) first.detach=&first;
    if ((i&3)==3) second.Reset();
    Notify(spelling.c_str());
    Notify(full.c_str());
    first.Reset();
    second.Reset();
    Notify(path.c_str());
    fail=true;
    Read(c,path.c_str(),1);
    fail=false;
    Read(b,spelling.c_str(),1);
    Notify(path.c_str());
    invalidate=true;
    Read(a,path.c_str(),1);
    Read(b,path.c_str(),1);
    a.Reset();
    b.Reset();
    Read(c,path.c_str(),1);
}
static void Queue(unsigned i) {
    std::string root="art/characters/queue-"+std::to_string(i);
    std::string path=root+".dds",alias=path;
    alias[0]='A';
    Ticket x,y,z;
    Value a,b;
    const uint64_t now=1600000000000ull+10000ull*i+((i&1)?970:100);
    SetClock(now);
    Read(a,root.c_str(),2);
    x.Queue(path.c_str(),1);
    y.Queue(alias.c_str(),1);
    z.Queue(root.c_str(),2);
    Check(x.Same(y));
    x.Report();
    z.Report();
    Settings(false,0.1f,0);
    Step();
    Settings(true,0.1f,0);
    Step();
    SetClock(now+75);
    Step();
    SetClock(now+200);
    Settings(true,0.0f,int(i%5)*700-1);
    if (!(i&1)) invalidate=true;
    Step();
    x.Report();
    Step();
    x.Report();
    x.Finish(b);
    y.Report();
    Read(a,alias.c_str(),1);
    Notify(alias.c_str());
    x.Report();
    x.Finish(a);
    z.Report();
    z.Finish(b);
    x.Reset();
    y.Reset();
    z.Reset();
    Step();
    // Requests which expire in the queue must be skipped.
    for (unsigned k=0;k<7+(i&3);++k) {
        auto key=root+"/"+std::to_string(k);
        x.Queue(key.c_str(),2);
    }
    y.Queue(root.c_str(),1);
    poll=true;
    Read(a,path.c_str(),2);
    fail=true;
    x.Finish(b);
    x.Report();
    Step();
    y.Report();
    fail=false;
    y.Finish(a);
    Step();
}
static void Burst() {
    // Grow the queue past several deque blocks. Release alternating entries
    // and check both duplicate retention and callback spill beyond eight.
    Ticket requests[67];
    Value out;
    Watch observers[]={Watch(0),Watch(1),Watch(2),Watch(3),Watch(4),
                       Watch(5),Watch(6),Watch(7),Watch(8),Watch(9)};
    SetClock(millis+2000);
    for (unsigned k=0;k<67;++k) {
        auto name="/burst/"+std::to_string(k);
        requests[k].Queue(name.c_str(),1);
        if (k&1) requests[k].Reset();
    }
    Settings(true,0,0);
    for (unsigned k=0;k<34;++k) Step();
    Step();
    for (auto& watcher:observers) Read(out,"/burst/62",1,&watcher);
    observers[1].detach=&observers[6];
    Notify("MOUNT/BURST/62");
    requests[62].Report();
    requests[62].Finish(out);
    Notify("mount/burst/62");
}
static int Run(int count) {
    SetClock(1600000000000ull);
    Start();
    Factory first(1),second(2),unused(3);
    first.Bind();
    unused.Bind();
    second.Bind();
    unused.Unbind();
    Init();
    Step();
    {
        Value value;
        Read(value,"",1);
        Read(value,"/nomatch",1);
        Read(value,"/bad:name",1);
        Read(value,"//shared/public",1);
        Ticket t;
        t.Queue("/nomatch",1);
        t.Report();
    }
    for (int i=0;i<count;++i) {
        std::printf("\n%u",unsigned(i));
        Sync(i);
        Queue(i);
        std::printf(" !%u",live);
        Check(!live);
    }
    Burst();
    second.Unbind();
    first.Unbind();
    first.Bind(); // initialized mType reused
    {
        Value x;
        Read(x,"late",1);
    }
    first.Unbind();
    Stop();
    Stop();
    End();
    std::puts("");
    return 0;
}
