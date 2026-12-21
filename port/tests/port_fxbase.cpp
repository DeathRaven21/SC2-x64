#include "fxbase_native.h"

namespace fxbase {
struct Item : CEffectImpl {
    void Update() override {}
};
struct Native : Scene {
    RType* type;
    Native() {
        Unit::RegisterReflection();
        EFFECT_RegisterBaseArchive();
        EFFECT_RegisterBaseArchive();
        SER_RunHelpers();
        type=bptest::Describe<CEffectImpl>();
        Check(type->mSerLoad && type->mSerSave);
    }
    template<class A> void Transfer(A& a,Record d) {
        constexpr bool read=std::is_same_v<A,BinaryReadArchive>;
        Kore::LuaArchive session(a,L);
        Begin(a);
        Item effect;
        bptest::CheckObject(&effect,RTYPE_Of<IEffect>());
        Check(!effect.mParameters.size() && effect.mTextures.empty());
        Check(!effect.mSource.mParent.Get() && effect.mSource.mParentBone==-1 && effect.mSource.mBone==-1);
        for (U i=0;i<4;++i) for (U j=0;j<4;++j) Check(effect.mMatrix.row[i][j]==float(i==j));
        if (d.Scripted()) Attach(effect,read?0:d.i);
        if (read && d.i%4) SetBase(effect,{d.i+13});
        if (!read) SetBase(effect,d);
        if (d.i%5==0) archive_fields::Field(a,static_cast<CEffectImpl&>(effect));
        else if constexpr (read) type->mSerLoad(&a,&effect,0,nullptr);
        else type->mSerSave(&a,&effect,0,nullptr);
        archive_fields::Field(a,static_cast<IEffect&>(effect));
        archive_fields::Field(a,effect.mMatrix);
        if (read) CheckBase(effect,d);
        Check(!lua_gettop(L));
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,{i});
            Check(!a.mResets);
        }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,{i});
        }
    }
};
} // namespace fxbase
int main(int argc,char** argv) {
    return anires::Run<fxbase::Native>(argc>1?std::atoi(argv[1]):512,"fxbase64.tmp");
}
