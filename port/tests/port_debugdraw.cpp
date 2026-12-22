#include "debugdraw_fixture.h"
#include "../src/moho/DebugDraw.h"
#include "../src/moho/CountedObject.h"

namespace debugdraw {
using namespace Moho::draw;

void Test(const Case& t,int i) {
    Moho::CountedObject a,b;
    // Keep a reference for each stack object throughout the assignments.
    a.AddRef();
    b.AddRef();
    Moho::CountedPtr<Moho::CountedObject> dst(i%3==0 ? nullptr : &a);
    Moho::CountedPtr<Moho::CountedObject> src(i%4==0 ? nullptr : i%4==1 ? &a : &b);
    dst=src;
    std::printf("%d/%d/%d ",a.mRefCount,b.mRefCount,dst.get()==src.get());
    DebugDraw q;
    HeightField h{t.heights,t.width,t.height};
    auto dump=[&](char tag) {
        Dump(tag,q.lines.begin(),q.lines.end());
        q.lines.clear();
    };
    floats::Print(h.Sample(t.start.x,t.start.y));
    floats::Print(h.Sample(t.end.x,t.end.y));
    Point2 start{t.start.x,t.start.y},end{t.end.x,t.end.y},spacing{t.spacing.x,t.spacing.y};
    q.Line(t.origin,t.x,t.color,t.other);
    q.Line(t.origin,t.y,t.color);
    q.Line(t.origin,t.z,t.other);
    q.Line(t.z,t.y,t.other,t.color);
    q.Line(t.y,t.x,t.other);
    q.lines.insert(q.lines.begin()+i%5,{t.y,t.z,t.color,t.other});
    dump('l');
    q.TerrainLine(start,end,t.color,h);
    dump('t');
    q.Ellipse(t.origin,t.x,t.y,t.color,t.segments);
    dump('e');
    q.Circle(t.origin,t.normal,t.r,t.color,t.segments);
    dump('c');
    q.Sphere(t.origin,t.normal,t.r);
    dump('s');
    q.Axes(t.origin,{t.rotation[0],t.rotation[1],t.rotation[2],t.rotation[3]},t.r);
    dump('a');
    q.WireBox({t.origin,{t.x,t.y,t.z},t.extent},t.color);
    dump('b');
    q.Grid(t.origin,t.x,t.y,spacing,{t.columns,t.rows},t.color);
    dump('g');
    q.TerrainGrid(start,end,spacing,t.other,h);
    dump('G');
    q.Trajectory(t.origin,t.z,t.angle,t.speed,t.gravity,t.color);
    dump('p');
    q.Trajectory(t.origin,t.z,t.x,t.y);
    Dump('P',q.lines.begin(),q.lines.end());
    q.labels.push_back({t.origin,"short",12,t.color});
    q.labels.push_back({t.z,"second long projected label",10,t.other});
    q.worldText.push_back({t.x,t.y,t.z,"a long world-space string",15,t.color});
    q.worldText.push_back({t.z,t.y,t.x,"last",18,t.other});
    q.screenText.push_back({start,"persistent",19,t.color});
    q.quads.push_back({{t.origin,t.x,t.y,t.z},t.color});
    if (i%2) {
        q.labels.erase(q.labels.begin());
        q.worldText.erase(q.worldText.begin());
        std::printf("%s %s\n",q.labels.front().text.c_str(),q.worldText.front().text.c_str());
    }
    q.Clear();
    q.Clear();
    // Non-advancing intervals and degenerate projectile velocities must terminate.
    q.Trajectory(t.origin,t.z,0.f,0.f,t.gravity,t.color);
    q.Trajectory(t.origin,t.z,{},Vec{});
    DebugDraw flat;
    flat.TerrainGrid({0,0},{1,1},{0,0},t.color,h);
    if (flat.lines.size()>20 || HeightField{nullptr,0,0}.Sample(0,0)!=0) std::abort();
    AfterClear(unsigned(q.lines.size()),unsigned(q.labels.size()),unsigned(q.worldText.size()),
               unsigned(q.screenText.size()),unsigned(q.quads.size()));
    if (i%3) {
        q.labels.push_back({t.origin,"short",12,t.color});
        q.labels.push_back({t.z,"second long projected label",10,t.other});
        q.worldText.push_back({t.x,t.y,t.z,"a long world-space string",15,t.color});
        q.worldText.push_back({t.z,t.y,t.x,"last",18,t.other});
    }
}
}
int main(int argc,char** argv) { return debugdraw::Run(argc,argv); }
