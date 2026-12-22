#include "maui_textures.h"
#include "shape_batch.h"
#include "../mauimesh_fixture.h"

namespace mauitest {
using namespace maui32;
struct Original : TextureState {
    inline static Original* active;
    Surface data;
    U sample,view[13]{},ruleSlots[18]{},rules=P(ruleSlots),mesh[9]{};
    U deviceSlots[15]{},resources[18]{},resource=P(resources),slots[10]{},sheet=P(slots);
    static U __thiscall Find(void*,U id) {
        auto* name=reinterpret_cast<const char*>(Word(id+24)<16?id+4:Word(id+4));
        return Found(name)?P(active->mesh):0;
    }
    static U __thiscall DeviceResources(void*) { return P(&active->resource); }
    static U __thiscall Create(void*,U* out,U x,U y,U format) {
        out[0]=active->data.Create(active->sample,x,y,format)?P(&active->sheet):0;
        out[1]=0;
        return P(out);
    }
    static U __thiscall Size(void*,float* out) {
        out[0]=float(int(active->data.width));
        out[1]=float(int(active->data.height));
        out[2]=0;
        return P(out);
    }
    static U __thiscall Length(void*) { return active->data.size; }
    static U __thiscall Lock(void*,U* pitch,void** pixels) { return active->data.Lock(*pitch,*pixels); }
    static U __thiscall Unlock(void*) { return active->data.Unlock(); }
    static void __stdcall Sheet(U,U address,U refs) {
        Check(!refs && address==Word(active->FirstChild()+0x130));
    }
    explicit Original(U n):sample(n) {
        active=this;
        Word(0x18ca63c)=0;
        view[12]=P(&rules);
        ruleSlots[17]=P(reinterpret_cast<void*>(&Find));
        std::memcpy(mesh+3,"example",8);mesh[7]=7;mesh[8]=15;
        deviceSlots[14]=P(reinterpret_cast<void*>(&DeviceResources));
        resources[17]=P(reinterpret_cast<void*>(&Create));
        slots[1]=P(reinterpret_cast<void*>(&Size));
        slots[3]=P(reinterpret_cast<void*>(&Length));
        slots[6]=P(reinterpret_cast<void*>(&Lock));
        slots[8]=P(reinterpret_cast<void*>(&Unlock));
        Word(0x18f9760)=P(deviceSlots);
        Byte(0x1937314)=1;
    }
    ~Original() { Word(0x18ca63c)=0;active=nullptr; }
    void Connect() { Word(0x18ca63c)=P(view); }
    void Inspect() {
        U c=FirstChild(),ref[2]{};
        Check(Word(c)==0x1390f1c);
        Call(0x9a8450,{0,c},{P(ref)});
        Check(ref[0]==c && ref[1]==0x18ec1d0 && Word(ref[1]+8)==0x154);
        Check(!std::strcmp(reinterpret_cast<char*>(Call(0x9a8500)),"CMauiMesh"));
        if (Word(c+0x13c)) {
            U name[7]{};
            Check(Call(0x9a8790,{c,0,0,0,P(name)})==P(name));
            Check(name[5]==7 && !std::strcmp(reinterpret_cast<char*>(name+1),"example"));
            Call(0x4034a0,{0,P(name)});
        }
        float q[4]{};
        Call(0x9a8830,{P(q),c});
        Trace(Word(c+0x13c),Word(c+0x130),Byte(c+0x138),int(Call(0x9a8870,{c})),
              q[0],q[1],q[2],q[3]);
    }
    void Frame() { Call(0x9a88d0,{0,FirstChild()},{Bits(.125f)});Inspect(); }
    void Direct(U n) {
        U c=FirstChild();
        Call(0x9a87e0,{c},{Bits(float(n)),Bits(-4),Bits(.5f),Bits(-.25f)});
        Call(0x9a8860,{c,n-10});
        Call(0x9a8cd0,{0,c});
        Inspect();
    }
    void Draw() {
        shapes::Session batch;
        U c=FirstChild();
        Call(0x982f60,{0,c},{Bits(.25f)});
        Call(0x9a8b80,{0,c},{P(&batch),1});
        batch.Flush();
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    maui32::PrepareTextures();
    shapes::InitShapes();
    HookJump(0x43ad00,reinterpret_cast<void*>(&mauitest::Original::Sheet));
    for (unsigned fn:{0x1086c10,0x1086c30,0x1086c50,0x1086c70,0x1086c80,0x1086c90,0x1086ca0}) Call(fn);
    Call(0xb661b0);
    unsigned temp[0x78/4]{};
    Call(0xb5cb00,{0,P(temp)});
    temp[0]=maui32::Word(0x18ec1d0);
    mauitest::Check(Call(0x9a8510,{0,P(temp)},{0})==P(temp));
    int status=mauitest::Cases<mauitest::Original>(argc,argv);
    Call(0x10b9990);
    maui32::FinishTextures();
    return status;
}
