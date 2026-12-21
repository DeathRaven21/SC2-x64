#include "../src/moho/SpatialDB.h"
#include <array>
#include <optional>
#include <stdexcept>
namespace spatial { using Area=Moho::SpatialArea; }
#include "spatial_fixture.h"

namespace spatial {
using namespace Moho;
static std::optional<SpatialDB> grid;
static std::array<std::optional<SpatialEntry>,Entries> items;
static gpg::fastvector_n<SpatialEntry*,3> result;
static struct Source : SpatialBoundsSource {
    Box Bounds() const override { return spatial::Bounds(); }
} source;

static void Begin(unsigned w,unsigned h) {
    grid.emplace(w,h);
    Parameters(grid->Width(),grid->Height(),grid->Mask(),grid->Shift());
}
static void End() { grid.reset(); }
static void Add(unsigned i,unsigned flags) { items[i].emplace(*grid,flags); }
static void Remove(unsigned i) { items[i].reset(); }
static void State() { Storage(grid->BlockCount(),grid->FreeLinks()); }
static Area Convert(gpg::Rect2i r) { return Area::FromRect(r); }
static Area Convert(gpg::Rect2f r) { return Area::FromRect(r); }
static Area Convert(const Box& b) { return Area::FromBox(b); }
static Area Update(unsigned i,int mode,const Box& b) {
    bound=b;
    if (!mode) items[i]->Update(b);
    else items[i]->Update(mode==1?&source:nullptr);
    return items[i]->Area();
}
static void Rectangle(Area a,unsigned mask) { grid->Query(a,mask,result); }
static void Line(Point from,Point to,unsigned mask) { grid->QueryLine(from,to,mask,result); }
static void Result() {
    std::printf("Q%u",unsigned(result.capacity()));
    for (auto* p:result) {
        unsigned i=0;
        while (i<Entries && (!items[i] || p!=&*items[i])) ++i;
        Check(i<Entries);
        std::printf(".%u",i);
    }
    std::putchar(' ');
}
static void Insert() {
    SpatialEntry* first[]={&*items[3],&*items[0],&*items[2]};
    result.InsertRange(result.end(),first,first+2);
    result.InsertRange(result.begin()+1,first+2,first+3);
    Result();
    result.InsertRange(result.begin(),first,first+2);
    result.InsertRange(result.end(),first+1,first+2);
    Result();
}
static void Invalid() {
    try { SpatialDB bad(0,16);std::abort(); } catch (const std::invalid_argument&) {}
    try { SpatialDB bad(0xffffffff,0xffffffff);std::abort(); } catch (const std::length_error&) {}
    SpatialDB db(16,16);
    SpatialEntry item(db,0x100);
    try {
        item.Update(Box{{0,0,0},{262140,1,262140}});
        std::abort();
    } catch (const std::length_error&) {}
    item.Update(Box{{0,0,0},{16,16,16}});
    for (auto bits:{0x7fc00000u,0x7f800000u,0x7f7fffffu}) {
        db.QueryLine({0,0,0},{floats::FromBits(bits),0,1},0x100,result);
        Check(result.empty());
    }
}
} // namespace spatial

int main(int argc,char** argv) {
    spatial::Invalid();
    return spatial::Run(argc>1?unsigned(std::atoi(argv[1])):8192);
}
