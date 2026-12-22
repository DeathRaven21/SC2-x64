#pragma once
#include "statvalues.h"
#include "../scenemovie_fixture.h"

namespace scenemovie {
struct MovieHost {
    inline static MovieHost* active;
    Sample data;
    bool disabled=false;
    U slots[19]{},players[2]{P(slots),P(slots)},which=0,subtitle[7]{};
    static U __cdecl Create(U* out) {
        Sample::Created();
        *out=P(active->players+(active->which++&1));
        return P(out);
    }
    static U __cdecl Skip(const char* name,U count) {
        Check(!std::strcmp(name,"/nomovie") && !count);
        return active->disabled;
    }
    static U __thiscall ReleasePlayer(void* self,U flag) {
        Check(flag==1);
        Sample::Released();
        return P(self);
    }
    static U __thiscall Open(void*,const char* name,U arg1,int a,int b) {
        return active->data.Open(name,arg1,a,b);
    }
    static void __thiscall Play(void*,int pos) { active->data.Play(pos); }
    static void __thiscall PauseMovie(void*,U value) { active->data.Pause(value); }
    static void __thiscall Restart(void*) { Sample::Restart(); }
    static void __thiscall Stop(void*) { Sample::Stop(); }
    static U __thiscall Loaded(void*) { return true; }
    static U __thiscall Finished(void*) { return active->data.Finished(); }
    static void __thiscall Update(void*,U value) { active->data.Update(value); }
    static int __thiscall Width(void*) { return active->data.Width(); }
    static int __thiscall Height(void*) { return active->data.Height(); }
    static int __thiscall Frames(void*) { return 0; }
    static float __thiscall Rate(void*) { return 0; }
    static U __thiscall Title(void*) {
        const auto& s=active->data.Title();
        auto* p=active->subtitle;
        p[5]=s.size();
        if (s.size()<16) {
            p[6]=15;
            std::memcpy(p+1,s.c_str(),s.size()+1);
        } else {
            p[6]=p[5];
            p[1]=P(s.c_str());
        }
        return P(p);
    }
    template<unsigned I> static U __thiscall Plane(void*,U* out) {
        Sample::Plane(I);
        out[0]=0x100+I;
        out[1]=0;
        return P(out);
    }
    static void __fastcall Sheet(U i,U,U ptr,U control) {
        Check(!control && ptr==0x100+i);
    }
    static void __stdcall Override(U text,U yuv) {
        Check((yuv&255)==1 && !std::strcmp(reinterpret_cast<const char*>(text+4),"TYUVMovie"));
    }
    explicit MovieHost(U n):data(n) {
        active=this;
        slots[0]=P(reinterpret_cast<void*>(&ReleasePlayer));
        slots[1]=P(reinterpret_cast<void*>(&Open));
        slots[3]=P(reinterpret_cast<void*>(&Play));
        slots[4]=P(reinterpret_cast<void*>(&PauseMovie));
        slots[5]=P(reinterpret_cast<void*>(&Restart));
        slots[6]=P(reinterpret_cast<void*>(&Stop));
        slots[7]=P(reinterpret_cast<void*>(&Loaded));
        slots[8]=P(reinterpret_cast<void*>(&Finished));
        slots[9]=P(reinterpret_cast<void*>(&Update));
        slots[10]=P(reinterpret_cast<void*>(&Width));
        slots[11]=P(reinterpret_cast<void*>(&Height));
        slots[12]=P(reinterpret_cast<void*>(&Frames));
        slots[13]=P(reinterpret_cast<void*>(&Rate));
        slots[15]=P(reinterpret_cast<void*>(&Title));
        slots[16]=P(reinterpret_cast<void*>(&Plane<0>));
        slots[17]=P(reinterpret_cast<void*>(&Plane<1>));
        slots[18]=P(reinterpret_cast<void*>(&Plane<2>));
    }

    static void Setup() {
        HookJump(0x43abf0,reinterpret_cast<void*>(Sheet));
        HookJump(0x43af40,reinterpret_cast<void*>(Override));
        HookJump(0x41f790,reinterpret_cast<void*>(Skip));
        HookJump(0xa73220,reinterpret_cast<void*>(Create));
    }
};
} // namespace scenemovie