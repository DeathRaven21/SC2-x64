#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace reftest {
struct Sample {
    int value;
    Text title;
    std::vector<Ref> items,ptr;
};
struct Graph {
    Shape record{0},list{1},pointer{2};
    Sample sample;
    char c;
    short s;
    long l;
    signed char sc;
    unsigned char uc;
    unsigned short us;
    unsigned u;
    unsigned long ul;
    bool b;
    float f;
    Token token;
    explicit Graph(unsigned n) {
        sample.value=int(n*0x918f35u);
        c=char(n);
        s=short(n*379);
        l=long(n*0x289704du);
        sc=static_cast<signed char>(n+29);
        uc=static_cast<unsigned char>(n+43);
        us=static_cast<unsigned short>(n*413);
        u=n*31;
        ul=unsigned(n*73);
        b=n&1;
        f=float(int(n)-210)*0.125f;
        token=Token(n%5);
        auto text=std::string(n%48,'A'+n%26);
        if (n%3==0 && text.size()>2) text[2]=0;
        sample.title.assign(text.data(),text.size());
        if (n%5) sample.items={{&c,types[0]},{&s,types[1]},{&l,types[3]},{&sc,types[4]},
            {&uc,types[5]},{&us,types[6]},{&u,types[7]},{&ul,types[8]},
            {&b,types[9]},{&f,types[10]},{&token,types[12]}};
        if (n%4) sample.ptr.push_back({&sample.title,types[11]});
        auto offset=[&](void* p) { return int(static_cast<char*>(p)-reinterpret_cast<char*>(&sample)); };
        record.Add("value",types[2],offset(&sample.value),int(n%8),"signed value");
        record.Add("title",types[11],offset(&sample.title),3,"text");
        record.Add("items",&list,offset(&sample.items),7,"indexed elements");
        record.Add("ptr",&pointer,offset(&sample.ptr),0,"optional text");
    }
    Ref Root() { return {&sample,&record}; }
};
} // namespace reftest
