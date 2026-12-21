#include "../src/moho/ArmyConstantData.h"
#include "../src/moho/IntelReflect.h"
#include "../src/moho/HeightMap.h"
#include "gpg/RSharedPointerType.h"
#include "blueprint_types.h"
#include "armyconstant_fixture.h"

namespace armyconstant {
using namespace Moho;
using namespace gpg;

struct Native {
    HeightMap heights{32,32};
    STIMap map{heights};
    static void Init() {
        ARMY_RegisterConstants();
        SER_RunHelpers();
        auto* cmd=static_cast<REnumType*>(bptest::Describe<EArmyCommandType>());
        bptest::Describe<SSTIArmyConstantData>();
        Check(!cmd->mPrefix);
        for (auto& v:cmd->mEnums) std::printf("%u=%s\n",unsigned(v.mValue),v.mName);
    }
    static void Finish() {}
    void Save(FILE* f,const Sample& s) {
        // 0x5fe680 is an independent STL count helper for 0x88-byte records.
        std::vector<std::array<unsigned char,0x88>> slots(s.trial);
        std::printf("%u ",unsigned(slots.size()));
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        w.PreRegisterOwned(REF_MakeDynamic(&map));
        SSTIArmyConstantData data;
        data.mIndex=s.index;
        data.mArmyName=s.name;
        data.mPlayerName=s.label;
        data.mCivilian=s.flag;
        std::shared_ptr<CIntelGrid> grids[4];
        for (U i=1;i<4;++i) grids[i]=std::make_shared<CIntelGrid>(map,1<<(i-1));
        for (U k=0;k<8;++k) data.mGrids[k]=grids[s.indices[k]];
        EArmyCommandType command=EArmyCommandType(s.command);
        w.Write(RTYPE_Of<EArmyCommandType>(),&command,nullptr);
        w.Write(RTYPE_Of<SSTIArmyConstantData>(),&data,nullptr);
        for (U k=0;k<2;++k) SER_WriteShared(w,data.mGrids[k]);
    }
    void Load(FILE* f,const Sample& s) {
        EArmyCommandType command=EArmyCommandType(~s.command);
        SSTIArmyConstantData data;
        data.mArmyName="previous";
        data.mPlayerName="previous second field";
        std::shared_ptr<CIntelGrid> extra[2];
        {
            BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            r.PreRegister(REF_MakeDynamic(&map));
            r.Read(RTYPE_Of<EArmyCommandType>(),&command,nullptr);
            r.Read(RTYPE_Of<SSTIArmyConstantData>(),&data,nullptr);
            for (auto& g:extra) SER_ReadShared(r,g);
        }
        Check(U(command)==s.command && data.mIndex==s.index && data.mCivilian==s.flag);
        Check(data.mArmyName==s.name && data.mPlayerName==s.label);
        for (U k=0;k<8;++k) {
            auto& g=data.mGrids[k];
            Check(bool(g)==bool(s.indices[k]));
            if (!g) continue;
            Check(&g->Map()==&map && g->Step()==1<<(s.indices[k]-1));
            long count=0;
            for (U j=0;j<8;++j) {
                Check((g==data.mGrids[j])==(s.indices[k]==s.indices[j]));
                if (g==data.mGrids[j]) count+=1+(j<2);
            }
            Check(g.use_count()==count);
        }
        for (U k=0;k<2;++k) Check(extra[k]==data.mGrids[k]);
    }
};
} // namespace armyconstant
int main(int argc,char** argv) {
    return armyconstant::Cases<armyconstant::Native>(argc>1?std::atoi(argv[1]):256,"armyconstant64.tmp");
}
