#include "army_console.h"
#include "blueprint_types.h"
#include "debug_draw.h"
#include "frustum.h"
#include "height_map.h"
#include "../debuggrid_fixture.h"

namespace debuggrid {
using bvser32::Word;
struct Camera {
    U pad[0x360/4]{};
    planes32::Frustum world;
    float lod=1;
    gpg::Vector4 width{},scaled{};
};
static_assert(offsetof(Camera,scaled)==0x534);
struct Original {
    static inline U types[2];
    U sim[0xb30/4]{},army[0x274/4]{0x137c9bc},db[0x100/4]{0x136722c};
    U grids[8][9]{},owners[8][3]{};
    U s=P(sim),a=P(army);
    terrain32::Map heights;
    U map=P(&heights);
    Camera camera;
    std::vector<U> occupancy=std::vector<U>(0x50174/4);
    U Mask(U i) const { return P(occupancy.data())+0x50138+i*20; }
    static void Init() {
        bvser32::Redirect();
        for (U fn:{0xb5edb0,0xb5ec70,0x1077050,0x1077070,0x1076fe0,0x1077000,0x1077030}) Call(fn);
        for (U i=0;i<2;++i) {
            U t=types[i]=bptest::Describe(i?0x154c2c0:0x154c2a0,12);
            bptest::CheckObject(t,bvser32::Lookup(0x154c1bc));
            bptest::Constructors(t);
            U ref[2]{},obj[3]{};
            Check(Call(Word(t+0x54),{},{P(ref),0})==P(ref) && !ref[0] && ref[1]==t);
            Call(Word(t+0x50),{},{0});
            Call(Word(t+0x54),{},{P(ref),P(obj)});
            Check(obj[1]==P(obj+1) && obj[2]==P(obj+1));
            for (U value:{P(obj),0u}) {
                ref[0]=ref[1]=~0u;
                Check(Call(i?0x732db0:0x732d80,{value,0,0,0,P(ref)})==P(ref));
                Check(ref[0]==value && ref[1]==t);
            }
            Call(Word(t+0x5c),{},{P(obj)});
            Check(obj[0]==0x131f4a4 && obj[1]==P(obj+1) && obj[2]==P(obj+1));
            auto label=reinterpret_cast<const char*>(Call(0x733520,{t}));
            auto help=reinterpret_cast<const char*>(Call(0x733540,{t}));
            std::printf("%s|%s\n",label,help);
        }
    }
    explicit Original(const Case& c) : heights(c.width,c.height) {
        c.Terrain(heights);
        camera.scaled=c.scale;
        auto& planes=camera.world.planes;
        planes.resize(c.count,{});
        for (unsigned j=0;j<c.count;++j) planes.mStart[j]=c.planes[j];
        camera.world.Rebuild();
        for (U i=0;i<3;++i) {
            U p=Mask(i);
            Call(0xb5a790,{p,U(c.width)},{U(c.height)});
            c.Mask(reinterpret_cast<U*>(Word(p)),Word(p+16),i);
        }
        for (U i=0;i<8;++i) if (c.Present(i)) {
            U* grid=grids[i];
            Call(0x53b890,{},{P(grid),P(&map),U(c.Step(i))});
            Word(P(db)+0x40+i*8)=P(grid);
            Word(P(db)+0x44+i*8)=P(owners[i]);
            owners[i][1]=owners[i][2]=1;
            c.Intel(i,grid[2],grid[3],[&](int x,int z)->auto& {
                return reinterpret_cast<std::int8_t*>(grid[1])[z*grid[2]+x];
            });
        }
        Word(a+0x270)=P(db);
        Word(s+0x938)=P(&a);
        Word(s+0x93c)=P(&a)+4;
        Word(s+0xb20)=P(&camera);
        Word(s+0x8d0)=P(&map);
        Word(s+0x928)=P(occupancy.data());
    }
    void Draw(unsigned i) {
        U ref[2]{};
        Call(Word(types[i]+0x48),{},{P(ref)});
        Call(bvser32::Slot(ref[0],3),{0,ref[0]},{s});
        Call(Word(types[i]+0x50),{},{ref[0]});
        auto* q=reinterpret_cast<debugdraw::Queue*>(Word(s+0x9bc));
        Check(q && Word(Word(s+0x9c0)+4)==1);
        Print(q->lines.begin,q->lines.begin ? U(q->lines.end-q->lines.begin):0,
              q->quads.begin,q->quads.begin ? U(q->quads.end-q->quads.begin):0);
        Call(0x457e00,{0,0,0,0,P(q)});
        for (U j=0;j<8;++j) if (grids[j][0]) Check(owners[j][1]==1 && owners[j][2]==1);
    }
    ~Original() {
        armyconsole32::FreeCanvas(s);
        for (U j=0;j<3;++j) Call(0xb5a800,{0,Mask(j)});
        for (auto& grid:grids) if (grid[0]) Call(0x53cdf0,{0,0,0,0,P(grid)});
    }
    static void Finish() {
        for (U t:types) {
            U item[0xa8/4]{};
            Call(0x72c2e0,{0,0,P(item)});
            item[0]=Word(t);
            Check(Call(bvser32::Slot(t,2),{0,P(item)},{0})==P(item) && item[0]==0x131f4a4);
        }
        U head=Call(0x733560);
        Check(Word(head)==types[1]+0x68 && Word(head+4)==types[0]+0x68);
        Call(0x10ab900);
        Check(Word(head)==head && Word(head+4)==head);
        for (U fn:{0x10ab8d0,0x10ab8c0,0x10ab990,0x10ab930}) Call(fn);
        for (U p:{types[0],types[1],0x18dc340u,0x18dc2d8u})
            Check(Word(p)==0x131f4a4 && !Word(p+0x2c) && !Word(p+0x3c));
    }
};
} // namespace debuggrid
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return debuggrid::Run<debuggrid::Original>(argc,argv);
}
