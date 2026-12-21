#include "boxcontact_fixture.h"
#include "../src/moho/BoxContact.h"

namespace contact {
using namespace Moho::draw;
void Test(const Box3f& a,const Box3f& b,Vector3 d) {
    Print(Project(a,d));
    Print(SupportOpposite(a,d));
    float depth=-999;
    Print(unsigned(Separated(a,b,d,depth)));
    Print(depth);
    BoxContact c{{1,-2,3},{-4,5,-6},{7,-8,9},-10};
    Print(unsigned(Contact(a,b,c)));
    Print(c);
}
} // namespace contact

int main(int argc,char** argv) {
    return contact::Run<Moho::draw::Box3f>(argc,argv,contact::Test);
}
