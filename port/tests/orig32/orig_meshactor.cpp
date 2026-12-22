#include "scm_factory.h"
#include "spatialtree.h"
#include "../meshactor_fixture.h"

namespace meshactor {
using scm32::Word;
static scm32::Registry* registry;
static scm32::Resource models[5];
static U probes,loads;
static bool missing;
extern "C" __attribute__((used)) U __cdecl LookupLevel(U out,const char* name,U watcher,U type) {
    Check(type==registry->mesh);
    if (watcher) ++loads;
    else ++probes;
    auto& source=models[missing?4:Index(name)];
    Word(out)=source.mesh;
    Word(out+4)=P(source.handle.control);
    if (source.mesh) ++source.handle.control->strong;
    return out;
}
static __attribute__((naked)) void Asset() {
    asm volatile("pushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl %esi\n\t"
                 "call _LookupLevel\n\taddl $16,%esp\n\tret");
}
static U __thiscall Device(void*) { static U caps[16]{}; return P(caps); }
struct Original {
    U bp[64]{},levels[4][14]{};
    static inline U* manager=reinterpret_cast<U*>(0x19349e8);
    static void Storage() {
        U db[37]{};
        Check(Call(0x9e4180,{0,0,0,0,P(db)})==P(db));
        Call(0x9e4190,{P(db)});
        U head[2]{};
        Call(0x9e4150,{P(head)});
        Check(head[0]==P(head) && head[1]==P(head));
        U list[4]{};
        for (U i=1;i<=12;++i) Call(0x9e40d0,{P(&i),0,0,0,P(list)});
        Check(list[2]==list[1]+48 && Word(list[2]-4)==12);
        Call(0x9e4110,{},{P(list)});
        Check(list[1] && list[1]==list[2]);
        Call(0x9e4040,{0,0,0,0,P(list)});
        Check(!list[1] && !list[2] && !list[3]);
        U watcher[6]{};
        watcher[3]=P(watcher+4);
        watcher[4]=P(watcher+6);
        watcher[0]=Call(0xefa0e2,{},{16});
        watcher[1]=watcher[2]=watcher[0]+16;
        Call(0x9ebe90,{0,0,0,0,P(watcher)});
        Check(watcher[0]==watcher[3] && watcher[1]==watcher[3] && watcher[2]==watcher[4]);
        watcher[1]+=4;
        Call(0x9ebe90,{0,0,0,0,P(watcher)});
        Check(watcher[1]==watcher[3]);
    }
    static void Setup() {
        registry=new scm32::Registry;
        Storage();
        HookJump(0x4d86c0,reinterpret_cast<void*>(Asset));
        static U table[32]{},device=P(table);
        table[0x38/4]=table[2]=P(reinterpret_cast<void*>(Device));
        Word(0x1937314)=1;
        Word(0x18f9760)=P(table);
        Word(0x18f3238)=P(&device);
        Word(0x193560c)=1;
        Call(0x9e13f0);
        Call(0x1097ec0);
        Call(0x1098220);
        Call(0x106af80);
        Call(0x106af60);
        U* db=manager+0xfc/4;
        Call(0x532bf0,{0,128,0,0,P(db)},{128});
        for (U p=db[1];p!=db[2];p+=4)
            if (Word(p)) tree::Original::InitMasks(tree::Ptr(Word(p)));
    }
    static void Finish() {
        Call(0x10baa30);
        delete registry;
    }
    static U Create(U* blueprint,U i) {
        Request r(i);
        return Call(0x9e1740,{},{P(manager),r.tick,r.color,r.secondary,
                    P(blueprint),P(r.scale),U(r.animated),0,0});
    }
    void Test(const Sample& sample) {
        probes=loads=0;
        Word(0x1526944)=Bits(sample.dissolve);
        Check(!Create(nullptr,0) && !Create(bp,0) && !probes);
        bp[0x7c/4]=U(sample.castShadow)<<8;
        bp[0x64/4]=P(levels);
        bp[0x68/4]=bp[0x6c/4]=P(levels+sample.levels);
        for (U i=0;i<sample.levels;++i) {
            GenerateModel(i);
            Check(models[i].Load(Paths[i]));
            U size=U(std::strlen(Paths[i]));
            if (size<16) std::memcpy(levels[i]+1,Paths[i],size+1);
            else levels[i][1]=P(Paths[i]);
            levels[i][5]=size;
            levels[i][6]=std::max(15u,size);
            levels[i][7]=Bits(sample.Cutoff(i));
        }
        missing=true;
        Check(!Create(bp,0));
        missing=false;
        U actors[5]{},head=P(manager+0x80/4);
        for (U i=0;i<5;++i) {
            U p=actors[i]=Create(bp,i);
            Check(p && Word(p+0x10)==P(manager+0xfc/4));
            U node=Word(p+0x14),pose=Word(p+0xe0);
            Check(node && Word(node+0x20)==0x800 && Word(node+0x2c)==p);
            U uv=Word(p+0x1a8),flags=Word(p+0xc8);
            Check(Word(p+0x1ac)==uv+28 && (Word(p+0x30)&0x100));
            bool animated=(flags>>24)!=0;
            Check(Word(pose)==(animated?models[0].mesh:0));
            U size=animated?Call(0x9df950,{0,0,Word(p+0x20)}):1;
            U matrices=Word(p+0x16c);
            for (U j=0;j<size*12;++j) Check(!Word(matrices+4*j));
            Trace(Word(p+0x34),Word(p+0x28),Word(p+0x2c),reinterpret_cast<void*>(p+0x38),
                  Word(p+0x30)&1,animated,(flags>>16)&1,Word(pose+0x80),Word(pose+0x28),
                  Word(node+0x28),reinterpret_cast<void*>(uv));
            std::printf("%u/%u ",manager[3],Word(Word(p+0x24)+4));
        }
        missing=true;
        Check(!Create(bp,0));
        Check(Word(head)!=head);
        std::printf(" %u/%u/%u",probes,loads,models[0].handle.control->strong);
        for (U i:{2u,1u,3u,0u,4u}) {
            if (i==0) Call(0x9e05e0,{actors[i]+0x10});
            if (i==1) Call(0x9e0610,{actors[i]});
            if (i==2) Check(Call(0x9e0630,{actors[i]+0x10})==actors[i]+0x10);
            if (i<3) {
                Check(!Word(actors[i]+0x10));
                Call(0x9e4160,{actors[i]+8});
                Check(Word(actors[i]+8)==actors[i]+8 && Word(actors[i]+12)==actors[i]+8);
            }
            Call(0x9e1c30,{0,actors[i]});
            std::printf(" %u",manager[3]);
        }
        Check(Word(head)==head);
        for (U i=0;i<sample.levels;++i) {
            Check(models[i].handle.control->strong==1);
            models[i].Drop();
        }
    }
};
} // namespace meshactor

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return meshactor::Run<meshactor::Original>(argc,argv);
}
