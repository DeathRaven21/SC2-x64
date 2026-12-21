#include "orig32.h"
#include <windows.h>
struct Point2 { float x,y; };
#include "../shadowfit_fixture.h"

namespace fitcase {
using U=unsigned;
struct Original {
    void HullCase(const Points& p,Point2 a,Point2 b) {
        U words[5]{};
        Call(0xa0a090,{0,P(&p)},{P(words)});
        auto points=reinterpret_cast<Point2*>(words[1]);
        Dump(words[4]);
        for (unsigned i=0;i<words[4];++i) Dump(points[i]);
        Dump(floats::FromBits(CallSSE(0xa0b670,{0,0,0,0,0,P(words)})));
        Point2 out{},line[]={a,b};
        Call(0xa09bf0,{P(words),0,P(line)},{P(&out)});
        Dump(out);
        Call(0xbbc8a0,{},{words[1]});
    }
    Matrix3 Trap(Point2 a,Point2 b,Point2 c,Point2 d) {
        Matrix3 m{};
        Call(0xa0a670,{0,P(&c),P(&a),0,P(&b),P(&d)},{P(&m)});
        return m;
    }
    Matrix3 Project(std::array<Point2,2> n,std::array<Point2,2> f,std::array<Point2,2> c,
                    const Points& p,float percent,float width,float offset) {
        Matrix4 m{};
        Call(0xa0ab00,{P(&n),P(&f)},{P(&m),Bits(percent),Bits(width),Bits(offset),P(&c),P(&p)});
        Matrix3 result{};
        for (unsigned i=0;i<3;++i)
            result.row[i]={m.row[0][i],m.row[1][i],m.row[2][i]};
        return result;
    }
    Matrix4 Warp(const Matrix4& light,const Matrix4& full,const Matrix4& focus,
                 Vector3 eye,float z,int size,float percent) {
        Matrix4 m{};
        *reinterpret_cast<float*>(0x152686c)=percent;
        Call(0xa0b7a0,{0,P(&light)},{P(&m),P(&full),P(&focus),Bits(eye.x),Bits(eye.y),Bits(eye.z),Bits(z),U(size)});
        return m;
    }
};
}

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto inverse=dll ? GetProcAddress(dll,"D3DXMatrixInverse") : nullptr;
    if (!inverse) return 3;
    SetImport(0x10c5a78,reinterpret_cast<void*>(inverse));
    int result=fitcase::Exercise<fitcase::Original>(argc>1 ? std::atoi(argv[1]) : 128);
    FreeLibrary(dll);
    return result;
}
