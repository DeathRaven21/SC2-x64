#include "research_archive.h"
#include "../researcharchive_fixture.h"

namespace researcharchive {
using namespace research32;
using namespace bvser32;
static U dbType,cmdType;
struct Observer {
    U table=0x1384ca4;
    Ring link;
};
struct Original : Root {
    Observer listeners[3];
    static void Register() {
        RegisterArchive();
        Call(0xb661b0);
        for (U f:{0x8b7b00,0x8b7c40,0x8bc680,0x8bc790,0x8bc8f0,
                  0x8b7ad0,0x8b7c10,0x8bc600,0x8bc760,0x8bc8c0,0xb661b0,
                  0x8b7b30,0x8b7c70,0x8bc6b0,0x8bc7c0,0x8bc920,
                  0x8b8630,0x8b8690,0x8bcff0,0x8bd050,0x8bd0b0,0xb661b0}) Call(f);
        dbType=bptest::Describe(0x155d310,0xcd0);
        cmdType=bptest::Describe(0x155fb3c,0x60);
        U ptr=Call(0x8be150);
        Check(bptest::Describe(0x155fe50,4)==ptr);
        Check(Word(dbType+0x10)==0x8bc630 && Word(dbType+0x14)==0x8bc8b0 &&
              Word(dbType+0x18)==0x8bc7f0 && Word(dbType+0x1c)==0x8bc8a0);
        Check(Word(cmdType+0x18)==0x8b7b60 && Word(cmdType+0x14)==0x8b7c00 &&
              Word(cmdType+0x1c)==0x8b7bf0);
    }
    static void Finish() {
        Check(!taskcounts32::Count(0x8b8960));
        bptest::ReleaseType(dbType);
        bptest::ReleaseType(Call(0x8be150));
        U scratch[27]{};
        Call(0xb5cb00,{0,P(scratch)});
        scratch[0]=Word(dbType);
        Call(0x8bc120,{0,0,0,0,P(scratch)});
        Call(0xb5cb00,{0,P(scratch)});
        scratch[0]=Word(0x1934ef8);
        for (auto f:{0x8be640,0x8be680,0x8be690}) Call(f,{P(scratch)});
        for (int i=18;i<=22;++i) Check(scratch[i]==Word(0x1934ef8+4*i));
        Call(0x8be1d0,{0,0,0,0,P(scratch)});
        Call(0x10b38b0);
        Call(0x10b3850);
        for (U f:{0x10b3820,0x10b37f0,0x10b37c0,0x10b3760,
                  0x10b3560,0x10b3530,0x109bc10,0x109bca0,0x109bc40,0x109bbb0}) Call(f);
    }
    template<class Archive> void Prepare(Archive& a,bool reading) {
        Bind(a,reading);
        for (auto& l:listeners) Bind(a,reading,P(&l),Lookup(0x155fc5c));
    }
    void Attach(U c) {
        Run(vm,table);
        U object[5]{};
        Get(P(vm.wrapper),object,"current");
        Call(0x4fb3a0,{P(object),c});
        Release(object);
        Call(0x426690,{},{vm.Get(),U(vm.Top())});
        Run(vm,nameHolder);
    }
    static void Pointer(U target,U index) {
        U ptr=Call(0x8be150),iface=Call(0x8be520,{0,ptr});
        Check(iface && iface==Call(0x8be530,{0,ptr}));
        U ref[2]{},obj[2]{},elem[2]{};
        Call(0x8be880,{P(&target),0,0,0,P(ref)});
        Call(0x8b9fb0,{target,0,0,0,P(obj)});
        Check(ref[0]==P(&target) && ref[1]==ptr && obj[0]==target && obj[1]==cmdType);
        Call(Slot(iface,0),{0,iface},{P(elem),P(&target),0});
        Check(elem[0]==target && elem[1]==cmdType);
        Check(Call(Slot(iface,1),{0,iface},{P(&target)})==U(!!target));
        reftest::Text text{};
        Call(Slot(ptr,4),{0,ptr},{P(&text),P(ref)});
        CheckText(std::string(reftest::Data(text),text.size),target);
        Call(0x4034a0,{0,P(&text)});
        U tracked[]{target,cmdType,0,0,1},copy=~0u;
        Call(Slot(iface,3),{0,iface},{P(&copy),P(tracked)});
        Check(copy==target);
        U out[2]{};
        Call(Word(ptr+0x48),{},{P(out)});
        Check(out[0] && out[1]==ptr);
        Call(Word(ptr+0x50),{},{out[0]});
        Call(Word(ptr+0x4c),{},{P(out),P(ref)});
        Check(out[0]!=P(&target) && out[1]==ptr && Word(out[0])==target);
        Call(Word(ptr+0x50),{},{out[0]});
        Call(Word(ptr+0x54),{},{P(out),P(&copy)});
        Check(out[0]==P(&copy) && out[1]==ptr && copy==target);
        copy=~0u;
        Call(Word(ptr+0x58),{},{P(out),P(&copy),P(ref)});
        Check(copy==target && Call(0x8be8b0,{P(out)})==P(&copy));
        U x=index*870733,y=index%3 ? x+1:x,id=0;
        Check(Call(0x8be970,{P(&id),index},{x})==P(&id) && id==((index<<24)|x));
        Check(Call(0x8be930,{P(&id)})==id);
        Check(Call(0x8be960,{P(&id)})==(id&0xffffffu));
        Check(Call(0x8be950,{P(&x),0,P(&y)})==U(x<y));
        Check(Call(0x8c18e0,{P(&id)})==U(id>>24!=0xff));
        Check(Call(0x8c1900,{P(&x),0,P(&y)})==U(x==y));
        U values[]{x,y,id},dest[3]{};
        Call(0x8be0c0,{P(values),P(values+1)});
        Check(values[0]==y && values[1]==x);
        Call(0x8be0c0,{P(values+1),P(values)});
        U src[]{0,P(values),P(values+3),P(values+3)},tmp[4]{};
        Check(Call(0x8bdc80,{},{P(tmp),P(src)})==P(tmp) && tmp[1] && tmp[2]==tmp[1]+12);
        Check(!std::memcmp(values,reinterpret_cast<void*>(tmp[1]),sizeof values));
        for (int size:{0,1,3,2}) {
            src[2]=P(values+size);
            Check(Call(0x8bdd40,{P(tmp)},{P(src)})==P(tmp));
            Check(tmp[2]==tmp[1]+4*size && !std::memcmp(values,reinterpret_cast<void*>(tmp[1]),size*4));
        }
        Call(0xbbc8a0,{},{tmp[1]});
        for (U f:{0x8be0d0,0x8be820}) {
            std::memset(dest,0,sizeof dest);
            Check(Call(f,{},{P(values),P(values+3),P(dest)})==P(dest+3));
            Check(!std::memcmp(values,dest,sizeof values));
        }
        std::memset(dest,0,sizeof dest);
        Check(Call(0x8be100,{0,P(values),P(values+3)},{P(dest)})==P(dest+3));
        Check(!std::memcmp(values,dest,sizeof values));
        std::memset(dest,0,sizeof dest);
        Check(Call(0x8be120,{0,0,P(values)},{P(values+3),P(dest)})==P(dest+3));
        Check(!std::memcmp(values,dest,sizeof values));
        Check(Call(0x8be850,{P(dest),0,P(values+3)},{P(values)})==P(dest+3));
        Check(!std::memcmp(values,dest,sizeof values));
        std::memset(dest,0,sizeof dest);
        Check(Call(0x8be8d0,{P(dest)},{P(values),P(values+3),0,0})==P(dest+3));
        Check(!std::memcmp(values,dest,sizeof values));
    }
    void Write(FILE* file,const Sample& s) {
        U db=NewDB(),first=0;
        for (U i=0;i<s.Size();++i) {
            U c=Call(0xefe00e,{},{0x60}),seed=s.Seed(i);
            Check(Call(0x8b75c0,{},{c})==c);
            Word(c+0x3c)=sim;
            Word(c+0x40)=s.Id(i);
            Word(c+0x44)=seed;
            Word(c+0x48)=seed%6;
            Word(c+0x4c)=seed%3;
            Word(c+0x50)=seed%2;
            Word(c+0x54)=seed<<4;
            Word(c+0x58)=seed&2 ? army:0;
            Word(c+0x5c)=1;
            Add(db,s.Id(i),c);
            if (!i) first=c;
            for (U k=0;k<s.Listeners(i);++k)
                listeners[k].link.Subscribe(*reinterpret_cast<Ring*>(c+0x34));
        }
        Pointer(first,s.index);
        if (s.Live()) Attach(first);
        Writer a(file);
        U w=P(&a),owner[2]{},mode=s.Mode();
        Prepare(a,false);
        if (!mode) {
            U ref[2]{};
            Call(0x8bda40,{db,0,0,0,P(ref)});
            Check(ref[0]==db && ref[1]==dbType);
            Call(0xb66e90,{0,0,0,0,0,w},{P(ref),2,P(owner)});
        } else if (mode==1) a.Write(dbType,reinterpret_cast<void*>(db));
        else if (mode<6) {
            U arg[2]{0,1};
            if (mode==2) Call(0x8bc630,{},{w,db,0,0,P(arg)});
            else Call(mode==3 ? 0x8bc6e0 : mode==4 ? 0x8bc720 : 0x8bd9e0,
                      {0,0,0,0,0,w},{db,P(arg)});
            Check(arg[0]==1 && arg[1]);
            if (mode==2) Call(0x8bc8b0,{},{w,db});
            else Call(mode==3 ? 0x8bc950:0x8bda80,{w,0,0,0,db});
        } else if (mode==6) a.Write(cmdType,reinterpret_cast<void*>(first));
        else if (mode==7) Call(0x8b7c00,{},{w,first,0,0});
        else if (mode==8) Call(0x8bb700,{w},{first});
        else Call(0x8b9ff0,{first},{w});
        // Check the unowned reference before the duplicate owner below
        // resets the write archive's tracked identities.
        if (mode<6) Check(Call(0x8bb490,{P(owner),first},{w})==w);
        if (mode<6 && first) Check(Call(0x8bda90,{P(owner),first},{w})==w);
        Check(Call(0x8bdac0,{P(owner),w})==w);
        U event=s.Seed(1);
        a.Write(Lookup(0x155fb10),&event);
        if (first) {
            Call(0x8bbe30,{},{w,first+0x40,0});
            Call(0x8bbea0,{},{w,first+0x4c,0});
        }
        for (auto& l:listeners) l.link.Unsubscribe();
        Clear(db);
    }
    void Read(FILE* file,const Sample& s) {
        Reader a(file);
        U r=P(&a),db=0,owner[2]{},mode=s.Mode();
        Prepare(a,true);
        if (!mode) {
            U entry=Call(0xb66610,{},{r,P(owner)});
            Check(entry && Word(entry+4)==dbType && Word(entry+0x10)==1);
            Word(entry+0x10)=2;
            db=Word(entry);
        } else if (mode==1) {
            db=NewDB();
            a.Read(dbType,reinterpret_cast<void*>(db));
        } else if (mode<6) {
            U info[6]{0,0,0,0,0,1};
            Call(0x8bc7f0,{},{r,0,0,P(info)});
            Check(info[1]==dbType && info[4]==1 && info[5]==1);
            db=info[0];
            if (s.Released()) {
                U slot[3]{};
                Word(db+16)=12;
                Call(0x404650,{0,0,0,0,3,P(slot)},{db+0x18});
            }
            if (mode==2) Call(0x8bc8a0,{},{r,db});
            else if (mode==3) Call(0x8bc9e0,{},{db,r});
            else Call(0x8bda70,{r,db});
        } else {
            db=NewDB();
            U info[6]{0,0,0,0,0,1};
            if (mode==9) Call(0x8b9fa0,{0,0,0,0,P(info)});
            else Call(0x8b7b60,{},{r,0,0,P(info)});
            Check(info[1]==cmdType && info[4]==1 && info[5]==1);
            U c=info[0];
            if (s.Live()) Attach(c);
            if (mode==6) a.Read(cmdType,reinterpret_cast<void*>(c));
            else if (mode==7) Call(0x8b7bf0,{},{r,c,0,0});
            else if (mode==8) Call(0x8bb5e0,{r},{c});
            else Call(0x8b9fe0,{c},{r});
            Check(Word(c+0x40)==~0u);
            Add(db,~0u,c);
            if (s.Live()) {
                blueprint32::Set(vm.Get(),reinterpret_cast<U*>(c+0x20),"loaded");
                Run(vm,checkTable);
            }
        }
        Check(db && Word(db)==sim && Word(db+12)==s.Size());
        Word(sim+0x9d4)=db;
        U i=0,first=0;
        for (U node=Word(Word(db+8));node!=Word(db+8);Call(0x8bd5d0,{0,0,P(&node)})) {
            U c=Word(node+16),seed=s.Seed(i);
            Check(c && Word(c+0x3c)==sim && Word(node+12)==Word(c+0x40));
            Check(Word(c+0x44)==seed && Word(c+0x58)==(seed&2 ? army:0));
            if (!i) first=c;
            for (U off=0x40;off<0x58;off+=4) Show(Word(c+off));
            Show(Word(c+0x5c)&65535);
            U link=Word(c+0x38);
            for (U j=0;j<s.Listeners(i);++j) {
                Check(link==P(&listeners[j].link));
                link=Word(link+4);
            }
            Check(link==c+0x34);
            ++i;
        }
        if (mode<6) {
            U reference=Call(0xb66610,{},{r,P(owner)});
            Check(Word(reference)==first && (!first || Word(reference+4)==cmdType));
        }
        U found=~0u;
        if (mode<6 && first)
            Check(Call(0x8bdaf0,{P(owner),0,0,0,0,r},{P(&found)})==r && found==first);
        Check(Call(0x8bdaf0,{P(owner),0,0,0,0,r},{P(&found)})==r && !found);
        U event=0;
        a.Read(Lookup(0x155fb10),&event);
        Check(event==s.Seed(1));
        if (first) {
            U fields[6]{};
            Call(0x8bbe00,{0,0,0,0,r},{P(fields),0});
            Call(0x8bbe70,{0,0,0,0,r},{P(fields+3),0});
            Check(!fields[0] && !std::memcmp(fields+1,reinterpret_cast<void*>(first+0x44),20));
        }
        for (auto& l:listeners) l.link.Unsubscribe();
        Clear(db);
    }
};
} // namespace researcharchive

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return researcharchive::Cases<researcharchive::Original>(
        argc>1 ? std::atoi(argv[1]):256,"researcharchive32.tmp");
}
