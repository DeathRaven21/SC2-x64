#include "unitmaterial.h"
#include "../meshsections_fixture.h"

namespace meshsections {
using Surface=unitmaterial::Material;
using Sheet=unitmaterial::Sheet;
struct Ref { U ptr,control; };
struct Set { U proxy; Ref *first,*end,*capacity; };
static U slots[49]{},*device=slots,sheet[5]{};
static const Case* active;
static Set* sets;

static bool __thiscall IsReady(Sheet* s) { return Ready(s->id); }
static void __thiscall BindIndex(U self,U id,U control) {
    Check(self==P(&device) && !control);
    Indices(id);
}
static void __thiscall BindLayout(U self,U* format,U control) {
    Check(self==P(&device) && !control);
    Layout(format[1]);
}
static void __thiscall Reserve(U step,U,U count,U animated,Set* group) {
    Begin(U(group-sets),count,animated&255,step);
}
static U __stdcall Upload(U,U* first,U* end,U,U lights) {
    Pack(U(end-first)/10,lights);
    return active->Packed();
}
static void __fastcall Shader(U lights,U weights,Surface* material,U format,U shadow,U* fog,U depth) {
    Apply(material->ordinal,weights,lights,format,shadow!=0,*fog!=0,(depth&255)!=0);
}
static void __stdcall Batches(U count,U animated,U first,U indices,U low,U vertices,U stream) {
    Draw(count,animated&255,first,indices,low,vertices,stream);
}

struct Original {
    static void Setup() {
        *reinterpret_cast<U*>(0x18f3238)=P(&device);
        slots[0xb8/4]=P(reinterpret_cast<void*>(BindLayout));
        slots[0xc0/4]=P(reinterpret_cast<void*>(BindIndex));
        sheet[4]=P(reinterpret_cast<void*>(IsReady));
        HookJump(0x9ecde0,reinterpret_cast<void*>(Reserve));
        HookJump(0x9ed870,reinterpret_cast<void*>(Upload));
        HookJump(0x9dca90,reinterpret_cast<void*>(Shader));
        HookJump(0x9edf10,reinterpret_cast<void*>(Batches));
    }
    void Test(const Case& c) {
        active=&c;
        U actor[9]{},model[9]{},bp[34]{},level[16]{},batch[48]{},source[40]{};
        U entries[10*MaxItems]{},normal[]{0,c.type[0]},uv[]{0,c.type[1]};
        actor[8]=P(model);
        model[8]=(trial&8)?0:P(bp);
        bp[33]=c.step;
        for (U i=0;i<c.items;++i) entries[i*10+9]=P(actor);
        source[0x68/4]=c.skin;
        source[0x70/4]=27;
        source[0x80/4]=P(normal);
        source[0x88/4]=P(uv);
        batch[0x44/4]=P(source);
        level[0x34/4]=P(batch);
        Set groups[MaxSets]{};
        sets=groups;
        level[4]=P(groups);
        level[5]=level[6]=P(groups+c.sets);
        Surface materials[MaxSets][MaxParts]{};
        Sheet textures[MaxSets][MaxParts]{};
        Ref refs[MaxSets][MaxParts]{};
        for (U i=0;i<c.sets;++i) {
            auto* end=refs[i]+c.Parts(i);
            groups[i]={0,refs[i],end,end};
            for (U j=0;j<c.Parts(i);++j) {
                Part p(i,j);
                auto& m=materials[i][j];
                m.ordinal=int(p.id);
                m.prefix[0]=p.firstIndex;
                m.prefix[1]=p.indices;
                m.prefix[2]=p.firstVertex;
                m.prefix[3]=p.vertices;
                textures[i][j]={sheet,p.id};
                m.textures[0]={textures[i]+j,0};
                m.mode=p.mode;
                m.blend=p.blend;
                m.animateUV=p.uv;
                refs[i][j]={P(&m),0};
            }
        }
        U last=P(entries+10*c.items),shadow[3]{};
        Call(0x9df3a0,{0,P(level),U(c.requested)},
             {P(entries),last,U(c.animated),c.lights,c.shadow?P(shadow):0});
        U control[]{0,1,1};
        Ref fog{c.fog?42u:0u,c.fog?P(control):0u};
        Call(0x9df3f0,{P(&fog),0,P(level)},{P(entries),last,U(c.animated)});
        Check(control[1]==1);
    }
};
} // namespace meshsections

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return meshsections::Run<meshsections::Original>(argc,argv);
}
