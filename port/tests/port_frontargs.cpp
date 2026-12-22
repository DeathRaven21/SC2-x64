#include "frontargs_fixture.h"
#include "../src/moho/FrontendSessionArgs.h"

namespace frontargs {
struct Native {
    Moho::FrontendSessionArgs data;
    void Assign(U i,const std::string& a,const std::string& b,const std::string& c) {
        data={a,b,c,bool(i&1),bool(i&2),bool(i&4),bool(i&8),i*7919};
    }
    void Dump() const {
        State(data.mUnknown00,data.mUnknown1C,data.mUnknown38,data.mUnknown54,data.mUnknown55,
              data.mUnknown56,data.mUnknown57,data.mUnknown58);
    }
};
} // namespace frontargs
int main(int argc,char** argv) { return frontargs::Run<frontargs::Native>(argc,argv); }