#pragma once
#include "userlist_fixture.h"

namespace userlist {
struct Preview {
    U i;
    U Guard() const {
        constexpr U ids[]={12,13,20,0xf0000000u,8,21,11};
        return ids[i%7];
    }
    bool Factory() const { return i&1; }
    bool Building() const { return i&2; }
    const char* Text() const {
        return i%3 ? (i%3==1 ? "debug" : "building project 271") : "";
    }
    void Pose(void* out) const {
        float parts[]={1,0,0,0,float(i&63),float(int(i%15)-4),float((i+26)%91)};
        parts[i%4]=(i&4) ? .25f : -.5f;
        std::memcpy(out,parts,sizeof parts);
    }
    void Report(const void* pose,U id,float load,bool factory,bool building,const char* text) const {
        U words[7]{};
        std::memcpy(words,pose,sizeof words);
        for (auto word:words) userorders::Show(word);
        std::printf("%x %.2f %u %u [%s]",id,load,U(factory),U(building),text);
    }
};
} // namespace userlist
