#include "../src/moho/CostumeBlueprint.h"
#include "blueprint_vector.h"

namespace abilityvec {
using namespace Moho;
static void SetText(std::string& text,U code,U index,bool fill) {
    if (fill) text=Label(code,index);
    Check(text==Label(code,index));
}
static void Sample(REntityCostumeOrnamentBlueprint& value,U code,bool fill) {
    SetText(value.mBoneName,code,0,fill);
    SetText(value.mOrnamentMesh,code,1,fill);
    float* fields[]{&value.mScale,&value.mOffset.x,&value.mOffset.y,&value.mOffset.z,
                    &value.mYaw,&value.mPitch,&value.mRoll};
    for (U i=0;i<7;++i) {
        if (fill) *fields[i]=float(code+i)*.25f;
        Check(*fields[i]==float(code+i)*.25f);
    }
}
static void Sample(REntityCostumeSetEntryBlueprint& value,U code,bool fill) {
    SetText(value.mCostumeName,code,0,fill);
    for (auto* v:{&value.mRequiredUnitCategories,&value.mDisallowedUnitCategories,&value.mBuffs}) {
        ++code;
        if (fill) v->resize(code%4);
        Check(v->size()==code%4);
        for (U j=0;j<code%4;++j) SetText((*v)[j],code,j,fill);
    }
}
}
int main(int argc,char** argv) {
    using namespace abilityvec;
    U n=argc>1 ? unsigned(std::atoi(argv[1])) : 256;
    COSTUME_RegisterReflection();
    Cases<Driver<REntityCostumeOrnamentBlueprint,Sample>,2>(n,"costumevec64.tmp",0);
    Cases<Driver<REntityCostumeSetEntryBlueprint,Sample>,2>(n,"costumevec64.tmp",1);
}
