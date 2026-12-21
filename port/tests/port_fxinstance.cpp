#include "fxinstance_native.h"

namespace fxinstance {
struct Item : CEffectImpl {
    void Update() override {}
};
struct Native : Script {
    RType* type;
    Native() {
        EFFECT_RegisterInstanceArchive();
        EFFECT_RegisterInstanceArchive();
        SER_RunHelpers();
        type=bptest::Describe<IEffect>();
        Check(type->mSerLoad && type->mSerSave);
    }
    template<class A> void Transfer(A& a,U i) {
        constexpr bool read=std::is_same_v<A,BinaryReadArchive>;
        Kore::LuaArchive session(a,L);
        Bind(a);
        IEffectManager* target=i%3 ? &manager:nullptr;
        U army=i*0x9e3779b9u-1;
        DListNode ring;
        {
            Item effect;
            Check(!effect.mOwner && effect.mArmy==-1 && effect.mNext==&effect);
            bptest::CheckObject(&effect,type);
            if (i%5) Attach(effect,read?0:i);
            effect.mOwner=read ? (target?nullptr:&manager):target;
            effect.mArmy=int(read?~army:army);
            if (i%2) effect.MoveToTailOf(&ring);
            if (!(i%6)) archive_fields::Field(a,static_cast<IEffect&>(effect));
            else if constexpr (read) type->mSerLoad(&a,&effect,0,nullptr);
            else type->mSerSave(&a,&effect,0,nullptr);
            IEffectManager* aux=read ? (target?nullptr:&manager):target;
            archive_fields::TransferUnowned(a,aux);
            if (read) CheckTable(effect,i,i%5!=0);
            Check(aux==target && effect.mOwner==target && U(effect.mArmy)==army);
            if (target) Check(&effect.Owner()==&manager);
            else {
                bool blocked=false;
                try { effect.Owner(); }
                catch (const std::logic_error&) { blocked=true; }
                Check(blocked);
            }
            Check(effect.mNext==(i%2?&ring:&effect));
        }
        Check(ring.mNext==&ring && !lua_gettop(L));
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,i);
            Check(!a.mResets);
        }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,i);
        }
    }
};
} // namespace fxinstance
int main(int argc,char** argv) {
    return anires::Run<fxinstance::Native>(argc>1?std::atoi(argv[1]):512,"fxinstance64.tmp");
}
