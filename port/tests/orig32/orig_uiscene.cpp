#include "bdf.h"
#include "spatial_entities.h"
#include "../uiscene_fixture.h"

namespace uiscene {
struct Widget { U values[33]{}; };
struct Original {
    static constexpr bool useCompressed=false;
    U self[12]{},methods[16]{};
    std::vector<Widget> widgets;
    std::vector<U> layers;
    static U* Ptr(U addr) {return reinterpret_cast<U*>(addr);}
    static int Id(U p) {return p?int(Ptr(Ptr(p)[18])[7]):-1;}
    static const char* Text(U* s) {
        return reinterpret_cast<const char*>(s[6]<16?s+1:Ptr(s[1]));
    }
    static void __thiscall DrawEntry(void* object,U) { std::printf(" %u",unsigned(Id(P(object)))); }
    static void Viewport(const View* v) {
        *reinterpret_cast<unsigned char*>(0x18cf224)=v!=nullptr;
        if (v) std::memcpy(Ptr(0x18cf24c),v,sizeof(*v));
    }
    // The archive test supplies a decompressed section and its fixup
    // locations independently of the game's file and compression layer.
    static U* Resolve(Bytes& section) {
        if (section.size()<4) return nullptr;
        auto* words=Ptr(P(section.data()));
        auto count=words[0];
        if (count>section.size()/4-1) return nullptr;
        auto* data=words+count+1;
        auto n=section.size()-4*(count+1);
        if (n<152) return nullptr;
        for (U i=0;i<count;++i) {
            U pos=words[i+1];
            if (pos>n-4 || pos%4) return nullptr;
            auto& target=data[pos/4];
            if (target!=~U(0) && target>n) return nullptr;
            target=target==~U(0)?0:P(data)+target;
        }
        return data;
    }
    bool Load(File& f,Bytes* section,int w,int h,const View* v) {
        Viewport(v);
        auto* data=section?Resolve(*section):Ptr(P(f.Data(0)));
        if (!data) return false;
        self[0]=P(data);
        std::memcpy(methods,Ptr(0x13a4ffc),sizeof(methods));
        methods[3]=P(reinterpret_cast<void*>(DrawEntry));
        constexpr unsigned sizes[]={128,108,124,120,156,148,136,144,164,120,156,140,128,152,136,156,128};
        std::vector<U> definitions;
        const U firstRadio=data[9],lastRadio=firstRadio+sizes[3]*data[8];
        for (U table=0;table<17;++table)
            for (U i=0;i<data[2+2*table];++i)
                definitions.push_back(data[3+2*table]+sizes[table]*i);
        widgets.resize(definitions.size());
        for (U i=0;i<widgets.size();++i) {
            auto* a=widgets[i].values;
            a[20]=~U(0);
            if (definitions[i]>=firstRadio && definitions[i]<lastRadio)
                Call(0xb1f830,{P(self),0,0,0,P(a),definitions[i]});
            else Call(0xb115c0,{},{P(a),definitions[i],P(self),0,0});
            if (a[20]) return false;
            a[0]=P(methods);
            layers.push_back(P(a));
        }
        self[2]=P(layers.data());
        self[3]=self[4]=self[2]+4*Size();
        for (auto p:layers) Call(Ptr(p)[21]==5?0xb1f890:0xb11770,{0,p});
        Call(0xb21be0,{},{self[2],self[3],Size(),0});
        Arrange(w,h,v);
        return true;
    }
    ~Original() {
        for (U p:layers) {
            if (Ptr(p)[21]==5) Call(0xb1f860,{0,p},{0});
            else Call(0xb11690,{0,p});
        }
    }
    void Arrange(int w,int h,const View* v) {
        Viewport(v);
        Call(0xb21240,{0,0,0,0,0,P(self)},{U(w),U(h)});
    }
    unsigned Size() const { return unsigned(layers.size()); }
    int Pick(int x,int y,bool mode) { return Id(Call(0xb212a0,{P(self),0,mode,0,0,U(y)},{U(x)})); }
    int Find(U id) { return Id(Call(0xb210c0,{0,P(self),id})); }
    void Draw(bool visible) {
        self[9]=visible;
        Call(0xb20f80,{0,0,0,0,0,P(self)},{123});
    }
    static void Actions(U* p,Node& n) {
        if (reinterpret_cast<unsigned char*>(p)[0x21]) return;
        Actions(Ptr(p[0]),n);
        for (auto* command=Ptr(p[5]);command!=Ptr(p[6]);command+=14)
            n.events[int(p[3])].emplace_back(Text(command),Text(command+7));
        Actions(Ptr(p[2]),n);
    }
    Node Describe(unsigned i) {
        auto* p=Ptr(layers[i]);
        Node a;
        a.id=Id(layers[i]); a.order=int(p[19]); a.name=Text(p+22);
        a.selectionIndex=int(Ptr(p[18])[23]);
        if (p[21]==5) {
            a.radioAxis=int(Ptr(p[31])[27]);
            a.radioAnimate=Ptr(p[31])[28]!=0;
            a.radioSelection=int(p[32]);
        }
        a.mUnknown18=p[6];a.mUnknown1C=p[7];
        a.l=int(p[2]); a.r=int(p[3]); a.t=int(p[4]); a.b=int(p[5]);
        a.rotation=p[8];
        a.visible=p[30]&255; a.skip=(p[30]>>8)&255; a.secondary=(p[30]>>16)&255;
        a.parent=Id(p[16]);
        for (auto* k=Ptr(p[10]);k!=Ptr(p[11]);++k) a.children.push_back(Id(*k));
        Actions(Ptr(Ptr(p[14])[1]),a);
        return a;
    }
};
} // namespace uiscene

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5464,(void*)Counter);
    SetImport(0x10c5468,(void*)Frequency);
    spatial32::Prepare();
    return uiscene::Run<uiscene::Original>(argc,argv);
}
