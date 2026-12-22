#include "../src/moho/UISceneDisplay.h"
#include "sceneresize_fixture.h"
#include <stdexcept>
#include <string>

namespace resize {
using Moho::ui::SceneDisplay;
inline void Change(U i,bool enable) {
    auto& display=SceneDisplay::Get();
    if (enable) display.RegisterResize(functions[i]);
    else display.UnregisterResize(functions[i]);
}
struct Group {
    U start=0,stop=0;
    void Arrange(int w,int h) const {
        for (U i=start;i<stop;++i) resize::Arrange(i,w,h);
    }
};
struct Native {
    Group groups[3];
    Native() {
        for (bool active:{false,true}) {
            auto check=active?SceneDisplay::CheckActive:SceneDisplay::CheckPending;
            auto limit=active?0x3ffffffeu:0x3fffffffu;
            check(limit-1);
            try { check(limit);std::abort(); }
            catch (const std::length_error& e) {
                Check(e.what()==std::string(active?"map/set<T> too long":"list<T> too long"));
            }
        }
    }
    void Resize(U n,int w,int h) {
        U start=0;
        std::vector<Group*> views;
        for (U i=0;i<n;++i) {
            groups[i].start=start;
            start+=(step+i)%4;
            groups[i].stop=start;
            views.push_back(groups+i);
        }
        SceneDisplay::Get().Resize(views,w,h);
    }
    ~Native() {
        for (U i=0;i<count;++i) Change(i,false);
        SceneDisplay::Get().Resize(0,0);
    }
};
} // namespace resize
int main(int argc,char** argv) { return resize::Cases<resize::Native>(argc,argv); }
