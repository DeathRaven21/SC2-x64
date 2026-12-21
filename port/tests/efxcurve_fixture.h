#pragma once
#include "float_fixture.h"
#include <vector>

namespace efxcurve {
struct Point { float x,y; };
struct Key { float x,y,z; };
struct Curve;
void Seed(int64_t,unsigned);
Curve* Start();
void Finish(Curve*);
void Assign(Curve*,float,const std::vector<Key>&);
void Add(Curve*,Key);
void Replace(Curve*,unsigned,Key);
void Erase(Curve*,unsigned);
void Scale(Curve*,float,float);
void Check(Curve*,Point);
double Eval(Curve*,float);
int Cursor();

inline int Run(int argc,char** argv) {
    int count=argc>1 ? std::atoi(argv[1]) : 1024;
    floats::Random rng{0x567870};
    Curve* c=Start();
    for (int i=0;i<count;++i) {
        if (i%129==0) {
            int64_t times[]{0,1600000000,2147483647,0x7fffd27f,0x7fffd280,0x100000000ll};
            Seed(times[(i/129)%6],rng.Next());
        }
        unsigned n=i%8<4 ? i%4 : rng.Next()%67;
        std::vector<Key> initial;
        for (unsigned j=0;j<n;++j) {
            float z=rng.Value();
            if (n==1) {
                float fixed[]{0,0.001f,-0.001f,0.00099f,-0.00099f};
                z=fixed[(i/8)%5];
            }
            initial.push_back({float(rng.Next()%23)-8,rng.Value(),z});
        }
        Assign(c,i%29==0 ? 0.f : float(rng.Next()%16+1),initial);
        Check(c,{rng.Value(),rng.Value()});
        for (float x:{-100.f,0.f,3.5f,17.f,100.f}) floats::Print(Eval(c,x));
        n=n ? n : 1;
        if (!(i%3)) {
            Erase(c,rng.Next()%n);
            --n;
            Check(c,{0,0});
            floats::Print(Eval(c,0.5f));
        }
        Add(c,{3,rng.Value(),rng.Value()});
        Add(c,{3,4,1});
        Add(c,{-18,7,-3});
        Add(c,{100,77,0});
        n+=4;
        Check(c,{3,4});
        floats::Print(Eval(c,3));
        Replace(c,rng.Next()%n,{rng.Value(),rng.Value(),rng.Value()});
        if (i%29) Scale(c,-4,8);
        Check(c,{rng.Value(),rng.Value()});
        floats::Print(Eval(c,rng.Value()*0.02f));
        std::printf("%d\n",Cursor());
    }
    Finish(c);
    return 0;
}
} // namespace efxcurve
