namespace soundtest {
int Run(int count) {
    EventSystem system;
    InitEvents(system);
    SetGlobal("short",0.25f);
    SetGlobal("a very long parameter name",-6.5f);
    SetGlobal("?missing",1.f);
    Handle h;
    const char* names[]={"B_long_event_key_0","C1","D_long_event_key_2","E3","F4","G5"};
    for (int k=0;k<count;++k) {
        attempt=unsigned(k);
        profile=!!(k&8);
        randomValue=unsigned(k)*43%100;
        volumes[2]=(k%17) ? 1.f : 0.f;
        std::printf("\n%u",attempt);
        Options(system,k%31!=3,k%29==5,!!(k&4),!!(k&2),k%4!=0,k%5);
        for (auto& e:system.events) e.state=((k+e.id)%4)|((e.id+k)%2 ? 16 : 0);
        for (int i=0;i<6;++i) {
            const char* name=names[(k+i)%6];
            Acquire(h,name);
            Inspect(h);
            Adjust(h,{float(k),-3,float(i)});
            Start(h);
            Inspect(h);
            if ((k+i)%7==0) Stop(h,k&1);
        }
        if (k%5==0) Replay(h);
        Update(0.03125f);
        for (auto& e:system.events) {
            e.state=(e.state&16) | ((e.id+k)%3);
            e.Complete(3);
        }
        Update(0.0625f);
        Show(system);
        for (auto& e:system.events) e.Complete(4);
        Update(0.25f);
        Snapshot();
    }
    Stop(h,false);
    Finish();
    return 0;
}
} // namespace soundtest
