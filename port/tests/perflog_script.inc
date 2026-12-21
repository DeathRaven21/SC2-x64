static void Status(Tree& t,float score) {
    floats::Print(score);
    floats::Print(t.stats.mFrame);
    std::printf("%d [%s] [%s] [%s] %u\n",int(t.stats.mLogging),t.stats.mLogName.c_str(),
                t.stats.mLogPath.c_str(),perf::filename.c_str(),perf::calls);
    std::fwrite(perf::output.data(),1,perf::output.size(),stdout);
    if (t.stats.mLogging) std::abort();
}
static int Exercise(unsigned count) {
    floats::Random random{0x419580};
    for (U k=0;k<count;++k) {
        if (k==0 || k==500) {
            _putenv_s("TZ",k ? "EST5EDT" : "UTC0");
            _tzset();
        }
        perf::iteration=k;
        Tree t;
        perf::Start();
        Status(t,Finish(t));
        const char* names[]{nullptr,"","supcom.log","another_name_longer_than_the_inline_buffer.log"};
        Begin(t,names[k%4]);
        if (k%12==1) ClearName(t);
        Node* frame=k&1 ? &GetFloat(t.stats,"Frame_Time") : nullptr;
        Node* sim=k&2 ? &GetFloat(t.stats,"Sim_Sync") : nullptr;
        Node* dispatch=k&4 ? &GetFloat(t.stats,"Sim_Dispatch") : nullptr;
        Node* fps=k&8 ? &GetFloat(t.stats,"Frame_FPS") : nullptr;
        auto& label=GetString(t.stats,"Sim_Status");
        SetText(label,"test in progress");
        auto& ticks=IntNode(t,"Sim_Dispatch_Ticks");
        auto& nested=IntNode(t,"Late_Deep_Child_Number");
        if (k&32) FrameMode(ticks);
        for (U j=0;j<k%8+2;++j) {
            if (frame) SetFloat(*frame,random.Value());
            if (sim) SetFloat(*sim,j&1 ? random.Value() : 0.0f);
            if (dispatch) SetFloat(*dispatch,random.Value());
            if (fps) SetFloat(*fps,random.Value());
            SetInt(ticks,int(random.Next()%100));
            SetInt(nested,k%5 ? 0 : -int(random.Next()%200));
            if (k&16) Pulse(t);
            else if (k%9) Record(t);
        }
        if (k%3==1) Begin(t,""); // resets the frame counter but leaves samples
        LogTree(t,k%3);
        Status(t,Finish(t));
        perf::Start();
        Pulse(t);
        Status(t,Finish(t));
        Begin(t,"again.log");
        Status(t,Finish(t));
    }
    return 0;
}
