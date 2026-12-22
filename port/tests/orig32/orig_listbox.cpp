#include "bvser.h"
#include "ui_list_box.h"

namespace listbox {
struct Original {
    Raw widget;
    U child[32]{},children[1]{P(child)};
    U id=widget.Id();
    static void Setup() {
        bvser32::Redirect();
        HookJump(0x42a660,reinterpret_cast<void*>(Measure));
    }
    explicit Original(Case t) {
        auto* p=widget.data;
        if (t.HasFont()) widget.Metrics(t.Height(),t.Leading());
        p[2]=-15;p[3]=140;p[4]=t.Top();p[5]=t.Bottom();
        p[10]=P(children);p[11]=P(children+1);
        child[2]=1;child[3]=3;child[4]=2;child[5]=4;
        p[52]=t.Selected();p[53]=17;p[54]=t.First();
    }
    void Insert(U position,bool append,const std::string& text) {
        if (append) Index(Call(0xb1ced0,{0,0,P(text.c_str())},{id}));
        else Call(0xb1cf80,{0,id,P(text.c_str()),0,position});
    }
    void Copy() {
        Raw other;
        Call(0xb1cec0,{widget.Vector(),other.Id()});
        Check(other.data[50]-other.data[49]==widget.data[50]-widget.data[49]);
        Call(0xb1cec0,{other.Vector(),id});
    }
    void Replace(U at,const std::string& value) { Call(0xb1d020,{0,0,0,0,at,id},{P(value.c_str())}); }
    void Erase(U at) { Call(0xb1d080,{0,0,0,0,0,id},{at}); }
    void Dump() {
        Index(Call(0xb1d450,{0,id},{0})&255);Index(Call(0xb1d450,{0,id},{1})&255);
        Index(CallSSE(0xb1cea0,{id}));
        for (U v=widget.data[49];v!=widget.data[50];v+=28) {
            const auto* text=reinterpret_cast<stats32::Text*>(v);
            Text(std::string(text->c_str(),text->size));
        }
    }
    void Trace() { State(int(Call(0xb1d1c0,{id})),widget.data[54],int(widget.data[53])); }
    void Bounds() {
        Trace();
        float range[4]{};
        Check(Call(0xb1d460,{0,id},{P(range),0})==P(range));
        Range(range);
        Index(Call(0xb1d670,{0,id})&255);Index(Call(0xb1d7a0,{0,id}));
        Trace();
    }
    void Scroll(U j,float n,U index) {
        constexpr U op[]{0xb1d4f0,0xb1d550,0xb1d5c0,0xb1d6a0,0xb1d610,0xb1d620,0xb1d6a0};
        if (j<3) Call(op[j],{0,id},{0,floats::Bits(n)});
        else Call(op[j],{index,id});
    }
    void Fit(bool measure) {
        Call(0xb1d6e0,{0,0,0,0,id},{measure});
        for (auto p:{widget.data,child}) Box(p[2],p[4],p[3],p[5]);
    }
    void Clear() { Call(0xb1d100,{0,0,0,0,id}); }
};
} // namespace listbox

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return listbox::Run<listbox::Original>(argc,argv);
}