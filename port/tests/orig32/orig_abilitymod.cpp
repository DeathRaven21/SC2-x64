#include "ability_runtime.h"

namespace modifiers {
struct Original {
    Army army;
    unit32::Unit unit;
    U u=unit.Obj(),task[0xac/4]{},bp[0x380/4]{},p=P(task),b=P(bp);
    U abilities[6][14]{},abp[6][0x80/4]{},conditions[8]{1};
    U event[8]{},enable[6][7]{},disable[6][7]{},count=0;
    static void Init() {
        bvser32::Redirect();
        econ32::Register();
        Call(0xb661b0);
        HookJump(0x965fc0,reinterpret_cast<void*>(Army::Record));
    }
    static void Finish() {
        for (U f:{0x10a45a0,0x10a4570,0x10a4510,0x10a44e0,0x10a4480,0x10a4450,0x10a4440}) Call(f);
    }
    Original() {
        Word(u+0x1b0)=P(&army);Word(u+0x1ac)=P(army.sim);
        Word(p+0x1c)=u;Word(p+0x20)=P(army.sim);Word(p+0x30)=b;
        Word(u+0x5b8)=P(abilities);
        Word(b+0xc8)=P(conditions);
        event[1]=P(enable);event[5]=P(disable);
        for (U j=0;j<6;++j) {
            Literal(P(abp+j)+0x64,ids[j]);
            abilities[j][0]=0x1361d10;abilities[j][1]=P(abp+j);
            Literal(P(enable+j),keys[j]);Literal(P(disable+j),keys[5-j]);
        }
    }
    void Prepare(const Sample& s) {
        count=s.count;
        Word(b+0xcc)=P(conditions)+(s.require?32:0);
        Word(u+0x5bc)=P(abilities+count);
        for (U j=0;j<count;++j) Byte(P(abilities+j)+20)=(s.initial>>j)&1;
        event[2]=P(enable+s.enables);event[6]=P(disable+s.disables);
        for (U i=0;i<3;++i) {
            army.economy[14+i]=Bits(s.stored[i]);army.economy[2+i]=Bits(s.given[i]);
        }
        army.brain[0xd4/4]=s.record?u:0;
    }
    void Capture() {
        Call(0x6b2010,{},{p});
        U first=Word(p+0x70);
        Check(Word(p+0x74)-first==count*32);
        for (U i=0;i<count;++i) {
            auto& id=*reinterpret_cast<const reftest::Text*>(first+32*i);
            Check(std::string(reftest::Data(id),id.size)==ids[i]);
            Show(Byte(first+32*i+28));
        }
    }
    void State() { for (U i=0;i<count;++i) Show(Byte(P(abilities+i)+20)); }
    void Change() { Call(0x6b2210,{},{p,P(event)});State(); }
    void Restore() { Call(0x6b21c0,{},{p});State(); }
    void Transfer(const Sample& s) {
        struct ResourceEvent {
            float source,target;
            reftest::Text sourceType,targetType;
        } ev{};
        ev.source=s.sourceAmount;ev.target=s.targetAmount;
        ev.sourceType.assign(s.source,std::strlen(s.source));
        ev.targetType.assign(s.target,std::strlen(s.target));
        Show(Call(0x6b1aa0,{},{p,P(&ev)})&255);
        for (U i=0;i<3;++i) { Show(army.economy[14+i]);Show(army.economy[2+i]); }
    }
    void Release() {
        U first=Word(p+0x70);
        if (first) {
            Call(0x6b8e10,{first,0,0,0,0,Word(p+0x74)},{0});
            Call(0xbbc8a0,{},{first});
        }
        Word(p+0x70)=Word(p+0x74)=Word(p+0x78)=0;
        reftest::Text name;
        name.assign(ids[2],std::strlen(ids[2]));
        Call(0x6b2190,{0,0,0,0,P(&name)});
        Check(!name.size && name.capacity==15);
    }
};
} // namespace modifiers

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return modifiers::Cases<modifiers::Original>(argc,argv);
}
