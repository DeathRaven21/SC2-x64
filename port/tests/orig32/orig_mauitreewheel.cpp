#include "maui_textures.h"
#include "../mauitreewheel_fixture.h"

namespace treewheel {
using namespace maui32;
static U Allocate(U bytes) {
    U p=Call(0xefe00e,{},{bytes});
    Check(p!=0);
    std::memset(reinterpret_cast<void*>(p),0,bytes);
    return p;
}
static void Text(U p,U id) {
    auto text=Name(id);
    Word(p+24)=15;
    Call(0x405770,{0,p},{P(text.c_str()),U(text.size())});
}

// Supply a perfect all-black tree for the erase and teardown routines.
// The original PC class has no insertion method.
static U Subtree(U head,U parent,U start,U n) {
    if (!n) return head;
    U p=Allocate(0x38),key=start+n/2;
    Word(p)=Subtree(head,p,start,n/2);
    Word(p+4)=parent;
    Word(p+8)=Subtree(head,p,key+1,n/2);
    Text(p+12,key);
    Word(p+40)=key;
    Word(p+44)=key+1;
    Word(p+48)=key+2;
    Byte(p+52)=1;
    return p;
}
static void Fill(U tree,U n) {
    auto head=Allocate(0x38);
    Word(tree+4)=head;
    Word(tree+8)=n;
    Word(head)=Word(head+4)=Word(head+8)=head;
    Word(head+52)=0x101;
    if (n) {
        U root=Subtree(head,head,0,n);
        Word(head+4)=root;
        Word(head)=Call(0x9b0030,{root});
        Word(head+8)=Call(0x9b0010,{root});
        Check(Word(Word(head)+40)==0 && Word(Word(head+8)+40)==n-1);
    }
}
struct Original : TextureState {
    U wheel=0,storage[4]{},tree=P(storage+1);
    void Start() {
        wheel=FirstChild();
        Check(Word(wheel)==0x139197c && !Word(wheel+0x130));
        Check(!Word(wheel+0x138) && !Word(wheel+0x13c) && !Word(wheel+0x140));
        U ref[2]{};
        Check(Call(0x9af090,{0,wheel},{P(ref)})==P(ref));
        Check(ref[0]==wheel && ref[1]==0x18ec710 && Word(ref[1]+8)==0x144);
        Check(Call(0x9af050)==ref[1] && Call(0x9af550)==ref[1]);
        Check(!std::strcmp(reinterpret_cast<const char*>(Call(0x9af130,{0,ref[1]})),"CMauiTreeWheel"));
    }
    void Slots(U pass) {
        Call(Slot(wheel,6),{0,wheel},{0,pass});
        Call(Slot(wheel,27),{0,wheel});
        Check(!(Call(Slot(wheel,12),{0,wheel},{0})&255));
    }
    void Populate(U n) {
        if (!n) return;
        U p=Call(0x9af7d0,{0,n});
        std::memset(reinterpret_cast<void*>(p),0,n*0x4c);
        Word(wheel+0x138)=p;
        Word(wheel+0x13c)=Word(wheel+0x140)=p+n*0x4c;
        for (U i=0;i<n;++i,p+=0x4c) {
            Text(p,i);
            for (U j=0;j<3;++j) Fill(p+0x20+16*j,(1u<<((i+j)%4))-1);
        }
    }
    void Initialize(U n) { Fill(tree,n); }
    U At(U index) {
        U p=Word(Word(tree+4));
        while (index--) Call(0x9b0120,{0,0,P(&p)});
        return p;
    }
    void Erase(U i,U j) {
        U a=At(i),b=At(j),after=0;
        Check(Call(0x9afae0,{0,0,0,0,tree,P(&after)},{a,b})==P(&after));
        Check(after==b);
        U head=Word(tree+4),p=Word(head),count=0;
        std::printf("%u:",Word(tree+8));
        while (p!=head) {
            Check(count++<Word(tree+8));
            U addr=Word(p+36)<16?p+16:Word(p+16);
            std::printf("%s/%u ",reinterpret_cast<const char*>(addr),Word(p+40));
            Call(0x9b0120,{0,0,P(&p)});
        }
        Check(count==Word(tree+8));
    }
    void End() {
        Call(0x9af980,{P(storage)});
        Check(!Word(tree+4) && !Word(tree+8));
        Call(0x983dc0,{0,root});
        Check(Byte(wheel+0xec));
        Delete(wheel,true);
    }
};
} // namespace treewheel

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    mauitest::Check(Call(0x9af660)==0xffffffffu/0x4c);
    script32::Runtime runtime;
    maui32::Prepare(true);
    for (auto fn:{0x1086fd0,0x1086ff0,0x1087010,0x1087030,0x1087040}) Call(fn);
    Call(0xb661b0);
    unsigned temp[0x78/4]{};
    Call(0xb5cb00,{0,P(temp)});
    temp[0]=bvser32::Word(0x18ec710);
    mauitest::Check(Call(0x9af140,{0,P(temp)},{0})==P(temp));
    auto rc=treewheel::Run<treewheel::Original>(argc,argv);
    Call(0x10b9b30);
    maui32::Finish();
    return rc;
}
