#include "navwave_driver.h"
#include "../navfieldio_fixture.h"

namespace navfieldio {
struct Original {
    U dir[7]{},field[8]{};
    explicit Original(const Data& d) {
        dir[2]=field[2]=Pack(d.origin);
        dir[3]=d.id;dir[4]=d.goal;dir[5]=d.flags;
    }
    ~Original() {
        std::free(reinterpret_cast<void*>(dir[6]));
        Call(0xb57280,{P(field)});
    }
    void Read(const Data& d,bool file) {
        if (file) {
            Out(Call(0xb56f40,{},{P(dir),P("data.dir")})&255);
            Out(Call(0xb57db0,{},{P(field),P("data.fld")})&255);
            return;
        }
        U p=P(d.dirs.data()),q=P(d.costs.data());
        U a[]{0,p,p,p+U(d.dirs.size())},b[]{0,q,q,q+U(d.costs.size())};
        Out(Call(0xb570a0,{P(dir),0,0,0,P(a)})&255);Out(a[2]-p);
        Out(Call(0xb57f60,{P(field)},{P(b)})&255);Out(b[2]-q);
    }
    void Dump(const Data& d) {
        Check(dir[1]==d.w*d.h && field[1]==dir[1] && field[5]<=32);
        for (unsigned i=0;i<6;++i) Out(dir[i]);
        Body(reinterpret_cast<void*>(dir[6]),dir[1]);
        Out(field[0]);Out(field[1]);Out(field[2]);Out(field[4]);Out(field[5]);
        Body(reinterpret_cast<void*>(field[3]),3*field[1]);
        Body(reinterpret_cast<void*>(field[6]),4*field[5]);
        for (auto p:d.probes) Out(Call(0xb57200,{0,P(field)},{Pack(p)})&255);
    }
    void Write(const Data& d,bool file) {
        if (file) {
            Out(Call(0xb56eb0,{},{P(dir),P("data.dir")})&255);
            Out(Call(0xb57d20,{},{P(field),P("data.fld")})&255);
            return;
        }
        Buffer b(d.costs.size()+32);
        U p=P(b.data()),s[]{0,0,0,0,p,p,p+U(b.size())};
        Out(Call(0xb56fd0,{P(dir),0,0,0,P(s)})&255);
        Out(s[5]-p);Body(b.data(),s[5]-p);s[5]=p;
        Out(Call(0xb57e40,{0,0,0,0,P(s)},{P(field)})&255);
        Out(s[5]-p);Body(b.data(),s[5]-p);
    }
};
} // namespace navfieldio
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5368,reinterpret_cast<void*>(SetFilePointerEx));
    SetImport(0x10c5558,reinterpret_cast<void*>(CreateFileW));
    SetImport(0x10c5514,reinterpret_cast<void*>(WriteFile));
    SetImport(0x10c5550,reinterpret_cast<void*>(ReadFile));
    SetImport(0x10c55bc,reinterpret_cast<void*>(CloseHandle));
    navwave::Setup();
    return navfieldio::Cases<navfieldio::Original>(argc,argv);
}
