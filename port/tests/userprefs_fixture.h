#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace prefstest {
using U=std::uint32_t;
using Strings=std::vector<std::string>;
inline void Check(bool x,int line=__builtin_LINE()) {
    if (!x) { std::fprintf(stderr,"preference check failed at %d\n",line);std::abort(); }
}
inline U Bits(float f) {
    U bits;
    std::memcpy(&bits,&f,sizeof f);
    return bits;
}
inline void Print(const Strings& items) {
    std::printf(" %u",U(items.size()));
    for (auto& s:items) std::printf(" <%s>",s.c_str());
}
template<class Client> int Run(int argc,char** argv) {
    U total=argc>1?std::atoi(argv[1]):256;
    for (U n=0;n<total;++n) {
        Client c(n);
        auto prefix=n%2?"player.inputs":"a.long.preference.key.for.this.test";
        std::string key=std::string(prefix)+".option";
        std::string list=std::string(prefix)+".items";
        int value=int(n*130903u-872018u);
        unsigned color=0xd47163c3u*n+7;
        float f=float(int(n%97)-49)*.3125f;
        Strings empty,items;
        for (U j=0;j<n%6;++j)
            items.push_back(j==2?"":j&1?"a long list entry "+std::to_string(j):std::to_string(n+j));
        Strings fallback;
        if (n%3) fallback.push_back("existing");
        c.Verify();
        std::printf("%u %d %d %08x <%s> %08x",n,c.Boolean(key,true),c.Integer(key,value),
                    Bits(c.Number(key,f)),c.Text(key,"ordinary fallback").c_str(),c.Hex(key,color));
        Print(c.List(list,fallback));
        Check(c.Option("hotkey").empty());
        c.PutBool(key,n%2);
        std::printf(" %d %d",c.Boolean(key,!(n%2)),c.Integer(key,77));
        c.PutInt(key,value);
        std::printf(" %d %08x %d",c.Integer(key,9),Bits(c.Number(key,0)),c.Boolean(key,false));
        c.PutFloat(key,f);
        std::printf(" %08x %d %s",Bits(c.Number(key,0)),c.Integer(key,0),c.Text(key,"?").c_str());
        std::string text=n%3==0?"-17.625":n%3==1?"":"text value longer than fifteen";
        c.PutString(key,text);
        std::printf(" <%s> %08x %d",c.Text(key,"?").c_str(),Bits(c.Number(key,7)),c.Boolean(key,false));
        c.PutHex(key,color);
        std::printf(" %08x %s",c.Hex(key,0),c.Text(key,"?").c_str());
        c.PutList(list,items);
        auto values=c.List(list,fallback);
        Print(values);
        for (U j=0;j<items.size();++j)
            Check(c.Text(list+"."+std::to_string(j+1),"!")==items[j]);
        c.PutString(".skipped..separators.","retained");
        auto name="Binding-"+std::to_string(n);
        c.Object("profile","{current="+std::to_string(n%2+1)+
                 ",profiles={{options={hotkey='one',advanced={name='"+name+"'}}},"
                 "{options={hotkey='two',advanced={name='second'}}}}}");
        std::printf(" %s %s %s %s",c.Text("skipped.separators","?").c_str(),
                    c.Option("hotkey").c_str(),c.Option("advanced.name").c_str(),
                    c.Text("profile.profiles.01.options.advanced.name","?").c_str());
        c.Object("profile","nil");
        Check(c.Option("hotkey").empty());
        c.Verify();
        std::puts("");
    }
    return 0;
}
} // namespace prefstest
