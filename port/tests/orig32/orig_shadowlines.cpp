#include "orig32.h"
struct Point2 { float x,y; };
#include "../shadowlines_fixture.h"

namespace lines {
struct Original {
    struct Owner {
        U proxy=0;
        Point2* start=nullptr;
        Point2* end=nullptr;
        Point2* limit=nullptr;
        U count=0;
        void Print() const {
            Check(Call(0xa0a020,{P(this)})==count && count<=8);
            Dump(count);
            for (U i=0;i<count;++i) Dump(start[i]);
        }
        ~Owner() {
            Call(0xa09ff0,{0,0,0,0,P(this)});
            Check(!start && !end && !limit);
        }
    };
    static void Hull(const Points& p) {
        Owner a,b,c;
        Call(0xa09f70,{P(&c)});
        c.Print();
        Check(Call(0xa09f20,{0,P(&p)},{P(&a)})==P(&a));
        Check(Call(0xa09f80,{0,0,0,0,0,P(&a)},{P(&b)})==P(&b));
        Check(a.start!=b.start);
        Check(Call(0xa09fd0,{0,0,0,0,P(&c),P(&a)})==P(&c));
        Check(a.start!=c.start && c.start!=b.start);
        if (a.count) a.start[0].x+=1;
        Call(0xa09fd0,{0,0,0,0,P(&b),P(&b)});
        a.Print(); b.Print(); c.Print();
    }
    static void Project(Point2 a,Point2 b,Point2 c,Point2 d) {
        Matrix4 m{};
        Call(0xa0aa60,{0,P(&c),P(&a)},{P(&m),P(&d),P(&b)});
        Dump(m);
    }
    static void Lines(Point2 a,Point2 b,Point2 c,Point2 d) {
        Point2 ab[2]{},cd[2]{},side[2]{},parallel[2]{},point{};
        Call(0xa09b30,{0,P(&b),P(&a)},{P(ab)});
        Call(0xa09b30,{0,P(&d),P(&c)},{P(cd)});
        Call(0xa09b60,{P(side),P(ab)});
        Call(0xa09bb0,{P(parallel),0,P(&c)},{P(side)});
        Dump(ab); Dump(side); Dump(parallel);
        Dump(CallF(0xa09d00,{P(ab),P(&c)}));
        Dump(Call(0xa09d80,{P(ab),P(cd)},{P(&point)})&255);
        Dump(point);
        Dump(CallSSE(0xa09ed0,{P(&a),P(&b)},{P(&c)}));
        Dump(Call(0xa0a030,{0,0,0,0,P(&b),P(&a)})&255);
        Call(0xa0a590,{P(&a),P(&b),0,0,P(&c),P(&point)},{P(&d)});
        Dump(point);
    }
};
} // namespace lines
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return lines::Run<lines::Original>(argc,argv);
}
