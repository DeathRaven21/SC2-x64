static void Delivered(unsigned id,const char* text) {
    std::printf("%u[%s]\n",id,text);
}
static int Run(unsigned count) {
    Init();
    Handler a(1),b(2),c(3);
    Handler* list[]={&a,&b,&c};
    a.Add();
    Print(900,"unregistered",false);
    Register();
    Print(0,"",false);
    b.Add();
    c.Add();
    for (unsigned i=0;i<count;++i) {
        auto& h=*list[(i+i/7)%3];
        if (i%7==3 || i%11==1) h.Remove();
        if (i%5==0 || i%13==6) h.Add();
        std::printf("%u|",i);
        std::string text(i%17==0 ? 300+i%317 : i%26,char('a'+i%26));
        if (i%5==2) text+="%s/%%/%d";
        Print(i,text.c_str(),i%6==2 || i%13==6);
        text.assign(1500,'X');
        if (i%7==4) h.Add();
        if (i%11==5) Drain();
        std::putchar('\n');
    }
    Drain();
    a.Remove(); b.Remove(); c.Remove();
    Finish();
    return 0;
}
