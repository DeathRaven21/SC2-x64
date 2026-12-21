#include "weapon_world.h"

namespace projlaunch {
struct Original : WeaponWorld {
    void Step(const Sample& v) {
        auto i=v.index;
        Check(!vm.Run(PrepareShot(i).c_str()));
        Configure(ConfigureShot(v));
        U from=owner.Entity();
        Word(from+0x190)=0x1522+i;
        Word(from+0x1a8)=v.army<2?armies[v.army]:0;
        Word(owner.Obj()+0x304)=Blocked(i);
        std::memcpy(reinterpret_cast<void*>(from+0xa8),v.origin,12);
        std::memcpy(reinterpret_cast<void*>(from+0xc4),v.prev,12);
        std::memcpy(reinterpret_cast<void*>(from+0x1ac),v.pose,28);
        Word(w+0x4c)=Enabled(i)?bp:0;
        Word(w+0x5c)=2;
        std::memcpy(reinterpret_cast<void*>(w+0x68),v.goal,12);
        Word(w+0x90)=Bits(float(i%13));Word(w+0xb0)=Bits(v.damage);Word(w+0xb4)=Bits(v.radius);
        if (Manual(i)) Check(!vm.Run("launch(weapon)"));
        else if (Trigger(i)) Check(!vm.Run("assert(select('#',weapon:FireWeapon())==0)"));
        else if (Scheduled(i)) Tick();
        else Call(0x7df600,{},{w});
        Show(Word(w+0xa0));
        Show(Word(sim+0xae4));
        if (Expected(i)) {
            Check(Word(head)!=head);
            U e=Word(head)-0x60,id=Word(e+0x190);
            Check(Find(id)==e && Word(e+0x390)==bp);
            Show(id);Poses(reinterpret_cast<void*>(e+0x1ac),7);
            Poses(reinterpret_cast<void*>(e+0x318),3);
            Show(Word(e+0x338));Show(Word(e+0x33c));
            if (Scheduled(i) && !Word(sim+0xae4)) {
                for (U tick=0;tick<3;++tick) {
                    Word(sim+0x920)=v.tick+tick;
                    Call(0x408ec0,{0,stage});
                    Show(Word(e+0x1d0));Show(Word(e+0x334));Show(Word(e+0x38c));
                    Poses(reinterpret_cast<void*>(e+0x1ac),7);
                    Call(0x75e9d0,{},{e});
                }
                Check(!vm.Run("assert(shot.impact=='Air' or shot.impact=='Underwater')"));
            }
            Word(sim+0xae0)=Word(sim+0xae4)=0;
            Call(0x760110,{0,e});
            Call(0x76ce40,{},{db});
            Call(0x408ec0,{0,stage});
            Check(!Find(id));
        }
        Check(!vm.Top() && Word(head)==head);
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::printf("[%s]",reinterpret_cast<char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
    }
};
} // namespace projlaunch
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    projlaunch::PrepareWeapons();
    projlaunch::ShowBindings();
    int rc=projlaunch::Cases<projlaunch::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}