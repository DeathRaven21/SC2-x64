#include "navwave_driver.h"
#include "../navlayers_fixture.h"

namespace navlayers {
using namespace nav32;
struct Original {
    U manager[5]{},v=P(manager+3),base;
    U refs[4][3]{},owners[4]{};
    bool costs;
    explicit Original(bool c):base(c?0xb4f140:0xb4f040),costs(c) {
        for (U i=1;i<=3;++i) {
            refs[i][0]=i;refs[i][1]=100;owners[i]=P(refs[i]);
        }
        Call(base,{v});
    }
    U Size() const { return Call(base+0xc0,{0,v}); }
    void Resize(U n,U value) { Call(base+0x70,{0,0,n,0,0,v},{P(owners+value)}); }
    void Pop(U n) { Call(costs?0xb50680:0xb50570,{0,n,0,0,v}); }
    void Clear(bool owner) {
        if (costs && owner) Call(0xb4be10,{0,0,0,0,P(manager)});
        else Call(base+0x50,{0,0,0,0,v});
    }
    void Counts() {
        for (U i=1;i<=3;++i) Out(refs[i][1]-100);
    }
    void Dump() {
        U start=Call(base+0xd0,{v}),finish=Call(base+0xe0,{v});
        Out(Size());Out(start?(Read(start-4)-start)/4:0);
        for (U p=start;p!=finish;p+=4) {
            U item=Call(base+0xf0,{v,0,(p-start)/4});
            if (item!=p || (costs && Call(0xb4f240,{v,0,(p-start)/4})!=p)) std::abort();
            U i=0;
            while (i<4 && Read(item)!=owners[i]) ++i;
            Out(i);
        }
        Counts();
    }
    void Finish(bool alternate) {
        Call(alternate?(costs?0xb506a0:0xb50590):base+0x10,{v});
        Counts();
    }
};
} // namespace navlayers
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    navwave::Setup();
    return navlayers::Run<navlayers::Original>(argc,argv);
}
