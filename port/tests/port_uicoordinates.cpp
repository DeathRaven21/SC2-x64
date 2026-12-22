#include "../src/moho/UICoordinates.h"
#include "uicoordinates_fixture.h"

namespace uicoordinates {
using namespace Moho;
struct Native {
    void Test(Trial& t) {
        draw::Point2 point{t.point.x,t.point.y};
        auto a=UICoordinates::ForHead(t,t.head).ToPixels(point);
        auto b=UICoordinates::ForHead(t,t.head).FromPixels(point);
        auto c=DivideUI(point,{t.size.x,t.size.y});
        t.Print({a.x,a.y},{b.x,b.y},{c.x,c.y});
    }
};
} // namespace uicoordinates
int main(int argc,char** argv) { return uicoordinates::Run<uicoordinates::Native>(argc,argv); }
