#include "orig32.h"
#include "../fxsample_fixture.h"

namespace fxsample {
struct Original {
    U vt[23]{},actor[2][0x2d0/4]{},managerTable[16]{},manager[2]{P(managerTable)};
    U item[0x254/4]{0x136dd24};
    struct History { Pose poses[25]; U index; } history;
    static inline Original* self;
    const Case* d=nullptr;
    bool destroyed=false;
    static U __thiscall Null(U) { return 0; }
    static U __thiscall Self(U address) { return address; }
    static void __thiscall Destroy(U,U object) {
        if (object!=P(self->item)) std::abort();
        self->destroyed=true;
    }
    static Pose* __thiscall Local(U address,Pose* out,int bone) {
        U who=address==P(self->actor[1]);
        Bone(who,bone);
        *out=self->d->local[who];
        return out;
    }
    Original() {
        self=this;
        managerTable[15]=P(reinterpret_cast<void*>(Destroy));
        item[0x3c/4]=P(manager);
        for (auto& a:actor) a[0]=P(vt);
        vt[22]=P(reinterpret_cast<void*>(Local));
        for (U i=0;i<4;++i) item[0x184/4+7*i]=floats::Bits(1);
    }
    template<class T> T Read(U offset) const {
        T result;
        std::memcpy(&result,item+offset/4,sizeof(T));
        return result;
    }
    void Evaluate(const Case& c) {
        d=&c;
        destroyed=false;
        vt[9]=P(reinterpret_cast<void*>(c.kind==1 ? Self:Null));
        vt[7]=P(reinterpret_cast<void*>(c.kind==2 ? Self:Null));
        vt[5]=P(reinterpret_cast<void*>(c.kind==3 ? Self:Null));
        actor[0][0x1a0/4]=U(c.kind==4)<<8;
        actor[0][0x1cc/4]=floats::Bits(c.scale);
        actor[0][0x1c8/4]=P(&history);
        history.index=c.index;
        std::memcpy(history.poses,c.past,sizeof c.past);
        for (U j=0;j<2;++j) {
            auto poses=j ? c.b:c.a;
            std::memcpy(actor[j]+0x98/4,poses,sizeof(Pose));
            std::memcpy(actor[j]+0x1ac/4,poses+1,sizeof(Pose));
        }
        item[0x14c/4]=c.attached;
        item[0x120/4]=c.kind!=5 ? P(actor[0])+4:0;
        item[0x128/4]=c.bone;
        item[0x158/4]=c.second ? P(actor[1])+4:0;
        item[0x160/4]=c.other;
        item[0x48/4]=P(c.params);
        item[0x250/4]=U(c.refresh)<<8;

        Call(0x73a860,{P(&c.dir),0,0,0,0,P(item)},{P(&c.local[0].position)});
        Print(Read<Matrix>(0xe0));
        Matrix m;
        U valid=Call(0x73aa10,{P(&m),P(item)},{floats::Bits(c.fraction),U(c.history)})&255;
        std::printf("s%u ",valid);
        Print(m);
        U result=Call(0x736920,{},{P(item)})&255;
        Pose start[]{Read<Pose>(0x184),Read<Pose>(0x1a0)};
        Pose end[]{Read<Pose>(0x1bc),Read<Pose>(0x1d8)};
        Vec offsets[]{Read<Vec>(0x1f8),Read<Vec>(0x204)};
        Output(result,destroyed,item[0x250/4]&0x100,item[0x24c/4]&255,
               start,end,Read<float>(0x1f4),offsets);
    }
};
} // namespace fxsample

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return fxsample::Run<fxsample::Original>(argc,argv);
}
