#pragma once
#include "DrawMath.h"
#include <cstdint>
#include <string>
#include <vector>

namespace Moho::draw {

int GridStep(unsigned level);                                                  // 0x72cf80, 0x730d80

// Borrowed row-major height samples with one world unit per 128 counts.
struct HeightField {
    const std::uint16_t* data;
    int width,height;
    gpg::Vector3 Point(int x,int z) const;                                     // 0x72cd80
    double Sample(float x,float z) const;                                       // 0x4555e0
};

struct DebugDraw {
    using Vec=gpg::Vector3;
    using Color=std::uint32_t;
    struct Segment { Vec start,end; Color first,last; };
    struct Label { Vec origin; std::string text; int height; Color color; };
    struct WorldText { Vec origin,x,y; std::string text; int height; Color color; };
    struct ScreenText { Point2 origin; std::string text; int height; Color color; };
    struct Quad { Vec corners[4]; Color color; };
    struct GridSize { int x,y; };
    struct Box { Vec center,axes[3],extent; };

    std::vector<Segment> lines;
    std::vector<Label> labels;
    std::vector<WorldText> worldText;
    std::vector<ScreenText> screenText;
    std::vector<Quad> quads;

    void Line(Vec start,Vec end,Color first,Color last);                         // 0x455460
    void Line(Vec start,Vec end,Color color) { Line(start,end,color,color); }   // 0x4554c0
    void AddQuad(Vec a,Vec b,Vec c,Vec d,Color);                               // 0x72ca90
    void AddWorldText(Vec origin,Vec x,Vec y,const char* text,int height,Color); // 0x730920, 0x7309a0
    void TerrainLine(Point2 start,Point2 end,Color,const HeightField&);           // 0x4557a0
    void Ellipse(Vec center,Vec x,Vec y,Color,unsigned segments);               // 0x455920
    void Circle(Vec center,Vec normal,float radius,Color,unsigned segments);    // 0x455ac0
    void Sphere(Vec center,Vec normal,float radius);                            // 0x455ba0
    void Axes(Vec center,const Rotation&,float length);                         // 0x455dc0
    void WireBox(const Box&,Color);                                              // 0x455fb0
    void Grid(Vec origin,Vec x,Vec y,Point2 spacing,GridSize,Color);             // 0x456a40
    void TerrainGrid(Point2 start,Point2 end,Point2 spacing,Color,const HeightField&); // 0x456d10
    void Trajectory(Vec start,Vec end,float angle,float speed,float gravity,Color);   // 0x456df0
    void Trajectory(Vec start,Vec end,Vec velocity,Vec acceleration);          // 0x457000
    void Clear();                                                              // 0x457e00
};

} // namespace Moho::draw
