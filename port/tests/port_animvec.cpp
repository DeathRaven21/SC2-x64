#include "anim_native.h"
#include "blueprint_vector.h"

namespace abilityvec {
using namespace Moho;
static RRawAnimBlueprint* raw;

static void Sample(RAnimEventBlueprint& item,U code,bool fill) {
    auto& args=item.mArgs;
    auto* owner=code&1 ? &raw->mEvents : nullptr;
    if (fill) {
        item.mTrigger=EAnimEventTriggerType(code%4);
        item.mDirection=EAnimEventDirection(code%3);
        item.mType=EAnimEventCommandType(code%5);
        item.mTime=code+0.25f;
        item.mOwner=owner;
        args.mStringArg1=Label(code,0);
        args.mStringArg2=Label(code,1);
        args.mIntArg1=int(code);
        args.mIntArg2=~int(code);
        args.mVectorArg1={float(code),-float(code),1.25f};
    }
    Check(item.mTrigger==int(code%4) && item.mDirection==int(code%3) && item.mType==int(code%5));
    Check(item.mTime==code+0.25f && item.mOwner==owner);
    Check(args.mStringArg1==Label(code,0) && args.mStringArg2==Label(code,1));
    Check(args.mIntArg1==int(code) && args.mIntArg2==~int(code));
    Check(args.mVectorArg1.x==float(code) && args.mVectorArg1.y==-float(code) && args.mVectorArg1.z==1.25f);
}

static void Sample(RAnimPackEntry& item,U code,bool fill) {
    auto* target=code&1 ? raw : nullptr;
    if (fill) {
        item.mRawAnimName=Label(code,0);
        item.mLikelihood=int(code);
        item.mRawAnim=target;
    }
    Check(item.mRawAnimName==Label(code,0) && item.mLikelihood==int(code) && item.mRawAnim==target);
}

static void EventPointers() {
    RAnimEventBlueprint sample[15];
    for (unsigned pass=0;pass<2;++pass) {
        auto* collection=new RAnimEventsBlueprint;
        auto& v=collection->mOnStart;
        if (pass) v.reserve(16);
        for (unsigned i=0;i<14;++i) v.push_back(&sample[i]);
        Check(v.size()==14 && v.capacity()>=14);
        Check(*v.insert(v.begin()+3,&sample[14])==&sample[14]);
        Check(*v.erase(v.begin()+4,v.begin()+8)==&sample[7]);
        for (auto* p:v) std::printf("%u ",unsigned(p-sample));
        std::puts("");
        v.clear();
        Check(v.empty());
        delete collection;
    }
}
} // namespace abilityvec

int main(int argc,char** argv) {
    using namespace abilityvec;
    U n=argc>1 ? unsigned(std::atoi(argv[1])) : 384;
    ANIM_RegisterReflection();
    animtest::Spec rules;
    RRawAnimBlueprint base("sample",&rules);
    raw=&base;
    EventPointers();
    Cases<Driver<RAnimEventBlueprint,Sample>,2>(n,"animvec64.tmp",0);
    Cases<Driver<RAnimPackEntry,Sample>,2>(n,"animvec64.tmp",1);
}
