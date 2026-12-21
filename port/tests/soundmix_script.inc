namespace soundtest {
static int Run(unsigned count) {
    System system;
    Init(system);
    Inspect();
    floats::Random random{0x511720};
    for (attempt=0;attempt<count;++attempt) {
        const char* category=attempt%8<5 ? labels[attempt%8] : "missing";
        bool mute=!!(attempt%2);
        noReverb=attempt%7==3;
        noMusic=attempt%13==4;
        Options(system,attempt%9!=7,attempt%5!=1,attempt%7==0);
        Set(category,random.Value());
        Set(labels[attempt%5],random.Value());
        Read(category);
        Read("SoundFX");
        Silence(category,mute);
        if (attempt%3==0) Filter(category);
        const char* cues[]={"Alpha","Alpha","Bravo","Xmas","?Unknown","","Long name for a music cue"};
        MusicCue(cues[attempt%7]);
        Parameter(cues[(attempt+3)%7],random.Value());
        Parameter("RANDOM",random.Value());
        Ambient(attempt%3==0 ? "" : "Hall",mute);
        Level(float(random.Next()%257)/256);
        U a=Duck(-float(random.Next()%1000)/100);
        U b=Duck(-6.f);
        U c=Duck(attempt%2 ? 0 : 1);
        Inspect();
        Undo(a);
        Undo(c);
        Inspect();
        Undo(b);
        Inspect();
        float data[53],output[53]{};
        for (auto& x:data) x=random.Value();
        Mix(data,output,4,attempt%13);
        Mix(output,output,4,attempt%13);
        Mix(nullptr,output,1,1);
        std::printf(" h%08x\n",Hash(output,sizeof(output)));
    }
    Finish();
    return 0;
}
} // namespace soundtest
