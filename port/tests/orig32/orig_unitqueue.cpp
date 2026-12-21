#include "calendar.h"
#include "../unitqueue_fixture.h"

namespace unitqueue {
static U __stdcall Millis() { return Ticks; }
static int __cdecl Ignore(void*) { return 0; }
static U& Word(U p) { return *reinterpret_cast<U*>(p); }

struct Original {
    static constexpr U Tree=0x18ed408;
    Original() {
        calendar32::fileTime=116444736000000000ULL+uint64_t(Seconds)*10000000;
        Call(0x10630c0);
        Word(Tree)=0;
    }
    ~Original() {
        Call(0x537690,{0,0,0,0,0,Tree});
        Call(0x1098fb0);
    }
    void Test(const Sample& s) {
        std::vector<std::array<U,24>> lights(s.lights.size());
        for (U i=0;i<s.lights.size();++i) {
            auto& v=s.lights[i];
            U* p=lights[i].data();
            std::memcpy(p+1,v.center,12);
            std::memcpy(p+4,v.dir,12);
            p[0x34/4]=Bits(v.radius);
            p[0x40/4]=v.enabled?256:0;
            p[0x50/4]=v.index;
            Check(Call(0x5376c0,{0,0,0,0,0,P(v.bounds)},{Tree,P(p)}));
        }

        U source[40]{},model[6][16]{},bp[6][36]{},levels[6][16]{},lod[6]{};
        float bounds[]={-2,-1,-1.5f,2,1,1.5f,4.8f};
        std::memcpy(source+0x34/4,bounds,sizeof bounds);
        for (U i=0;i<6;++i) {
            lod[i]=P(levels[i]);
            levels[i][1]=1;
            levels[i][2]=Bits(1000.f);
            levels[i][0x24/4]=P(source);
            bp[i][0x74/4]=U(s.materials[i].order);
            reinterpret_cast<unsigned char*>(bp[i])[0x7e]=s.materials[i].reflection;
            model[i][0x20/4]=P(bp[i]);
            model[i][0x30/4]=P(lod+i);
            model[i][0x34/4]=P(lod+i+1);
        }
        auto n=U(s.models.size());
        std::vector<std::array<U,128>> objects(n);
        std::vector<U> refs(n+1);
        for (U i=0;i<n;++i) {
            auto& v=s.models[i];
            U* p=objects[i].data();
            p[0]=i;
            p[0x20/4]=P(model[v.lod]);
            p[0x28/4]=v.first;
            p[0x2c/4]=v.second;
            for (U j=0;j<3;++j) p[0x38/4+j]=Bits(v.scale);
            std::memcpy(p+0x64/4,v.root,28);
            std::memcpy(p+0x80/4,v.root,28);
            p[0xbc/4]=U(v.set);
            p[0xc4/4]=~0u;
            p[0xc8/4]=v.animated?0x01000100:0x100;
            refs[i]=P(p);
        }
        std::vector<U> entries(10*(n+1)),groups(2*(n+1));
        U manager[128]{},list[]{P(refs.data()),P(refs.data()+n)};
        U* m=manager+4*s.pass;
        m[0xa0/4]=m[0xa4/4]=P(entries.data());
        m[0xa8/4]=P(entries.data()+10*n);
        m[0xd0/4]=m[0xd4/4]=P(groups.data());
        m[0xd8/4]=P(groups.data()+2*n);
        Word(0x18ca55c)=Bits(1);
        Word(0x18ca560)=trial;
        Word(0x152695c)=~0u;
        float plane[]={0,0,0,20};
        Call(0x9e1d60,{0,P(list)},{P(manager),P(plane),s.pass,Bits(s.water)});
        auto count=manager[0x90/4+s.pass];
        Check(count<=n && m[0xa4/4]==P(entries.data()+10*count));
        U passed=0;
        for (U g=m[0xd0/4];g!=m[0xd4/4];g+=8) {
            U* p=reinterpret_cast<U*>(Word(g));
            U size=(Word(g+4)-Word(g))/40;
            Check(size && size<=n && p==entries.data()+10*passed);
            auto level=U(std::find(lod,lod+6,p[2])-lod);
            Check(level<6);
            Group(size,level,int(p[3]),p[1]&255,p[4],int(p[5]),p[6],p[7],int(p[8]));
            for (U i=0;i<size;++i,p+=10) {
                U a=Word(p[9]+0x18),b=Word(p[9]+0x1c);
                Member(Word(p[9]),a?Word(a+0x50):0,b?Word(b+0x50):0);
            }
            passed+=size;
        }
        Check(passed==count);
        Call(0x9e8510,{},{m[0xa0/4],m[0xa4/4],0,s.pass});
        std::printf(" heap");
        for (U i=0;i<count;++i) std::printf(" %u",Word(entries[10*i+9]));
        Call(0x9e21a0,{},{P(manager),s.pass});
        Check(!manager[0x90/4+s.pass] && m[0xa0/4]==m[0xa4/4] && m[0xd0/4]==m[0xd4/4]);
        Call(0x537930,{0,0,0,0,0,Tree});
    }
};
} // namespace unitqueue

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    calendar32::Prepare();
    SetImport(0x10c55a8,reinterpret_cast<void*>(unitqueue::Millis));
    HookJump(0xefdfec,reinterpret_cast<void*>(unitqueue::Ignore));
    return unitqueue::Run<unitqueue::Original>(argc,argv);
}
