#include "camera.h"
#include "spatialtree.h"
#include "bvser.h"
#include "../userpick_fixture.h"
#include <windows.h>

namespace picktest {
using bvser32::Word;
using floats::Bits;
struct Original {
    struct Object {
        U e[0x720/4]{},bp[0x620/4]{},render[0x80/4]{},mesh[0x40/4]{},
          lod[0x30/4]{},scm[0x54/4]{},first{},entry[2]{};
    } objects[4];
    U session[0x600/4]{},world[0x800/4]{},army[2]{},armies[2]{P(army),P(army+1)};
    U outer[16]{},inner[2]{},area[6]{0,0,0,0,128,128},head[6]{},node[6]{};
    U ruleV[51]{},camV[21]{},rule=P(ruleV),cam=P(camV);
    U category[6]{},mask[8]{};
    float distance;
    camera32::Camera camera;
    static inline Original* active;
    static U __fastcall Camera(U,U) { return P(&active->camera); }
    static float __fastcall Distance(U,U) { return active->distance; }
    static void __fastcall Rect(U,U,U,U) {}
    static U __fastcall Lookup(U,U,const char* name) {
        U k=0;
        while (k<7 && std::strcmp(name,categories[k])) ++k;
        auto* at=active->mask+k;
        active->category[4]=P(at);
        active->category[5]=P(at+1);
        return P(active->category);
    }
    static void String(U p,const char* text) {
        std::strcpy(reinterpret_cast<char*>(p+4),text);
        Word(p+0x14)=std::strlen(text);
        Word(p+0x18)=15;
    }

    explicit Original(const Case& c) : distance(c.distance) {
        *reinterpret_cast<float*>(0x151de3c)=c.lowerBound;
        active=this;
        ruleV[0xc8/4]=P(reinterpret_cast<void*>(&Lookup));
        camV[2]=P(reinterpret_cast<void*>(&Camera));
        camV[4]=P(reinterpret_cast<void*>(&Rect));
        camV[20]=P(reinterpret_cast<void*>(&Distance));
        camera.SetViewport({0,0},{800,600});
        if (c.perspective) camera.SetFPS(800.f/600.f);
        else camera.SetOrthographic(80,60,1,256);
        camera.SetLookAt(c.perspective?Vector3{74,32,82}:Vector3{64,68,64},{64,8,64},
                         c.perspective?Vector3{0,1,0}:Vector3{0,0,-1});
        world[0x15c/4]=P(&cam);
        world[0x7d0/4]=P(session);
        session[0x30/4]=P(&rule);
        session[0x34/4]=P(outer);
        outer[0x34/4]=P(inner);
        inner[1]=P(area);
        area[2]=area[3]=c.minimum;
        session[0x408/4]=P(armies);
        session[0x47c/4]=Bits(1);
        // Parents in the fixture are absent or entity zero.
        session[0x60/4]=P(head);
        head[1]=P(node);
        head[5]=0x101;
        node[0]=node[1]=node[2]=P(head);
        node[4]=P(objects[0].e);
        U db=P(session)+0x68;
        Call(0x532a30,{},{db});
        Call(0x532bf0,{0,128,0,0,db},{128});
        for (U p=Word(db+4);p!=Word(db+8);p+=4)
            if (Word(p)) tree::Original::InitMasks(tree::Ptr(Word(p)));
        for (U i=0;i<4;++i) {
            const auto& t=c.items[i];
            auto& o=objects[i];
            U e=P(o.e),bp=P(o.bp);
            Word(e)=i==2?0x139f18c:0x13a094c;
            Word(e+0x1c0)=0x13a09e4;
            Word(e+0x1a8)=ids[i];
            Word(e+0x1ac)=bp;
            Word(e+0xc)=P(session);
            Word(e+0x180)=armies[i==3];
            Word(e+0xb0)=t.parent;
            Word(e+0x698)=t.flag?0x20:0;
            Word(e+0x15c)=U(t.built)+256*U(t.dead);
            Word(e+0x290)=U(t.busy)<<16;
            if (c.upgrade && i==1) Word(e+0x678)=P(objects[0].e)+8;
            Word(bp+0x5c)=i;
            String(bp+8,i==0?"u0":"other");
            String(bp+0x5fc,i==1 && c.match?"U0":"none");
            for (U k=0;k<7;++k) if (t.mask&(1u<<k)) mask[k]|=1u<<i;
            for (int j=0;j<3;++j) {
                Word(bp+0x128+4*j)=Bits(1);
                Word(P(o.render)+0x38+4*j)=Bits(t.scale);
            }
            for (U at:{e+0x70,e+0x8c}) {
                Word(at)=Bits(t.w);
                Word(at+8)=Bits(t.y);
                std::memcpy(reinterpret_cast<void*>(at+16),&t.p,12);
            }
            Word(e+0xa8)=Bits(1);
            Word(e+0x1a0)=Bits(-1);
            gpg::AxisAlignedBox limits{t.p,t.p};
            if (t.visual) {
                Word(e+0x2c)=P(o.render);
                o.render[0x20/4]=P(o.mesh);
                o.first=P(o.lod);
                o.mesh[0x30/4]=P(&o.first);
                o.mesh[0x34/4]=P(&o.first)+4;
                o.lod[0x24/4]=P(o.scm);
                std::memcpy(o.scm+0x34/4,&bounds,24);
                U box[15]{};
                Call(0xaacb40,{0,0,0,0,P(box),e},{Bits(1)});
                Call(0x49b710,{0,P(box),0,0,P(&limits)});
            }
            U flags=i==2?0x200:0x100+(i==3);
            Call(0x532830,{flags,e,0,0,P(o.entry)},{db,P(&limits)});
        }
    }
    ~Original() {
        for (auto& o:objects) Call(0x5328a0,{P(o.entry)});
        Call(0x532ae0,{},{P(session)+0x68});
    }
    U Pick(Vector3 p,float dx,float radius) {
        auto q=camera.Project(p);
        q.x+=dx;
        auto f=camera.Selection({q.x-radius,q.y-radius,q.x+radius,q.y+radius});
        U hit=Call(0xc21830,{0,P(&f)},{P(world),P(&q),Bits(radius)});
        return hit?Word(hit+0x1a8):~0u;
    }
};
} // namespace picktest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto multiply=dll?GetProcAddress(dll,"D3DXMatrixMultiply"):nullptr;
    auto inverse=dll?GetProcAddress(dll,"D3DXMatrixInverse"):nullptr;
    if (!multiply || !inverse) return 3;
    SetImport(0x10c5a64,reinterpret_cast<void*>(multiply));
    SetImport(0x10c5a78,reinterpret_cast<void*>(inverse));
    bvser32::Redirect();
    Call(0x10671e0);
    Call(0x10647a0);
    camera32::Camera::defaultLOD=1;
    camera32::Camera::fpsFov=75;
    int rc=picktest::Run<picktest::Original>(argc,argv);
    FreeLibrary(dll);
    return rc;
}
