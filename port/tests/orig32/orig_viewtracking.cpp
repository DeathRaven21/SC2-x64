#include "entity_catch.h"
#include "maui_control.h"
#include "../viewtracking_fixture.h"

namespace mauitest {
using bvser32::Word;
using maui32::Byte;
struct Original : maui32::State {
    U session[12]{},cameras[2][0xc40/4]{},root[32]{},child[32]{},leaf[32]{};
    U first=P(child),second=P(leaf);
    Original() {
        U entry=Word(Word(0x14598f4+16)+16),marker=~0u;
        Check(Word(entry+4)==0x151cc68 && Word(entry+12)==0xc280d3);
        Check(entitycatch32::InvokeCatch(0xc280d3,P(&marker)+4)==0xc280b1 && !marker);
        Run(trackScript);
        Word(0x18ca63c)=P(session);
        session[10]=P(vm.wrapper);
        root[10]=P(&first);root[11]=P(&first)+4;
        child[10]=P(&second);child[11]=P(&second)+4;
        for (auto& camera:cameras) {
            camera[1]=camera[2]=P(camera+1);
            stats32::Init(*reinterpret_cast<stats32::Text*>(camera+0x5c8/4),"WorldCamera");
        }
    }
    ~Original() {
        Word(0x18ca63c)=Word(0x18f3d98)=Word(0x18f3dec)=0;
        for (auto& camera:cameras) Call(0x4034a0,{0,P(camera)+0x5c8});
    }
    void Begin(U i) {
        Run("result=''");
        Word(0x18f3d98)=i%8?1:0;
        Word(0x18f3dec)=i%7?P(root):0;
        Byte(P(root)+0x78)=bool(i&4);Byte(P(child)+0x78)=bool(i&8);Byte(P(leaf)+0x78)=bool(i&16);
        Call(0x1092990);
        Check(Word(0x18f56b8)==0x13b02c0 && Word(0x18f56bc)==0x18f56bc && Word(0x18f56c0)==0x18f56bc);
    }
    void Attach(U id) { Call(0xc281c0,{P(cameras[id])}); }
    void Notify(U id,const char* name,bool value) {
        U storage[7]{};
        stats32::Init(*reinterpret_cast<stats32::Text*>(storage),name);
        Call(0x9c5e70,{0,0,0,0,0,P(cameras[id]+1)},
             {storage[0],storage[1],storage[2],storage[3],storage[4],storage[5],storage[6],U(value)});
    }
    void Stop(U id) {
        cameras[id][0xbb0/4]=2;
        Call(0x9ba4b0,{0,P(cameras[id])});
    }
    void Show() {
        int active=-1;
        for (U i=0;i<2;++i) {
            U head=P(cameras[i]+1);
            Check(Word(head)==Word(head+4));
            if (Word(head)!=head) {
                Check(active==-1 && Word(head)==0x18f56bc && Word(0x18f56bc)==head &&
                      Word(0x18f56c0)==head);
                active=int(i);
            }
        }
        Status(active,Byte(P(root)+0x78),Byte(P(child)+0x78),Byte(P(leaf)+0x78));
    }
    void Detach(U kind) {
        const U exits[]{0x10c0630,0x1062b30,0xfdf5b0,0xfdf5c0,0xc28130};
        Call(exits[kind]);
        Check(Word(0x18f56b8)==0x13b0224 && Word(0x18f56bc)==0x18f56bc && Word(0x18f56c0)==0x18f56bc);
    }
    void Finish() {
        Check(!vm.Top());
        std::printf(" %s",Result().c_str());
    }
};
} // namespace mauitest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    return mauitest::TrackingCases<mauitest::Original>(argc,argv);
}
