namespace reftest {
static void Run(unsigned count) {
    Register();
    for (unsigned i=0;i<count;++i) {
        Graph graph(i);
        auto root=graph.Root();
        int n=GetCount(root);
        if (n || GetCount(GetField(root,2))!=int(graph.sample.items.size())) std::abort();
        std::printf("case%u:",i);
        for (int k=0;k<GetCount(GetField(root,2));++k) {
            auto r=Subscript(GetField(root,2),k);
            if (r.mObj!=graph.sample.items[k].mObj || r.mType!=graph.sample.items[k].mType)
                std::abort();
            std::printf("[%s]",Lexical(r).c_str());
        }
        auto raw=Digest(root,nullptr,i%13);
        std::string text;
        auto result=Digest(root,&text,i%13);
        if (raw!=result) std::abort();
        std::printf(" %s\n%s",result.c_str(),text.c_str());
    }
}
} // namespace reftest
