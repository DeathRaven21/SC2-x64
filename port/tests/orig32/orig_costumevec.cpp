#include "costumebp.h"
#include "blueprint_vector.h"

namespace abilityvec {
struct Ops {
    static U Type() { return costume32::vectors[kind]; }
    static U Element() { return costume32::elements[kind]; }
    static U Size() { return kind ? 0x4c : 0x54; }
    static void SetText(U p,U code,U index,bool fill) {
        const auto& text=*reinterpret_cast<stats32::Text*>(p);
        auto label=Label(code,index);
        if (fill) Call(0x405770,{0,p},{P(label.data()),U(label.size())});
        Check(std::string(text.c_str(),text.size)==label);
    }
    static void Sample(U obj,U code,bool fill) {
        SetText(obj,code,0,fill);
        if (kind) {
            U strings=Lookup(0x1535450);
            U idx=Call(Slot(strings,6),{0,strings});
            for (U p:{obj+0x1c,obj+0x2c,obj+0x3c}) {
                ++code;
                if (fill) Call(Slot(idx,2),{0,idx},{p,code%4});
                Check(Call(Slot(idx,1),{0,idx},{p})==code%4);
                for (U j=0;j<code%4;++j) SetText(Word(p+4)+j*28,code,j,fill);
            }
        } else {
            SetText(obj+28,code,1,fill);
            auto values=reinterpret_cast<float*>(obj+0x38);
            for (U i=0;i<7;++i) {
                if (fill) values[i]=float(code+i)*.25f;
                Check(values[i]==float(code+i)*.25f);
            }
        }
    }
    static void Verify(const Vector&,U,U obj) {
        U ref[2]{};
        Check(Call(kind ? 0x564220 : 0x5641f0,{obj,0,0,0,P(ref)})==P(ref));
        Check(ref[0]==obj && ref[1]==Element());
    }
    static void Copy(Vector& dest,const Vector& src) {
        Check(Call(kind ? 0x564c80 : 0x564a70,{0,P(&src)},{P(&dest)})==P(&dest));
        if (dest.begin) {
            if (kind) {
                Check(Call(0x5645b0,{},{src.begin,src.end,dest.begin})==dest.end);
                Check(Call(0x564620,{},{src.begin,src.end,dest.end})==dest.begin);
            } else {
                Check(Call(0x5644f0,{},{src.begin,src.end,dest.begin})==dest.end);
                Check(Call(0x564560,{},{src.begin,src.end,dest.end})==dest.begin);
            }
        }
    }
    static void Swap(Vector& a,Vector& b) {
        Call(kind ? 0x5646f0 : 0x564290,{P(&a),0,P(&b)});
        if (kind) Call(0x564740,{0,P(&a),P(&a)});
    }
    static void Reserve(Vector& v,U n) {
        if (kind) Call(0x563130,{},{P(&v),n});
        else Call(0x562dc0,{0,P(&v)},{n});
        Check(v.cap-v.begin>=n*Size());
    }
    static void Destroy(Vector& v) {
        if (kind) {
            if (trial%2) Call(0x561ed0,{P(&v)});
            else Call(0x5626c0,{},{P(&v)});
        } else Call(trial%2 ? 0x561e60 : 0x5625b0,{0,0,0,0,P(&v)});
        Check(!v.begin && !v.end && !v.cap);
    }
    static void Placement(U src,U code) {
        for (int pass=0;pass<5;++pass) {
            U raw[0x54/4]{};
            U p=P(raw);
            if (pass==4) {
                U end=kind ? Call(0x563d20,{0,0,src,0,1,p}) : Call(0x5638a0,{0,0,0,0,1,p},{src});
                Check(end==p+Size());
                if (kind) Call(0x565970,{p,0,0,0,0,src},{end});
                else Call(0x565790,{0,0,0,0,0,src},{p,end});
            } else if (pass<2) {
                if (kind) Call(pass ? 0x565f80 : 0x565c80,{0,src},{p});
                else Call(pass ? 0x565f20 : 0x565c20,{0,0,0,0,0,src},{p});
            } else {
                U fn=kind ? (pass==2 ? 0x5645e0 : 0x565b60) : (pass==2 ? 0x564520 : 0x565b00);
                Check(Call(fn,{0,0,p},{src,src+Size()})==p+Size());
            }
            Sample(p,code,false);
            if (kind && pass) Call(0x565ff0,{p});
            else Call(kind ? 0x562d10 : 0x562cc0,{0,0,0,0,p});
        }
    }
};
}
int main(int argc,char** argv) {
    using namespace abilityvec;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    costume32::SetupTypes();
    U n=argc>1 ? unsigned(std::atoi(argv[1])) : 256;
    for (U k=0;k<2;++k) Cases<Driver<Ops>,2>(n,"costumevec32.tmp",k);
    costume32::ShutdownTypes();
}
