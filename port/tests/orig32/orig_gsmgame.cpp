#include <process.h>
#include "gsm_game.h"
#include "script_state.h"
#include "vector_unwind.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace gsmgame {
struct Original {
    U type,options;
    Original() {
        bvser32::Redirect();
        SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
        Call(0x1066560);
        Call(0x108d820);
        for (U f:{0xadd380,0xadc4f0,0xadc4c0,0xadc520}) Call(f);
        Register();
        Call(0xb661b0);
        type=Lookup(0x15701fc);
        options=Lookup(0x1573158);
        Check(type==Call(0xa7d600) && options==Call(0xae4000));
        Check(Word(type+8)==0x1b8 && Word(options+8)==12 && Word(options+12)==1);
        Check(Word(type+28)==0xadc480 && Word(type+20)==0xadc4a0);
        Check(Word(options+28)==0xade290 && Word(options+20)==0xade370);
        for (U t:{type,options}) {
            for (int j=0;j<6;++j) Check(bool(Word(t+0x48+j*4))==(t==type && j%3!=1));
            U name=Call(Slot(t,3),{0,t});
            Check(Call(0xb5c9c0,{},{name})==t);
            std::printf("%s %u\n",reinterpret_cast<const char*>(name),Word(t+12));
        }
        U ref[2]{},storage[0x1b8/4]{};
        Call(0xadfed0,{},{P(ref)});
        Check(ref[0] && ref[1]==type);
        U p=ref[0];
        Check(Text(p+0xa0)=="demoralization" && Text(p+0xe0)=="fixed" && Word(p+0xfc)==500);
        Check(Text(p+0x100)=="On" && Text(p+0x11c)=="Off" && Text(p+0x138)=="Off");
        Check((Word(p+0x154)&255)==1 && Word(p+0x158)==2 && Word(p+0xc0)==1 && Word(p+0xd8)==1);
        Call(0xadff50,{},{p});
        Call(0xadff50,{},{0});
        Call(0xadff70,{},{P(ref),P(storage)});
        Check(ref[0]==P(storage) && ref[1]==type);
        Fill(ref[0],1);
        U tmp[3]{};
        Call(0xa7ae60,{0,0,0,0,P(tmp)});
        Call(0xa7add0,{P(tmp)},{ref[0]+0x18});
        Check(tmp[2]==Entries(1).size() && tmp[1]!=Word(ref[0]+0x1c));
        U item[0xa8/4]{};
        U first=Word(tmp[1])+12;
        Check(Call(0xa7c580,{first,0,0,0,P(item)})==P(item));
        Check((item[0]&255)==Sorted(1).front().first);
        gsmplayer::Transfer(P(item)+4,Sorted(1).front().second,true);
        Call(0xa7c5a0,{P(item)});
        Call(0xa7c210,{P(tmp)});
        Check(!tmp[2] && tmp[1]==Word(tmp[1]));
        Call(0xa7ae90,{P(tmp)});
        Check(!tmp[1] && !tmp[2]);
        for (U destroy:{0xa76ff0u,0xa7a660u}) {
            Call(0xa7ae60,{0,0,0,0,P(tmp)});
            Call(0xa7add0,{P(tmp)},{ref[0]+0x18});
            Check(tmp[2]==Entries(1).size());
            Call(destroy,{P(tmp)});
            Check(!tmp[1] && !tmp[2]);
        }
        Verify(ref[0],1);
        Call(0xadffd0,{},{ref[0]});
        Call(0xadff70,{},{P(ref),0});
        Check(!ref[0] && ref[1]==type);
    }
    ~Original() {
        for (U f:{0xadc3c0,0xadc420,0xae1980}) {
            U t[25]{};
            Call(0xb5cb00,{0,P(t)});
            t[0]=Word(f==0xae1980 ? options:type);
            if (f!=0xae1980) Call(0xadc460,{P(t)});
            Call(f,{0,P(t),0,0,P(t)},{0});
            Check(t[0]==0x131f4a4);
        }
        Finish();
    }
    script32::Runtime runtime;
    void Manager(U source,U i) {
        auto entries=Sorted(i);
        bool found=!entries.empty() && (i%3)!=1;
        auto pick=found?entries[i%entries.size()]:Players::value_type{0,0};
        U index=found?Bits(pick.second,0x10):0xabc123u;
        U p=Call(0xad5420,{},{source,index});
        Check(p && Word(p)==0x13a1984 && Word(p+0x1d0)==index);
        Check(Call(0xad8350,{0,0,0,0,p})&255);
        bool campaign=*reinterpret_cast<bool*>(source+0xdd);
        Check(bool(Call(0xad8390,{0,0,0,0,p})&255)==campaign);
        U local=Call(0xad81d0,{0,0,0,0,0,p});
        if (found) gsmplayer::Transfer(local,pick.second,true);
        else Check(local==p+0x1d4 && Word(local+16)==~0u);
        U selected=0,lookup=0;
        Check(Call(0xad4d80,{0,0,0,0,0,p},{P(&selected),index})==P(&selected));
        Check(Call(0xad4d40,{0,0,0,0,0,P(&lookup)},{p+0x18,index})==P(&lookup));
        Check(selected==lookup && selected==(found ? local-16:Word(p+0x34)));
        gsmplayer::Record key;
        Word(P(&key)+0x10)=index;
        *reinterpret_cast<unsigned char*>(P(&key)+0x28)=pick.first;
        Check(Call(0xad4ca0,{P(&key)},{p,P(&lookup)})==P(&lookup));
        Check(lookup==selected);
        *reinterpret_cast<unsigned char*>(P(&key)+0x28)=pick.first^1;
        Call(0xad4ca0,{P(&key)},{p,P(&lookup)});
        Check(lookup==Word(p+0x34));
        Record copied;
        Player(P(&copied),7,999);
        Option(P(&copied),"stale");
        Check(Call(0xad82d0,{0,p},{P(&copied)})&255);
        Verify(P(&copied),i);
        Runtime(P(&copied),true);
        U ptr[2]{},other[2]{};
        Check(Call(0xad8460,{},{p,P(ptr)})==P(ptr));
        Check(ptr[0] && ptr[1] && Word(ptr[1])==0x13a1ab8 && Word(ptr[1]+4)==1);
        Check(!Call(Slot(ptr[1],3),{0,ptr[1]},{0x15701fc}));
        Check(Call(0xad8500,{P(other),P(ptr)})==P(other));
        Check(other[0]==ptr[0] && Word(ptr[1]+4)==2);
        U extra[2]{},empty[2]{};
        Check(Call(0xad8460,{},{p,P(extra)})==P(extra));
        auto assign=[](U* dst,const U* src) {
            Check(Call(0xa78410,{P(src),0,0,0,P(dst)})==P(dst));
        };
        assign(extra,extra);
        Check(extra[0]!=ptr[0] && Word(extra[1]+4)==1);
        assign(extra,other);
        Check(extra[0]==ptr[0] && extra[1]==ptr[1] && Word(ptr[1]+4)==3);
        assign(extra,ptr);
        Check(Word(ptr[1]+4)==3);
        assign(extra,empty);
        Check(!extra[0] && !extra[1] && Word(ptr[1]+4)==2);
        Verify(ptr[0],i);
        Runtime(ptr[0],true);
        Call(0xa79830,{P(other)});
        Check(Word(ptr[1]+4)==1);
        std::printf("m %u %u %u\n",Word(local+16),U(campaign),Word(ptr[0]+0x20));
        if (i<40) {
            script32::State state;
            U form=Word(0x1528298),world[0x568/4]{};
            Check(form==0x18f09e4 && !std::strcmp(reinterpret_cast<char*>(Word(form+4)),"SessionIsCampaign"));
            Check(!std::strcmp(reinterpret_cast<char*>(Word(form+12)),"Return true if the active session is a campaign session."));
            Call(Slot(form,0),{0,form},{P(state.wrapper)});
            Check(!state.Run("assert(SessionIsCampaign()==false)"));
            Word(0x18ca63c)=P(world);
            Check(!state.Run("assert(SessionIsCampaign(7)==false)"));
            world[0x564/4]=p;
            Check(!state.Run(campaign?"assert(SessionIsCampaign()==true)":"assert(SessionIsCampaign()==false)"));
            Word(0x18ca63c)=0;
        }
        Call(Slot(p,2),{0,p},{1});
        Verify(ptr[0],i);
        Call(0xa79830,{P(ptr)});

        U host=Call(0xad53c0);
        Check(host && !(Call(0xad8350,{0,0,0,0,host})&255));
        Check(Call(0xad81d0,{0,0,0,0,0,host})==host+0x1d4);
        Call(0xad54a0,{0,source},{host,P(&key)});
        Check((Word(P(&key)+0x2c)&0xff00)==0x100 && Word(host+0x38)==1);
        Check((Call(0xad8350,{0,0,0,0,host})&255) && Word(host+0x1d0)==index);
        Check((Word(host+0x3c)&0xff00)==0x100);
        local=Call(0xad81d0,{0,0,0,0,0,host});
        Check(local!=host+0x1d4 && Word(local+16)==index && (Word(local+0x2c)&0xff00)==0x100);
        Call(Slot(host,2),{0,host},{1});
    }
    void Assignments() {
        vector32::Cleanup(0xa7a5d0,{0xa7a642});
        vector32::Cleanup(0xa7bae0,{0xa7bb78});
        vector32::Cleanup(0xa7c2a0,{0xa7c32e});
        vector32::Cleanup(0xae19e0,{0xae1a4e});
        Record a,b;
        Fill(P(&a),1);
        Fill(P(&b),2);
        U x=P(&a),y=P(&b);
        Check(Call(0xad4a60,{y+0x18,0,0,0,0,x+0x18})==y+0x18);
        Check(Call(0xad4a90,{y+0xc4},{x+0xc4})==y+0xc4);
        VerifyPlayers(y,Sorted(1));
        Word(x+0x1a8)=0x7f812345;
        Word(x+0x1ac)=0xff812345;
        Word(x+0x1b0)=0x80000000;
        U data=Word(Word(x+0x1c))+16;
        Word(data+12)=0x7f812345;
        Word(data+0x38)=0xff812345;
        alignas(8) U storage[0x1b8/4]{};
        const U placed=P(storage);
        Call(0xafe200,{0,0,0,0,0,x},{placed});
        Check(Word(placed+0x1a8)==0x7fc12345 && Word(placed+0x1ac)==0xffc12345 &&
              Word(placed+0x1b0)==0x80000000);
        Check(Word(placed+0x1c)!=Word(x+0x1c) && Word(placed+0xc8)!=Word(x+0xc8));
        U player=Word(Word(placed+0x1c))+16;
        Check(Word(player+12)==0x7fc12345 && Word(player+0x38)==0xffc12345);
        Check(Word(data+12)==0x7f812345 && Word(data+0x38)==0xff812345);
        Call(0xa77ab0,{},{placed});
        Check(Call(0xad4790,{},{y,x})==y);
        Check(Word(y+0x1a8)==0x7fc12345 && Word(y+0x1ac)==0xffc12345 && Word(y+0x1b0)==0x80000000);
        data=Word(Word(y+0x1c))+16;
        Check(Word(data+12)==0x7fc12345 && Word(data+0x38)==0xffc12345);
        Call(0xae2850,{0,0,0,0,0});
        U owned=Call(0xefe00e,{},{0x1b8});
        Call(0xa76d30,{},{owned});
        Call(0xae2850,{0,0,0,0,owned});
    }
    void Save(FILE* f,U n) {
        Assignments();
        bvser32::Writer a(f);
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Record v;
            Fill(P(&v),i);
            Runtime(P(&v),false);
            Manager(P(&v),i);
            alignas(8) U storage[0x1b8/4]{};
            // Equivalent helpers with callee and caller stack cleanup.
            Call(i%2?0xafd9a0:0xafe200,{0,0,0,0,0,P(&v)},{P(storage)});
            Runtime(P(storage),true);
            Verify(P(storage),i);
            Call(0xa77ab0,{},{P(storage)});
            Record copy(v);
            U p=P(&copy);
            Runtime(p,true);
            Verify(p,i);
            if (i%3==0) Check(Call(0xa7cd10,{0,0,0,0,0,P(&a)},{p,0})==P(&a));
            else if (i%3==1) Call(0xa7d250,{},{P(&a),p,0});
            else Call(0xadc4a0,{},{P(&a),p,i%5,0});
            if (i%2) Check(Call(0xae3e50,{0,0,0,0,0,P(&a)},{p+0xc4,0})==P(&a));
            else Call(0xae3fc0,{},{P(&a),p+0xc4,0});
        }
    }
    void Load(FILE* f,U n) {
        bvser32::Reader a(f);
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Record v;
            U p=P(&v);
            Player(p,255,60000+i);
            Option(p,"old");
            Runtime(p,false);
            if (i%3==0) Check(Call(0xa7c9f0,{P(&a)},{p,0})==P(&a));
            else if (i%3==1) Call(0xa7d220,{0,0,0,0,P(&a)},{p,0});
            else Call(0xadc480,{},{P(&a),p,i%5,0});
            Verify(p,i,true);
            Runtime(p,true);
            U ref[]{p+0xc4,options};
            reftest::Text result;
            Call(Slot(options,4),{0,options},{P(&result),P(ref)});
            const auto s=Text(P(&result)),suffix=", size="+std::to_string(Options(i).size());
            Check(s.size()>=suffix.size() && s.substr(s.size()-suffix.size())==suffix);
            Option(p,"obsolete");
            if (i%2) Check(Call(0xae3dd0,{P(&a)},{p+0xc4,0})==P(&a));
            else Call(0xae3f90,{0,0,0,0,P(&a)},{p+0xc4,0});
            Verify(p,i,true);
            auto entries=Sorted(i,true);
            while (entries.size()>1) {
                U offset=(5*entries.size()+i)%entries.size();
                U lo=Word(Word(p+0x1c)),out=0;
                for (U k=0;k<offset;++k) Call(0xa7c7d0,{0,0,P(&lo)});
                U hi=lo;
                Call(0xa7c7d0,{0,0,P(&hi)});
                Call(0xa7ba50,{0,0,0,0,p+0x18},{P(&out),lo,hi});
                Check(out==hi);
                entries.erase(entries.begin()+offset);
                VerifyPlayers(p,entries);
            }
        }
    }
};
} // namespace gsmgame

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return anires::Run<gsmgame::Original>(argc>1 ? std::atoi(argv[1]):128,("gsmgame32-"+std::to_string(_getpid())+".tmp").c_str());
}
