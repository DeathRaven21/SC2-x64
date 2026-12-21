#include "vector_length.h"
#include "vector_unwind.h"
#include "../camqueues_fixture.h"

namespace camqueues {
template<class Record> struct Queue {
    static constexpr U stride=sizeof(Record);
    U data[4]{},self=P(data);
    explicit Queue(U n) {
        if (!n) return;
        data[1]=data[2]=Call(stride==28?0x781350:0x7900f0,{0,n});
        data[3]=data[1]+n*stride;
    }
    ~Queue() { if (data[1]) Call(0xbbc8a0,{},{data[1]}); }
    void Insert(U at,U from,const Record& value) {
        U count=(data[2]-data[1])/stride;
        U source=from<count?data[1]+stride*from:P(&value);
        U result=0;
        Check(Call(stride==28?0x781a80:0x790730,{0,0,0,0,0,self},
                   {P(&result),data[1]+at*stride,source})==P(&result));
        Check(result==data[1]+at*stride && data[2]==data[1]+(count+1)*stride);
        if constexpr (stride==12) {
            floats::Print(Call(0x790020,{P(&result),0,P(data+1)}));
            floats::Print(Call(0x790020,{P(&result),0,P(data+2)}));
        }
    }
    void Print() const {
        for (U p=data[1];p<data[2];p+=stride) {
            Record item;
            std::memcpy(&item,reinterpret_cast<void*>(p),stride);
            floats::Print(item);
        }
    }
};
struct Original {
    using Shakes=Queue<Shake>;
    using Follows=Queue<Follow>;
    static void Errors() {
        vector32::Cleanup(0x7817a0,{0x781955,0x781961});
        vector32::Cleanup(0x790470,{0x7905f7,0x790603});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        for (U helper:{0x7812c0,0x790060}) {
            vector32::captured=false;
            Call(helper);
            Check(vector32::captured);
        }
    }
};
} // namespace camqueues
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return camqueues::Cases<camqueues::Original>(argc,argv);
}
