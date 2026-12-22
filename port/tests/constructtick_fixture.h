#pragma once
#include "selectionbar_fixture.h"

namespace worldselect {
inline std::string TickRecords() {
    auto records=BarRecords();
    const std::string tag="Categories={";
    for (auto p=records.find(tag);p!=std::string::npos;p=records.find(tag,p+tag.size()))
        records.insert(p+tag.size(),"'SELECTABLE',");
    return records;
}
struct TickPlan : SelectionCase {
    explicit TickPlan(U n) : SelectionCase(n),pad(n%5<2),attached(n%37!=1),
        active(n%13!=2),cap(n%4!=1),point(n%7!=3),used((n*17%901)+.25f*(n%4)),
        limit((n*5%5000)+.25f*((n/7)%4)) {
        focus=n%19==3?~0u:0u;
    }
    bool pad,attached,active,cap,point;
    float used,limit;
    static bool Repeat(U n,U i) { return n%4==1 || (n+3*i)%7<4; }
    static bool Pause(U n,U i) { return n%3==2 || (n+5*i)%11<5; }
};
inline constexpr const char* indicators[]{"repeat_check","pause_check","repeat_queue","pause_queue","label_unitcap"};
inline void Radio(U id,U type) { std::printf(" event%u:%u",id,type); }
inline void Texture(U id,U image) { std::printf(" image%u:%u",id,image); }
inline void Queue(bool pending,bool active) { std::printf(" queue%u%u",pending,active); }
inline void Label(const char* s) { std::printf(" cap%s",s); }
inline void Tip() { std::printf(" tip"); }
inline void Control(bool shown,bool selected) { std::printf(" %u%u",shown,selected); }
} // namespace worldselect
