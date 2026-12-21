namespace reftest {
static void Run(unsigned n) {
    Register();
    for (unsigned i=0;i<n;++i) {
        Graph g(i);
        std::printf("%u ",i);
        auto root=g.Root();
        {
            View view(root,i&1 ? "Test dialog" : "Inspector for a reflected object");
            Check(view.count==1);
            view.Event(1,1);
            view.Event(1,1);
            Check(view.count==5);
            view.Event(1,4);
            view.Event(1,5);
            Check(view.count==5+g.sample.items.size()+g.sample.ptr.size());
            for (unsigned id=1;id<=view.count;++id) {
                view.Event(2,id);
                bool allowed=view.Event(3,id,L"",i%3!=0);
                std::printf("+%u%d",id,int(allowed));
            }
            view.Extra(1,{&g.sample.value,types[2]},i&1,"non-inline label for a signed integer");
            view.Event(4,2,i&2 ? L"-127" : L"  125",true,i&4);
            std::printf("=%d",g.sample.value);
            view.Event(4,3,L"edited \u03a9 \u00a9",true,i&16);
            std::printf("=%s",Data(g.sample.title));
            view.Set(2,i&32 ? L"refused value" : L"18342");
            view.Set(3,i&64 ? L"" : L"many characters, \u03bb and \u00a7");
            std::printf("=%d,%s",g.sample.value,Data(g.sample.title));
            view.Event(0,1);
        }
        std::printf("\n");
    }
}
} // namespace reftest
