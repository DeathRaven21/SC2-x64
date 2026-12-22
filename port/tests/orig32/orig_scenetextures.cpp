#include "bvser.h"
#include "ref_view.h"
#include "../scenetextures_fixture.h"

namespace scenetextures {
using bvser32::Word;
struct Item { U data[5]{},state[12]{},when=0; };
static Item items[128];
static U pool,controls[13],owners[13][3],textures[17];
static U __cdecl GetDevice() { return 0x18f9760; }
static U __thiscall GetPool(void*) { return P(&pool); }
static U* __thiscall Texture(void*,U* out,const char* name) {
    auto& item=items[requests];
    item={};
    item.when=Request(name);
    item.data[0]=P(item.state);
    item.state[8]=1;
    out[0]=item.when?P(item.data):0;
    out[1]=0;
    return out;
}
static U* __thiscall Load(void*,U* out,const char* name,U watcher,U fallback) {
    Require(!watcher && !fallback);
    U k=Loaded(name);
    out[0]=k?P(textures+loads%17):0;
    out[1]=k?P(owners[k]):0;
    if (k) ++owners[k][1];
    return out;
}
static U HandleCount() { return (Word(0x18f25a4)-Word(0x18f25a0))/8; }
static void __thiscall OnLoaded(U* widget) {
    Require(!(Word(0x18f2570)&255));
    Notify(U(widget-controls),Word(0x18f2598),HandleCount());
}
struct Original {
    U widgets[5]{},sheets[6]{};
    Original() {
        bvser32::Redirect();
        static U ops[15]{},methods[14]{},vtable[5]{};
        Word(0x1937314)|=1;
        Word(0x18f9760)=P(ops);
        ops[14]=U(GetPool);
        pool=P(methods);
        methods[13]=U(Texture);
        methods[10]=U(scenetextures::Load);
        HookJump(0x4332a0,reinterpret_cast<void*>(GetDevice));
        vtable[4]=U(OnLoaded);
        for (auto& control:controls) control=P(vtable);
        for (auto& owner:owners) owner[1]=owner[2]=1;
        Word(0x18f2588)=widgets[0]=widgets[1]=widgets[2]=P(widgets);
        Word(0x18f2594)=sheets[0]=sheets[1]=sheets[2]=P(sheets);
        widgets[4]=sheets[5]=0x101;
    }
    ~Original() {
        for (U v:{0x18f2574,0x18f259c}) {
            Require(Word(v+4)==Word(v+8));
            std::free(reinterpret_cast<void*>(Word(v+4)));
            Word(v+4)=Word(v+8)=Word(v+12)=0;
        }
        Word(0x18f2588)=Word(0x18f2594)=0;
    }
    void Begin() { Word(0x18f2570)=1; }
    void Queue(const std::string& name,U index,bool plain) {
        reftest::Text s;
        s.assign(name.data(),name.size());
        if (plain) Call(0xb27d80,{P(&s)});
        else Call(0xb27d50,{P(&s)},{P(controls+index)});
    }
    void Report() {
        State((Word(0x18f257c)-Word(0x18f2578))/28,Word(0x18f258c),
              HandleCount(),Word(0x18f2598));
    }
    void Load(const char* name) {
        reftest::Text s;
        s.assign(name,std::strlen(name));
        Call(0xb28260,{0,P(&s)});
    }
    void Preload() { Call(0xb28020); }
    void Tick() {
        for (U j=0;j<requests;++j)
            if (items[j].when<=clockTick) items[j].state[11]=1;
    }
    bool Ready() const { return Call(0xb28180)&255; }
    void Clear() { Call(0xb28200); }
    void Finalize() {
        Call(0xb27da0);
        Require(!(Word(0x18f2570)&255));
    }
    void Release() {
        Call(0xb281c0);
        for (auto& owner:owners) Require(owner[1]==1 && owner[2]==1);
    }
};
} // namespace scenetextures
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return scenetextures::Exercise<scenetextures::Original>(argc,argv);
}
