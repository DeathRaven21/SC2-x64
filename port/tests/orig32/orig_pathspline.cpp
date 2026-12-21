#include "path_spline.h"

namespace pathspline {
using namespace pathspline32;

static void TestType(U t,bool isEnum) {
    if (!isEnum) bptest::ReleaseType(t);
    else {
        U tmp[32]{};
        Call(0x41f430,{},{P(tmp)});
        tmp[0]=Word(t);
        Call(Slot(t,2),{0,P(tmp)},{0});
        Require(tmp[0]==0x131f4a4 && Word(t+0x6c)==Word(t+0x70));
    }
}

struct Original {
    static void Register() {
        Redirect();
        for (U f:{0xb5d550,0xb5e800,0x1066fe0,0x1067000}) Call(f);
        pathspline32::Register();
        Call(0xb661b0);
        Resolve();
        bptest::Describe(0x1543600,4);
        bptest::Describe(0x1543620,40);
        bptest::Describe(0x1543644,0x278);
        bptest::Describe(0x1543688,16);
        bptest::Describe(0x15436bc,4);
        bptest::Describe(0x1543668,28);
        Require(Word(pathType+28)==0x670bb0 && Word(pathType+20)==0x670bd0);
        Require(Word(info+28)==0x66e0d0 && Word(info+20)==0x66e0e0);
        Require(Word(spline+28)==0x66e2e0 && Word(spline+20)==0x66e2f0);
        Require(Word(points+28)==0x670c40 && Word(points+20)==0x670d40);
        Require(Word(stateType+28)==0x706820 && Word(stateType+20)==0x706840);
        Require(Word(point+28)==0x706690 && Word(point+20)==0x7066a0);
        for (U t:{pathType,stateType}) TestType(t,true);
        for (U t:{info,point,spline,points}) TestType(t,false);
        U tmp[0x278/4],r[2]{};
        for (U inPlace:{0u,1u}) {
            if (inPlace) Call(Word(spline+0x54),{},{P(r),P(tmp)});
            else Call(Word(spline+0x48),{},{P(r)});
            Require(r[0] && r[1]==spline && (!inPlace || r[0]==P(tmp)));
            U alias[2]{};
            Require(Call(0x671540,{r[0],0,0,0,P(alias)})==P(alias));
            Require(alias[0]==r[0] && alias[1]==r[1]);
            Call(Slot(indexed,2),{0,indexed},{r[0],43});
            Require(Call(0x671400,{Word(r[0]),0,0,0,P(alias)})==P(alias));
            Require(alias[0]==Word(r[0]) && alias[1]==point);
            Call(Word(spline+(inPlace?0x5c:0x50)),{},{r[0]});
        }
    }
    static void Finish() { pathspline32::Finish(); }
    void Write(FILE* f,U i) {
        Sample sample{i};
        Path path;
        sample.Prepare(path);
        bptest::Lexical(points,P(&path));
        Writer a(f);
        if (i%3) a.Write(spline,&path);
        else Call(0x671e70,{P(&a)},{P(&path)});
        U owner[2]{};
        for (U j=sample.Size();j>0;--j) {
            U ref[]={P(&path.At(j-1)),point};
            Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),1,P(owner)});
        }
        Position single;
        sample.Fill(single,93);
        if (i&1) a.Write(point,&single);
        else Call(0x706940,{},{P(&a),P(&single)});
        a.Write(info,&path.mContinue);
    }
    void Read(FILE* f,U i) {
        Sample sample{i};
        Path path;
        path.Resize(29);
        Reader a(f);
        if (i%3) a.Read(spline,&path);
        else Call(0x671cc0,{P(&a)},{P(&path)});
        path.CheckSize(sample.Size(),sample.Size()>29?sample.Size():29);
        sample.Verify(path);
        U owner[2]{};
        for (U j=sample.Size();j>0;--j) {
            auto t=Call(0xb66610,{},{P(&a),P(owner)});
            Require(Word(t)==P(&path.At(j-1)) && Word(t+4)==point);
        }
        Position single{},expected{};
        sample.Fill(expected,93);
        if (i&1) a.Read(point,&single);
        else Call(0x706890,{P(&a)},{P(&single)});
        Require(!std::memcmp(&single,&expected,sizeof single));
        ContinueInfo tail{};
        a.Read(info,&tail);
        Require(!std::memcmp(&tail,&path.mContinue,sizeof tail));
    }
};
} // namespace pathspline

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return simarmy::Cases<pathspline::Original>(argc>1?std::atoi(argv[1]):512,"pathspline32.tmp");
}
