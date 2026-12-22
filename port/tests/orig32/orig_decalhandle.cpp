#include "decal_handle.h"

namespace decalinfo {
struct Original : Script {
    U type,ptr;
    Original() {
        type=bptest::Describe(0x154d59c,0xd8);
        ptr=Call(0x8b64d0);
        Check(ptr==bptest::Describe(0x155f7c4,4));
        bptest::ReleaseType(ptr);
        U data[26]{},copy[26]{};
        Call(0xb5cb00,{0,P(data)});
        data[0]=Word(type);
        Call(0x8b1b00,{P(data)});
        Call(0x8b2640,{P(data)});
        Call(0x8b69c0,{P(copy)});
        for (U i=18;i<24;++i) {
            Check(data[i]==Word(type+4*i));
            Check(copy[i]==Word(ptr+4*i));
        }
        Call(0x8b1ac0,{0,0,0,0,P(data)});
        Check(data[0]==0x131f4a4);
        U live[54]{};
        Call(0x8b0370,{},{P(live)});
        Pointer(0);
        Pointer(P(live));
        Call(0x8b0680,{},{P(live)});
    }
    void Pointer(U target) {
        U iface=Call(Slot(ptr,6),{0,ptr});
        Check(iface && iface==Call(Slot(ptr,7),{0,ptr}));
        U ref[]{P(&target),ptr},elem[2]{};
        Check(Call(0x8b6ef0,{P(ref)})==P(&target));
        Call(Slot(iface,0),{0,iface},{P(elem),P(&target),0});
        Check(elem[0]==target && elem[1]==type);
        Check(Call(Slot(iface,1),{0,iface},{P(&target)})==U(bool(target)));
        reftest::Text value{};
        Call(Slot(ptr,4),{0,ptr},{P(&value),P(ref)});
        std::string text(reftest::Data(value),value.size);
        Check(target ? text.front()=='[' && text.back()==']' : text=="NULL");
        Call(0x4034a0,{0,P(&value)});
        U info[]{target,type,0,0,1},tmp=0;
        Call(Slot(iface,3),{0,iface},{P(&tmp),P(info)});
        Check(tmp==target);
        U out[2]{};
        Call(Word(ptr+0x48),{},{P(out)});
        Check(out[0] && out[1]==ptr);
        Call(Word(ptr+0x50),{},{out[0]});
        Call(Word(ptr+0x4c),{},{P(out),P(ref)});
        Check(out[0]!=P(&target) && out[1]==ptr && Word(out[0])==target);
        Call(Word(ptr+0x50),{},{out[0]});
        Call(Word(ptr+0x54),{},{P(out),P(&tmp)});
        Check(out[0]==P(&tmp) && out[1]==ptr && tmp==target);
        tmp=0;
        Call(Word(ptr+0x58),{},{P(out),P(&tmp),P(ref)});
        Check(out[0]==P(&tmp) && out[1]==ptr && tmp==target);
    }
    template<class A> void Transfer(A& a,U i,bool read) {
        Bind(a);
        U h[54]{},p=P(h),owner[2]{};
        Call(0x8b0370,{},{p});
        if (i%3) Attach(p,read ? 0:i);
        if (!read) {
            Fill(p+0x3c,{i},2);
            Word(p+0xcc)=i*0x933713cu;
            Word(p+0xd0)=17-i;
        }
        Word(p+0xd4)=1;
        switch (i%6) {
        case 0: {
            if (read) {
                p=0;
                Check(Call(0x8b52e0,{P(owner),0,0,0,0,P(&a)},{P(&p)})==P(&a) && p);
                U empty=p;
                Check(Call(0x8b52e0,{P(owner),0,0,0,0,P(&a)},{P(&empty)})==P(&a) && !empty);
            } else if (i%12==0) {
                Check(Call(0x8b5280,{P(owner),p},{P(&a)})==P(&a));
                Check(Call(0x8b52b0,{P(owner),P(&a)})==P(&a));
            } else {
                U ref[2]{};
                Call(0x8b5e70,{},{P(ref),p});
                Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
                Call(0x8b6020,{},{P(ref),0});
                Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
            }
            break;
        }
        case 1:
            if (read) Call(0xb66560,{type,0,0,0,P(&a)},{p,0});
            else Call(0xb66df0,{P(&a),0,0,0,type},{p,0});
            break;
        case 2: Call(read?0x8b1b10:0x8b1b20,{},{P(&a),p,0,0}); break;
        case 3: case 4:
            if (read) Call(i%6==3?0x8b53b0:0x8b61a0,{P(&a),p});
            else Call(i%6==3?0x8b53c0:0x8b61b0,{p,0,0,0,0,P(&a)});
            break;
        case 5:
            if (read) Call(0x8b6c70,{P(&a),p});
            else Call(0x8b6d10,{0,0,0,0,0,P(&a)},{p});
            break;
        }
        if (read) {
            CheckTable(p,i,i%3!=0);
            Verify(p+0x3c,{i},2);
            Check(Word(p+0xcc)==i*0x933713cu && Word(p+0xd0)==17-i);
            Check((Word(p+0xd4)&255)==U(i%6!=0));
        }
        if (p!=P(h)) Call(0x8b4470,{},{p});
        Call(0x8b0680,{},{P(h)});
        Check(!state.Top() && !taskcounts32::Count(0x8b28c0));
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Writer a(f); Transfer(a,i,false); }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Reader a(f); Transfer(a,i,true); }
    }
};
} // namespace decalinfo
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    for (auto f:{0x8b1b40,0x8b1b70,0x8b2660,0x8b1ba0}) Call(f);
    decalinfo::RegisterHandles();
    Call(0xb661b0);
    int code=anires::Run<decalinfo::Original>(argc>1?std::atoi(argv[1]):512,"decalhandle32.tmp");
    for (auto f:{0x10b3440,0x10b33e0,0x10b3320,0x10b32c0}) Call(f);
    scripttask32::Finish();
    return code;
}
