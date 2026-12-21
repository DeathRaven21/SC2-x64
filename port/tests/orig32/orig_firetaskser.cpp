#include "command_list.h"
#include "script_task.h"
#include "unit_runtime.h"
#include "unit_weapon.h"
#include "../cmdactionser_fixture.h"

namespace firetaskser {
using namespace bvser32;
using cmdlist32::Bind;
using scripttask32::Stage;
using anires::Check;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U type,unitType,weaponType,stageType;
struct Original {
    unit32::Unit unit;
    weaponunit32::Weapon weapon;
    static void Init() {
        scripttask32::Setup();
        unit32::RegisterUnits(false,false);
        // Both helper constructors link the same static node. Test the
        // alternate and unlink it before running the normal initializer.
        for (U f:{0x7e6670,0x7dce50,0x7dce20,0x7dce80,0x107c5c0,0x107c5e0,0x107c620,0xb661b0}) Call(f);
        unitType=Lookup(0x1541984);
        weaponType=Lookup(0x1545264);
        stageType=Lookup(0x151d28c);
        Check(unitType && weaponType && stageType);
        type=bptest::Describe(0x155702c,0x28);
        Check(type==Call(0x7e73d0) && type==0x18e1a40);
        Check(Word(type+20)==0x7dce10 && Word(type+28)==0x7dce00);
        U temp[26]{},buf[10]{},ref[2]{};
        Call(0xb5cb00,{0,P(temp)});
        Call(0x7dcb90,{P(temp)});
        Call(0x7e6650,{P(temp)});
        for (int i:{18,20,21,23}) Check(temp[i]==Word(type+4*i));
        std::memset(temp+18,0,6*4);
        Call(0x7e7280,{P(temp)});
        Call(0x7e7290,{P(temp)});
        for (int i:{18,20,21,23}) Check(temp[i]==Word(type+4*i));
        Call(0x7dcb50,{0,0,0,0,P(temp)});
        Check(temp[0]==0x131f4a4);
        Call(0xb5cb00,{0,P(temp)});
        Call(0x7dcaf0,{0,P(temp)},{0});
        Check(temp[0]==0x131f4a4);
        Check(Call(0x7e6620,{},{P(buf)})==P(buf) && taskcounts32::Count(0x7e71b0)==1);
        Call(0x7e6640);
        Call(0x7e7c30,{},{P(ref),0});
        Check(!ref[0] && ref[1]==type);
        Call(0x7e7c30,{},{P(ref),P(buf)});
        Check(ref[0]==P(buf) && ref[1]==type && taskcounts32::Count(0x7e71b0)==1);
        Check(Call(0x7eb6a0,{},{P(ref)})==P(buf));
        Call(0x7e7c90,{},{P(buf)});
        Call(0x7e7c10,{},{0});
        Check(!taskcounts32::Count(0x7e71b0));
    }
    static void Finish() {
        Check(!taskcounts32::Count(0x7e71b0) && !taskcounts32::Count(0x409980));
        bptest::ReleaseType(type);
        for (U f:{0x10aeef0,0x10aeec0,0x10aee60}) Call(f);
        scripttask32::Finish();
    }
    template<class Archive> void Roots(Archive& a,bool reading,Stage& stage) {
        Bind(a,reading,unit.Obj(),unitType);
        Bind(a,reading,weapon.Obj(),weaponType);
        Bind(a,reading,P(&stage),stageType);
    }
    U New() {
        U ref[2]{};
        Call(0x7e7b90,{},{P(ref)});
        Check(ref[0] && ref[1]==type && !Word(ref[0]+28) && !Word(ref[0]+32) && !Word(ref[0]+36));
        return ref[0];
    }
    void Save(FILE* f,U n) {
        Stage stage;
        U task=New(),owner[2]{};
        Word(task+28)=n&4?unit.Obj():0;
        Word(task+32)=n&8?weapon.Obj():0;
        Word(task+36)=0x9e3779b9u*n;
        if (n&16) {
            U thread=Call(0x408e30,{0,0,0,0,task,P(&stage)},{0});
            Word(thread+20)=n%7;
            if (n&32) Call(0x4087f0,{thread});
        }
        Writer a(f);
        Roots(a,false,stage);
        if (n%4<2) {
            Bind(a,false,task,type);
            if (!(n%4)) a.Write(type,reinterpret_cast<void*>(task));
            else if (n&128) Call(0x7dce10,{},{P(&a),task,0,0});
            else Call(0x7ea3d0,{P(&a)},{task});
        }
        auto owned=[&](U p) { Check(Call(0x7eb650,{P(owner),p},{P(&a)})==P(&a)); };
        if (n%4==2) owned(task);
        a.Write(stageType,&stage);
        if (n%4==3) owned(task);
        if (n&64) {
            U ref[2]{};
            Call(0x7e9c00,{},{P(ref),task});
            Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),1,P(owner)});
        } else owned(0);
        stage.Destroy();
        // 0x103f0ca and 0x1045622 unwind the owned task at weapon+0x58.
        U ownerSlot=weapon.Obj()+0x58;
        Check(!Word(ownerSlot));
        Call(0x7e5f10,{ownerSlot});
        Check(taskcounts32::Count(0x7e71b0)==1);
        Word(ownerSlot)=task;
        Call(0x7e5f10,{ownerSlot});
        Word(ownerSlot)=0;
        Check(!taskcounts32::Count(0x7e71b0));
    }
    void Load(FILE* f,U n) {
        Stage stage;
        U task=0,owner[2]{};
        Reader a(f);
        Roots(a,true,stage);
        if (n%4<2) {
            Bind(a,true,task=New(),type);
            if (!(n%4)) a.Read(type,reinterpret_cast<void*>(task));
            else if (n&128) Call(0x7dce00,{},{P(&a),task,0,0});
            else Call(0x7ea340,{P(&a)},{task});
        }
        auto owned=[&](U& out) { Check(Call(0x7eb5e0,{P(owner),0,0,0,0,P(&a)},{P(&out)})==P(&a)); };
        if (n%4==2) owned(task);
        a.Read(stageType,&stage);
        if (n%4==3) owned(task);
        Check(task && taskcounts32::Count(0x7e71b0)==1);
        U alias=task;
        if (n&64) {
            U info=Call(0xb66610,{},{P(&a),P(owner)});
            Check(Word(info+16)==2);
            alias=Word(info);
        } else owned(alias);
        Check(alias==(n&64?task:0));
        Check(Word(task+28)==(n&4?unit.Obj():0) && Word(task+32)==(n&8?weapon.Obj():0));
        Check(Word(task+36)==0x9e3779b9u*n);
        U thread=Word(task+12);
        Check(bool(thread)==bool(n&16));
        if (thread) {
            Check(Word(thread+12)==P(&stage) && Word(thread+16)==task && !Byte(task+20));
            Check(Byte(thread+24)==bool(n&32) && Word(thread+20)==n%7);
        }
        stage.Destroy();
        Call(0x7e7c10,{},{task});
    }
};
} // namespace firetaskser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return cmdactionser::Cases<firetaskser::Original>(argc,argv,"firetaskser32.tmp");
}
