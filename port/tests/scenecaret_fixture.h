#pragma once
#include "float_fixture.h"
#include <string>

namespace scenecaret {
using U=unsigned;
using floats::Bits;
inline U trial;
inline void Check(bool value) {
    if (!value) { std::fprintf(stderr,"caret mismatch at %u\n",trial);std::abort(); }
}
inline bool Bit(int i) { return (trial*0x72351b57u>>i)&1; }
inline bool WithFont() { return (trial%7)!=1; }
inline int LeftEdge() { return int(trial*11%227)-93; }
inline int Width() { return trial%12<5 && trial%5?int(trial*37%64):1024; }
inline int Limit() { return trial%4?int(trial*11%31):1024; }
inline float Period() { return float(1+trial%11)*.125f; }
inline float Low() { return -.3f+.1f*(trial%5); }
inline float High() { return .9f+.1f*(trial%3); }
inline const char* Input() {
    const char* choices[]={"", "Z","name", "word0 another string", "regional player name goes here",
        u8"Zoë",u8"東京 東京",u8"Überland 北京 again",u8"Тестовое имя",u8"사령관", u8"éééééé",u8"σ🚀☀"};
    return choices[trial%12];
}
inline float Advance(wchar_t code) {
    return code?float(13+code%29)*.25f:2048.f;
}
struct Font {
    struct GlyphMetrics { float advance; };
    GlyphMetrics Glyph(wchar_t code) { return {Advance(code)}; }
    float Width(const char* s) {
        float total=0;
        for (;*s;++s) if ((*s&0xc0)!=0x80) total+=6.5f;
        return total;
    }
    int Fit(const char* s,float x) {
        int n=0;
        for (;*s && x>=5.25f;++s) if ((*s&0xc0)!=0x80) { x-=5.25f;++n; }
        return n;
    }
};
inline void State(const std::string& text,int pos,int start,int end,bool selected,
                  int first,int count,const std::string& selection,bool focus,float elapsed,float alpha) {
    Check(selected==(start!=0 || end!=0));
    std::printf(" [%s]:%d,%d,%d/%d,%d[%s]:%d:%08x,%08x",text.c_str(),pos,start,end,first,count,
                selection.c_str(),focus,Bits(elapsed),Bits(alpha));
}
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (trial=0;trial<n;++trial) {
        Probe p;
        std::printf("%u",trial);
        p.Set(Input());p.Tick(.25f);p.Show();
        p.Focus(true);
        for (float dt:{Period()*.5f,Period()*.25f,Period()*.25f,.0625f}) { p.Tick(dt);p.Show(); }
        p.Move(int(trial%8));p.Left(trial%5);p.Show();
        p.Right(int(trial%3));p.Show();
        p.SelectLeft(1+int(trial%4));p.Show();
        p.SelectRight(int(trial%4));p.Show();
        if (Bit(3)) p.EraseSelection();
        else if (Bit(4)) p.Erase(Bit(7));
        p.Show();
        p.Focus(false);
        p.Move(0);p.SelectRight(int(trial%8));p.Show();
        p.Insert(Width()==1024 && Bit(5)?u8"north Ω 🟦 火":"addition goes here");p.Show();
        p.Erase(Bit(6));p.Show();
        p.InsertChar(Width()==1024 && Bit(9)?0x263b:0x58);p.Show();
        p.SelectAll();p.Show();
        p.Set(Bit(10)?Input():u8"wide 中");p.Show();
        p.Deselect();p.Move(255);p.Show();
        if (WithFont()) {
            float x=float(LeftEdge())+int(trial*5%72)-6.75f;
            p.Anchor(trial%3);
            p.Drag(x);p.Show();
            p.Drop(float(LeftEdge())+5.25f*(trial%3));p.Show();
        }
        p.Clear();p.Show();
        p.Set(u8"œβ 文章 🚀 끝");p.Show();
        p.FitLeft(0);p.Show();p.Clear();
        p.Set("1234567890abcdefghij");
        p.FitRight(int(trial%23));p.Show();
        p.FitLeft(int(trial%6));p.Show();
        std::putchar('\n');
    }
    return 0;
}
} // namespace scenecaret