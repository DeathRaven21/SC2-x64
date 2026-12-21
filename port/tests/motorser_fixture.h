#pragma once
#include "aniresource_fixture.h"
#include "float_fixture.h"

namespace motorser {
using anires::U;
using anires::Check;

struct Data {
    U i;
    float heading,angle,speed;
    bool uprooted;
    explicit Data(U index) : i(index) {
        floats::Random rng{i+0x783660};
        heading=rng.Value();angle=rng.Value();speed=rng.Finite();
        uprooted=i%3==0;
    }
    bool Fall() const { return i%2==0; }
    bool HasOwned() const { return i%11!=0; }
};
constexpr const char* init=R"(
collectgarbage('stop')
current={}
function build(i)
    current[1]=i
    current[2]={current}
end
function check(i)
    assert(current[1]==i and current[2][1]==current)
    assert(current._c_object==__serialize_object_for_name.holder)
end
)";
constexpr const char* name=R"(
__serialize_name_for_object={[current._c_object]='holder'}
__serialize_object_for_name={holder=current._c_object}
)";
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])) : 512;
    Driver::Setup();
    {
        Driver input,output;
        auto* f=std::tmpfile();
        Check(f);
        for (U i=0;i<count;++i) {
            anires::sequence=i;
            Data d(i);
            input.Run("build("+std::to_string(i)+")");
            std::rewind(f);
            input.Save(f,d);
            long n=std::ftell(f);
            Check(n>0 && n<1024);
            std::rewind(f);
            for (long j=0;j<n;++j) std::printf("%02x",std::fgetc(f));
            std::putchar('\n');
            std::rewind(f);
            output.Load(f,d);
            Check(std::ftell(f)==n);
            output.Run("check("+std::to_string(i)+")");
        }
        std::fclose(f);
    }
    Driver::Finish();
    return 0;
}
} // namespace motorser
