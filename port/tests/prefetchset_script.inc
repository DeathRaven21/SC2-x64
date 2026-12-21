namespace prefetchtest {
static void Run(unsigned count) {
    Register();
    Bind();
    const char* paths[]={"", "abc", "../M\\AB.dds", "/data/x.dds", "Foo/./Test", ".\\dir\\File.ext",
                         "..\\A\\B\\..\\c", "client/share", "A//B", "../../X.dds"};
    const char* sources[]={"/", "/data/fx/Gui.lua", "root/file", "a/b/c/d.ext", "Some.dae", "/maps/test"};
    const char* groups[]={"d3d_textures","d3d_deferredtextures","batch_textures",
                          "arbitrary_group_name","models","anims"};
    for (unsigned n=0;n<count;++n) {
        auto path=Resolve(paths[n%10],sources[(n/10)%6]);
        std::printf("case%u[%s] ",n,path.c_str());
        auto group=groups[n%6];
        std::string script="local set=CreatePrefetchSet() "
            "local meta=moho.CPrefetchSet "
            "assert(set.Update==meta.Update and set.Reset==meta.Reset) ";
        script+="set:Update({";
        script+=group;
        script+="={";
        for (unsigned i=0;i<n%17;++i) {
            if (i==5) script+="'skip',";
            else if (i==7) script+="37,";
            else script+="'file path "+std::to_string(i%9)+".dds',";
        }
        script+="}}) ";
        if (n%5) script+="meta.Update({_c_object=set},{d3d_textures={'alt','alt','x'}}) ";
        if (n%11==5) script+="set:Update({{'one','two'},{'three'}}) ";
        if (n%7==2) script+="set:Update({}) ";
        if (n%3==1) script+="set:Reset() set:Reset() ";
        if (n%3==2) script+="meta.Reset({_c_object=set}) ";
        Evaluate(script);
        Check(made==released);
        std::printf("%u %u\n",made,released);
    }
    Finish();
}
} // namespace prefetchtest
