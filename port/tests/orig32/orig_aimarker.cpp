#include "ai_marker.h"
#include "../aimarker_fixture.h"

namespace aimarker {
using bvser32::Word;
using marker32::Markers;
struct Original {
    script32::State vm;
    U sim[0x8e0/4]{};
    marker32::Utility utility{P(sim)};
    U obj=utility.obj;
    Original() { sim[0x8dc/4]=P(vm.wrapper); }
    static void Dump(const Markers& m) {
        U first=0,last=0;
        Call(0x915760,{P(&first),P(&m)});
        Call(0x915770,{P(&last),P(&m)});
        Check(first==P(m.begin) && last==P(m.end));
        U n=Call(0x915780,{P(&m)});
        Check(n==Call(0x91a290,{P(&last),0,P(&first)}));
        std::printf("[%u] ",n);
        U i=0;
        for (auto* p=m.begin;p!=m.end;++p) {
            Check(Call(0x9157a0,{i,P(&m)})==P(p));
            Check(Call(0x915850,{P(&first),0,P(&last)})==1);
            Check(Call(0x915860,{P(&first)})==P(p));
            if ((i++&1)==0) Call(0x915890,{P(&first)});
            else {
                U old=0;
                Call(0x915870,{P(&old),0,P(&first)});
                Check(Call(0x915880,{P(&old)})==P(p));
            }
            Print(p->x,p->y,p->z);
            std::printf("'%s' ",p->name.c_str());
        }
        Check(!Call(0x9158a0,{P(&first),0,P(&last)}));
    }
    void Add(U k,bool named,float x,float y,float z,const char* name) {
        if (!named) return utility.Put(k,x,y,z,name);
        U s[7]{};
        stats32::Init(*reinterpret_cast<stats32::Text*>(s),Labels[k]);
        Call(0x9140d0,{0,0,0,0,obj},{s[0],s[1],s[2],s[3],s[4],s[5],s[6],Bits(x),Bits(y),Bits(z),P(name)});
    }
    void Nearest(U k,bool named,float x,float y,float z) {
        float v[3]{};
        if (named) {
            U s[7]{};
            stats32::Init(*reinterpret_cast<stats32::Text*>(s),Labels[k]);
            Check(Call(0x914290,{0,P(v),0,0,obj},{s[0],s[1],s[2],s[3],s[4],s[5],s[6],
                  Bits(x),Bits(y),Bits(z)})==P(v));
        } else {
            Check(Call(0x914190,{0,obj,0,0,0,P(v)},{k,Bits(x),Bits(y),Bits(z)})==P(v));
        }
        Print(v[0],v[1],v[2]);
    }
    void Within(U k,float x,float y,float z,float r) {
        Markers out;
        Check(Call(0x914350,{0,obj},{P(&out),k,Bits(x),Bits(y),Bits(z),Bits(r)})==P(&out));
        Dump(out);
    }
    void Copies(U k) {
        Markers out,empty;
        Check(Call(0x914490,{0,obj,0,0,0,P(&out)},{k})==P(&out));
        Check(Call(0x914490,{0,obj,0,0,0,P(&empty)},{14})==P(&empty));
        if (out.begin) out.begin->y=-1;
        Call(0x914510,{k,obj},{P(&out)});
        Call(0x914510,{14,obj},{P(&out)});
        Dump(out);Dump(empty);
    }
};
void Register() {
    bvser32::Redirect();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    Call(0xb5d550);
    Call(0x1083d40);
    Call(0xb661b0);
    marker32::Mark m{};
    Call(0x914090,{P(&m)});
    Check(!m.name.size && m.name.capacity==15);
    stats32::Init(m.name,"long marker cleanup test");
    Call(0x9140a0,{0,0,0,0,P(&m)});
    Check(!m.name.size && m.name.capacity==15);
    U t=bptest::Describe(0x1563aac,4);
    Check(Call(0x91a2b0)==t && t==0x18e8860);
    std::puts(reinterpret_cast<char*>(Word(t+0x64)));
    for (U p=Word(t+0x6c);p<Word(t+0x70);p+=8)
        std::printf("%u %s\n",Word(p),reinterpret_cast<char*>(Word(p+4)));
    for (U x:{1,0}) {
        U ref[2]{},value=2,ptr=x ? P(&value):0;
        Check(Call(0x919610,{},{P(ref),ptr})==P(ref));
        Check(ref[0]==ptr && ref[1]==t);
    }
}
void Release() {
    U t=0x18e8860;
    for (U f:{0x912f80,0x912fa0}) {
        U tmp[30]{};
        Call(0x41f430,{},{P(tmp)});
        tmp[0]=Word(t);
        Call(f,{0,P(tmp),0,0,P(tmp)},{0});
        Check(tmp[0]==0x131f4a4);
    }
    Call(0x10b6650);
    Check(Word(t)==0x131f4a4);
}
} // namespace aimarker
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aimarker::Register();
    int status=aimarker::Cases<aimarker::Original>(argc,argv);
    aimarker::Release();
    return status;
}
