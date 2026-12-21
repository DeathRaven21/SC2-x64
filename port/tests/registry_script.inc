static int items[31];
static void Visit(void* item,float v) {
    printf(" %d=%d",int(static_cast<int*>(item)-items),int(v * 4));
}
static int Run(int n) {
    char name[128], buf[160];
    for (int i = 0; i < n; ++i) {
        unsigned len = (i * 23) % 128;
        memset(name,'A' + (i%26),len);
        name[len] = 0;
        unsigned cap = 1 + (i*37)%159;
        memset(buf,0,sizeof buf);
        int k = Format(buf,cap,name,1234567u+i);
        printf("%d/%s",k,buf);
        if (i%113 == 70) Reset();
        // The original uses int3 on a full insert or missing item.
        if (i%7 < 5) for (int j = 0; j < 20; ++j) {
            if (!At(j)) { Add(items + (i*43)%31,name); break; }
        }
        if (i%11 < 6) {
            void* p = At((i*71)%20);
            if (p) Remove(p);
        }
        if (i%33 == 0) RunVisit((i-50)*0.25f);
        unsigned h = 17;
        for (unsigned j = 0; j < 20; ++j) {
            h = 33*h + (At(j) ? unsigned(static_cast<int*>(At(j))-items)+1 : 0);
            for (auto s = Name(j); *s; ++s) h = 33*h + *s;
        }
        printf(" %08x\n",h);
    }
    return 0;
}
