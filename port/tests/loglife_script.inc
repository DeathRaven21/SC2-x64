static bool ScriptLine(int target,int category,const std::string& text,
                       const std::vector<std::string>& context,int previous) {
    std::printf("%d/%d/%d %s",target,category,previous,text.c_str());
    for (auto& s:context) std::printf(" [%s]",s.c_str());
    std::putchar('\n');
    return false;
}

static int RunScript(int n) {
    L_open(0,"main");
    for (int i=0;i<n;++i) {
        const int count=1+(i%4);
        const int closed=(i/4) & 15;
        L_create(0,(i&64)!=0);
        L_create(1,(i&128)!=0);
        L_write(1,"start");
        L_write(2,"same thread");
        L_worker([&] {
            for (int j=0;j<count;++j)
                L_open(1+j,j%2 ? "worker with heap-allocated scope text" : "short");
            L_write(3,"first worker line");
            for (int j=0;j<count;++j)
                if ((closed>>j)&1) L_close(1+j);
            L_write(4,"after close");
            // Leave the remaining owners alive until after thread teardown.
        });
        for (int j=0;j<count;++j) if (!((closed>>j)&1)) {
            if (L_active(1+j)) std::abort();
            L_close(1+j);
        }
        if (!L_active(0)) std::abort();
        L_write(5,"back on main");
        L_destroy(i&1);
        L_write(6,"one left");
        L_destroy(1-(i&1));
        L_write(7,"none left");
    }
    L_close(0);
    return 0;
}
