#include "anipose.h"
#include "animcontrol.h"
#include <optional>
#include "../usermesh_levels.h"

namespace usermesh {
using pose32::Word;
using pose32::Pose;

// A single opaque-pass render entry. The sort vectors are backed by local
// storage. Palette upload ends in an inert stream with the original formatter.
struct Stream {
    U slots[4]{},*vtable=slots;
    U bytes[128]{};
    static void* __thiscall Lock(U** p,U offset,U n,U flags) {
        Check(!offset && n<=512 && flags==1);
        return p+1;
    }
    static void __thiscall Unlock(void*) {}
    Stream() {
        slots[2]=P(reinterpret_cast<void*>(Lock));
        slots[3]=P(reinterpret_cast<void*>(Unlock));
    }
};
static U deviceTable[3],*device=deviceTable;
static U* __thiscall Context(U** p) {
    Check(p==&device);
    static U context[6]{};
    context[1]=1;
    context[4]=256;
    return context;
}

struct Names {
    U data[4]{};
    explicit Names(U mesh) { Call(0x5d84c0,{},{mesh,P(data)}); }
    ~Names() { Call(0xbbc8a0,{},{data[1]}); }
    U Lookup(const Names& from,U index) const {
        Check(index<(from.data[2]-from.data[1])/4);
        const char* name=reinterpret_cast<const char*>(Word(from.data[1]+4*index));
        stats32::Text key{};
        key.capacity=15;
        key.size=U(std::strlen(name));
        if (key.size<16) std::memcpy(key.small,name,key.size+1);
        else {
            // The original lookup only reads the string. Keep the SCM
            // name table alive for the whole comparison.
            key.capacity=key.size;
            key.heap=const_cast<char*>(name);
        }
        U found=0;
        Check(Call(0x9ee330,{0,0,0,0,0,P(&key)},{P(&found),data[1],data[2]})==P(&found));
        return found==data[2] ? 0 : (found-data[1])/4;
    }
};
struct Original {
    static void Setup() {
        scm32::Prepare();
        // The clip sampler uses the global identity quaternion.
        Call(0x1098220);
        Call(0x106af80);
        Call(0x106af60);
        deviceTable[2]=P(reinterpret_cast<void*>(Context));
        Word(0x18f3238)=P(&device);
        Call(0xba90c0);
        Call(0xba92a0);
        Call(0xbb7510);
        *reinterpret_cast<unsigned char*>(0x151ffa5)=1;
        Word(0x193560c)=1;
        Check(Word(0x1526944)==Bits(20.f) && Word(0x1526948)==Bits(.2f));
    }
    static void Finish() {
        if (!clips.empty()) anim32::Finish();
        Word(0x18f3238)=0;
        Call(0x10ba4a0);
    }
    static void Palette(U* scene,U* item,U primary,scm32::Resource& selected) {
        U source=selected.mesh;
        U batch[64]{},staging[128]{};
        auto begin=reinterpret_cast<U*>(Word(source+0xa0));
        auto end=reinterpret_cast<U*>(Word(source+0xa4));
        std::vector<U> indices(begin,end);
        if (primary!=source) {
            Names first(primary),alternate(source);
            for (auto& i:indices) i=first.Lookup(alternate,i);
        }
        U count=U(indices.size());
        Check(count>0 && count<128);
        alignas(16) std::array<U,12*128> cache{},packed{};
        std::fill_n(cache.begin(),12*count,~0u);
        Stream stream;
        scene[0x16c/4]=P(cache.data());
        batch[0xc/4]=count;
        batch[0x1c/4]=1;
        batch[0x30/4]=P(indices.data());
        auto* control=selected.handle.control;
        const auto before=control->strong;
        batch[0x44/4]=source;
        batch[0x48/4]=P(control);
        batch[0x54/4]=P(&stream.vtable);
        batch[0x94/4]=P(staging);
        batch[0x9c/4]=P(packed.data());
        auto upload=[&] {
            batch[0x28/4]=batch[0xa0/4]=0;
            Check(Call(0x9ed870,{},{P(batch),P(item),P(item+10),1,0})==1);
            Check(cache==packed && !(Call(0x9ebf90,{P(scene)})&255));
            Check(scene[0x174/4]==source && control->strong==before+1);
        };
        Check(Call(0x9ebf80,{P(scene)})==P(cache.data()));
        upload();
        Words(packed.data(),48*count);
        U ref[2]{};
        Check(Call(0x9ebfb0,{P(ref),P(scene)})==P(ref));
        Check(ref[0]==source && ref[1]==P(control) && control->strong==before+2);
        Call(0x9ebfe0,{0,P(scene)},{ref[0],ref[1]});
        Check(control->strong==before+1);
        scene[0x170/4]=1;
        Check(Call(0x9ebf90,{P(scene)})&255);
        Call(0x9ebfa0,{P(scene)});
        auto first=cache[0];
        cache[0]^=0x12345;
        upload();
        Check(cache[0]==(first^0x12345));
        Call(0x9ebfe0,{0,P(scene)},{0,0});
        Check(control->strong==before);
        upload();
        Check(cache[0]==first);
        Call(0x9ebfe0,{0,P(scene)},{0,0});
        Check(control->strong==before);
    }
    static void Render(const Sample& s,scm32::Resource* resources) {
        U manager[128]{},entry[10]{},group[2]{},scene[128]{};
        U model[16]{},bp[40]{},lod[3][16]{},levels[3]{};
        const U primary=resources[0].mesh;
        std::optional<anim32::Clip> clip;
        Pose a(resources[0],s.scale),b(a),out(a);
        if (auto* bytes=ActiveClip()) {
            scatest::file=*bytes;
            clip.emplace(ClipPath());
            U info[]{clip->p,0,7,1,Bits(1),0};
            U animations[]{0,P(info),P(info+6),P(info+6)};
            Call(0x5ef150,{0,0,0,0,out.p},{P(animations)});
        }
        for (U side=0;side<2;++side) {
            if (ActiveClip()) continue;
            auto p=side ? b.p:a.p;
            for (U i=0;i<pose32::Count(p);++i) {
                auto bone=pose32::Bone(p,i);
                Word(bone+0x60)=s.Offset(i,side,reinterpret_cast<float*>(bone+0x38));
            }
        }
        Call(0x5ef750,{},{out.p,a.p,b.p});
        for (U i=0;i<3;++i) {
            lod[i][1]=i==2;
            lod[i][2]=Bits(s.cutoff[i]);
            lod[i][0x24/4]=resources[i].mesh;
            lod[i][0x28/4]=P(resources[i].handle.control);
            levels[i]=P(lod[i]);
        }
        reinterpret_cast<char*>(bp)[0x81]=s.immune;
        U first[2]{~0u,~0u};
        Check(Call(0x9df7c0,{},{P(model),P(first)})==P(first));
        Check(!first[0] && !first[1]);
        model[0x20/4]=P(bp);
        model[0x30/4]=P(levels);
        model[0x34/4]=P(levels+3);
        auto* control=resources[0].handle.control;
        auto strong=control->strong;
        Check(Call(0x9df7c0,{},{P(model),P(first)})==P(first));
        Check(first[0]==primary && first[1]==P(control) && control->strong==strong+1);
        Call(0x5d9c40,{P(first)});
        Check(control->strong==strong);
        scene[0x20/4]=P(model);
        for (U i=0;i<3;++i) scene[0x38/4+i]=Bits(s.scale);
        std::memcpy(scene+0x64/4,s.start,28);
        std::memcpy(scene+0x80/4,s.end,28);
        scene[0x9c/4]=s.hidden;
        scene[0xbc/4]=s.set;
        scene[0xc4/4]=~0u;
        scene[0xc8/4]=0x01000100;
        scene[0xd0/4]=a.p;
        scene[0xd8/4]=b.p;
        scene[0xe0/4]=out.p;
        Word(0x18ca558)=U(s.reduce);
        Word(0x18ca55c)=Bits(s.fraction);
        Word(0x18ca560)=s.tick;
        Word(0x152695c)=U(s.force);
        manager[0xb0/4]=manager[0xb4/4]=P(entry);
        manager[0xb8/4]=P(entry+10);
        manager[0xe0/4]=manager[0xe4/4]=P(group);
        manager[0xe8/4]=P(group+2);
        U obj=P(scene),list[]{P(&obj),P(&obj)+4};
        Call(0x9e1d60,{0,P(list)},{P(manager),P(s.plane),1,Bits(0.f)});
        if (!manager[0x94/4]) {
            std::printf("reject");
            return;
        }
        Check(manager[0x94/4]==1 && manager[0xb4/4]==P(entry+10));
        Check(entry[5]==s.set && entry[9]==P(scene));
        int index=int(std::find(levels,levels+3,entry[2])-levels);
        Check(index<3);
        std::printf("%d ",index);
        Words(scene+0xa0/4,28);
        auto source=resources[index].mesh;
        if (Word(source+0x60)>5)
            Words(reinterpret_cast<void*>(Word(source+0x94)),Word(source+0x64)*20);
        else {
            U geometry[]={0,Word(source+0x58)/3,0,0,Word(source+0x5c)};
            Words(geometry,20);
        }
        Palette(scene,entry,primary,resources[index]);
    }
    static void Test(const Sample& s) {
        scm32::Resource files[3];
        for (U i=0;i<3;++i) {
            LoadLevel(s,i);
            Check(files[i].Load(s.paths[i]));
        }
        U context[0x478/4]{};
        context[0x474/4]=s.tick;
        Word(0x18ca63c)=P(context);
        Render(s,files);
        Word(0x18ca63c)=0;
        for (auto& f:files) f.Drop();
    }
};
} // namespace usermesh

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return usermesh::RunLevels<usermesh::Original>(argc,argv);
}
