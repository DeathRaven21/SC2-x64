#include "bvser.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../beamcleanup_fixture.h"

namespace beamcleanup {
using namespace bvser32;
struct Original {
    U entities[3][2]{},sentinels[3][2]{},hits[4]{};
    void Fill(Plan plan) {
        U count=plan.Count(),bytes=count*0x58;
        if (plan.Capacity()) {
            U start=Call(0x75b580,{0,plan.Capacity()});
            hits[1]=start;hits[2]=start+bytes;hits[3]=start+plan.Capacity()*0x58;
            std::memset(reinterpret_cast<void*>(start),0,bytes);
        }
        for (U j=0;j<count;++j) {
            U p=hits[1]+j*0x58;
            Word(p)=j%7;
            Word(p+4)=j%3;
            Word(p+0x1c)=j-1;
            Word(p+0x20)=j%2;
            for (U k=0;k<14;++k) {
                float value=plan.Sample(j,k);
                std::memcpy(reinterpret_cast<void*>(p+(k<3?0x10:0x20)+4*k),&value,4);
            }
            for (U k=0;k<2;++k)
                if (U id=plan.Target(j,k)) Call(0x664000,{p+(k?0x24:8),P(entities[id-1])});
        }
        for (U j=0;j<3;++j) Call(0x664000,{P(sentinels[j]),P(entities[j])});
    }
    void Insert(U pos,U src) {
        U out=0;
        Check(Call(0x7e72d0,{0,0,0,0,0,P(hits)},
            {P(&out),hits[1]+pos*0x58,hits[1]+src*0x58})==P(&out));
        Check(out==hits[1]+pos*0x58);
    }
    void Trace() {
        std::printf(" C%u",(hits[3]-hits[1])/0x58);
        for (U p=hits[1];p!=hits[2];p+=0x58) {
            std::printf(" %u/%u/%d/%u ",Word(p),Word(p+4),int(Word(p+0x1c)),Word(p+0x20)&255);
            for (U k=0;k<14;++k) std::printf("%08x",Word(p+(k<3?0x10:0x20)+4*k));
        }
        for (U j=0;j<3;++j) {
            U n=0;
            for (U v=entities[j][1];v;v=Word(v+4)) {
                Check(Word(v)==P(entities[j])+4 && n<80);
                if (v==P(sentinels[j])) std::printf(" S");
                else {
                    Check(v>=hits[1] && v<hits[2]);
                    U delta=v-hits[1];
                    Check(delta%0x58==8 || delta%0x58==0x24);
                    std::printf(" %c%u",delta%0x58==8?'t':'e',delta/0x58);
                }
                ++n;
            }
            std::printf(" %u",n);
        }
    }
    void Drop(Plan plan) {
        if (plan.i%3==0) Call(0x75aa10,{0,0,0,0,P(hits)});
        else {
            if (plan.i%3==1) Call(0x75bfb0,{hits[1],0,0,0,0,hits[2]});
            else for (U p=hits[1];p!=hits[2];p+=0x58) Call(0x75c410,{0,0,p});
            hits[2]=hits[1];
            Call(0x75aa10,{0,0,0,0,P(hits)});
        }
        Check(!hits[1] && !hits[2] && !hits[3]);
    }
};
static void Errors() {
    // The original module has an MSVC catch by reference. Its handler
    // queries what() and resumes the weak-link cleanup in CallEntityMethod.
    U thunk=Word(0x75b026),info=Word(thunk+1),block=Word(info+16),entry=Word(block+16);
    Check(Word(info)==0x19930522 && Word(info+12)==1 && Word(block+12)==1);
    Check(Word(entry)==8 && !std::strcmp(reinterpret_cast<const char*>(Word(entry+4)+8),".?AVruntime_error@std@@"));
    Check(Word(entry+12)==0x75b264 && Word(0x75b26f)==0x75b22c);
    vector32::CheckLengthError(0x75af50);
    vector32::Cleanup(0x7e7cb0,{0x7e7e5c,0x7e7f27});
}
} // namespace beamcleanup
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    int rc=beamcleanup::Run<beamcleanup::Original>(argc,argv);
    beamcleanup::Errors();
    return rc;
}
