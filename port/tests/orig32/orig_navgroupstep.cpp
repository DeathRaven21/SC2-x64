#include "navgrid_driver.h"
#include <initializer_list>

namespace navformation {
struct OriginalStep : GridOriginal {
    // The original direction walker takes up to five steps without
    // checking grid bounds. Give each borrowed grid zero-filled margins.
    static constexpr U margin=width*6;
    B directions[width*height+margin*2]{},terrain[width*height+margin*2]{};
    explicit OriginalStep(const GridCase& d) : GridOriginal(d) {
        std::memcpy(directions+margin,d.cells,sizeof(d.cells));
        std::memcpy(terrain+margin,d.costs,sizeof(d.costs));
        grid.directions=directions+margin;
        cost.bytes=terrain+margin;
        if (d.routing&2) group[4]=0;
        if (d.routing&4) group[3]=0;
        if (d.routing&8) group[1]=agents[0].a;
        Byte(g+10)|=1;
        Write(g+0x38,Bits(d.turn));
        Write(g+0x20,Pack(d.start));Byte(g+0x75)=(d.marks>>10)&1;
        Write(g+0x44,d.marks&128?Bits(d.turn):0x7f7fffff);
        Byte(g+0x4d)=1+(d.initial&1);Byte(g+9)=(d.marks>>4)&1;
        for (U i=0;i<d.count;++i) {
            auto& a=agents[i];
            if (d.marks&64) a.Set(0x68,Pack(d.finish));
            a.params[9]=Bits(d.agents[i].radius);
            if (d.marks&32) a.Flag(0x4d)|=1;
            if (d.marks&256) a.Set(0x28,1);
        }
    }
    void Step(const GridCase& d,U) {
        if (d.routing&16) Out(Call(0xb3d8e0,{g},{Bits(d.elapsed)})&255);
        else Out(Call(0xb3e5f0,{},{g,Bits(d.elapsed)})&255);
    }
    void Snapshot(const GridCase& d) {
        Out(group[1]?Read(group[1]):0);Out(Byte(g+0x4c));
        Out(group[3]!=0);Out(group[4]!=0);Out(Byte(g+0x2c));Out(Byte(g+0x4d));Out(Byte(g+0x60));
        for (U off:{0x14,0x18,0x1c,0x20,0x24,0x28,0x30,0x34,0x38,0x3c,0x40,0x48})
            Out(Read(g+off));
        GridOriginal::Snapshot(d);
    }
};
} // namespace navformation
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();
    Call(0x108f760,{});
    return navformation::RunGrid<navformation::OriginalStep>(argc,argv);
}
