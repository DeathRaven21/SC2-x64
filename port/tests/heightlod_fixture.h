#pragma once
#include "float_fixture.h"
#include "../include/gpg/Collision.h"
#include "../include/gpg/Rect.h"

namespace heightlod {
using floats::Print;
using U=uint32_t;

template<class Map>
void Dump(Map& m) {
    for (int lod=1;lod<=m.LevelCount();++lod) {
        const auto& level=m.GetLevel(lod);
        for (int i=0;i<level.width*level.height;++i) std::printf("%04x",level.errors[i]);
        std::putchar(' ');
    }
}

template<class Map,class Update,class Visible>
int Run(int argc,char** argv,Update update,Visible visible) {
    unsigned count=argc>1 ? std::atoi(argv[1]) : 1024;
    floats::Random rng{0x49e260};
    for (unsigned i=0;i<count;++i) {
        int nx=1<<(rng.Next()%6),nz=1<<(rng.Next()%6);
        if (nx==1 && nz==1) nz=2;
        Map m(nx,nz);
        for (int z=0;z<=nz;++z) for (int x=0;x<=nx;++x) {
            uint16_t raw=uint16_t(rng.Next());
            if (i%7==0) raw=uint16_t(128*(x+z)+7);
            if (i%7==1) raw=uint16_t((x^z)&1 ? 65535 : 0);
            if (i%7==2) raw=100;
            m.Data()[z*(nx+1)+x]=raw;
        }
        gpg::Rect2i whole{-2,-3,nx+2,nz+1};
        update(m,0,whole);
        Dump(m);
        int x0=int(rng.Next()%nx),z0=int(rng.Next()%nz);
        int x1=x0+1+int(rng.Next()%(nx-x0)),z1=z0+1+int(rng.Next()%(nz-z0));
        m.Data()[z0*(nx+1)+x0]=uint16_t(rng.Next());
        update(m,1,{x0,z0,x1,z1});
        Dump(m);
        m.Data()[z1*(nx+1)+x1]=uint16_t(rng.Next());
        update(m,2,{x0,z1,x1,z1});
        Dump(m);
        m.UpdateRanges(whole);
        gpg::Plane planes[40]{};
        unsigned n=i%10;
        for (auto& p:planes) {
            p.normal={rng.Value(),rng.Value(),rng.Value()};
            p.distance=rng.Value()*8;
        }
        switch (i%8) {
        case 0: n=0; break;
        case 1: n=1; planes[0]={{1,0,0},float(x0)}; break;
        case 2: n=1; planes[0]={{0,-1,0},-256}; break;
        case 3: n=2; planes[0]={{0,0,-1},-float(z0)}; planes[1]={{1,0,0},float(x1)}; break;
        case 4: n=4; planes[0]={{0,0,-1},-float(z0)}; planes[1]={{1,0,0},float(x1)};
                planes[2]={{-1,0,0},-float(x0)}; planes[3]={{0,0,1},float(z1)}; break;
        case 5: n=32; break;
        case 6: n=40; break;
        default: break;
        }
        Print(visible(m,planes,n));
        std::putchar('\n');
    }
    return 0;
}
} // namespace heightlod
