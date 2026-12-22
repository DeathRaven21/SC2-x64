#include "shape_batch.h"
#include "bvser.h"
#include "../uimanagerdraw_fixture.h"

namespace uimanagerdraw {
using bvser32::Word;
using bvser32::Slot;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Original {
    struct Target : shapes::Session { float alpha=1; };
    static inline Trial* trial=nullptr;
    static void __thiscall Client(U* p,int* w,int* h) { trial->Size(p[1],*w,*h); }
    static void __thiscall DrawControl(U,U,U pass) { Draw(pass); }
    static bool __thiscall Hidden(U) { return false; }
    static U __thiscall Size(U,float* out) {
        out[0]=48;out[1]=50;out[2]=1;
        return P(out);
    }
    static void __stdcall Program(U,const char* name) { Select(name); }
    static void __stdcall Bind(U,U ptr,U shared) { Check(ptr && !shared);Sheet(); }
    U m=Call(0xa4c470),windowTable[0x19c/4]{},windows[2][2]{};
    U itemTable[10]{},item[0x100/4]{P(itemTable)},frame[0x140/4]{},entry=P(item);
    U sheetTable[2]{0,P(reinterpret_cast<void*>(Size))},sheet=P(sheetTable);
    U cursor[0x6c/4]{};
    Original() {
        shapes::InitShapes();
        HookJump(0x43a590,reinterpret_cast<void*>(Program));
        HookJump(0x43ad00,reinterpret_cast<void*>(Bind));
        windowTable[0x198/4]=P(reinterpret_cast<void*>(Client));
        itemTable[6]=P(reinterpret_cast<void*>(DrawControl));
        itemTable[8]=P(reinterpret_cast<void*>(Hidden));
        Word(P(frame)+0xdc)=P(&entry);
        Word(P(frame)+0xe0)=P(&entry+1);
        Word(m+12)=Word(m+8)+16;
        Word(m+0x64)=Word(m+0x60)+8;
        for (U i=0;i<2;++i) {
            windows[i][0]=P(windowTable);
            windows[i][1]=i;
            Word(Word(m+0x60)+4*i)=P(windows[i]);
            Word(Word(m+8)+8*i)=P(frame);
        }
    }
    ~Original() {
        Word(m+0x64)=Word(m+0x60);
        Word(m+12)=Word(m+8);
        Call(0xa4c4f0);
    }
    void Test(Trial& t) {
        trial=&t;
        Target batch;
        Check(P(&batch.alpha)==P(&batch)+0x150);
        if (t.Pending()) *batch.vertices.end++={};
        Byte(P(cursor)+0x6b)=t.Quad();
        Byte(P(cursor)+0x45)=t.Visible();
        Word(P(cursor)+0x34)=t.Texture()?P(&sheet):0;
        Word(P(cursor)+0x48)=7;
        Word(P(cursor)+0x4c)=U(-3);
        Word(P(cursor)+0x58)=0x4356f015u;
        Word(P(item)+0xfc)=t.Pass();
        Word(P(item)+0xf0)=floats::Bits(t.Fade());
        Call(Slot(m,15),{0,m},{floats::Bits(t.x),floats::Bits(t.y)});
        Call(Slot(m,12),{0,m},{t.Cursor()?P(cursor):0});
        Call(Slot(m,13),{0,m},{P(t.shader.c_str())});
        Call(Slot(m,10),{0,m},{t.alpha});
        Call(Slot(m,18),{0,m},{t.head,P(&batch)});
        Call(Slot(m,19),{0,m},{t.head,P(&batch)});
        Call(Slot(m,20),{0,m},{t.head,P(&batch)});
        t.Print(&batch.view,&batch.projection,batch.alpha,batch.changed);
        Call(0xa4c360,{P(&batch),0,0,0,0,0,t.alpha});
        Check(floats::Bits(batch.alpha)==t.alpha);
        Check((Call(0xa4c370,{P(cursor)})&255)==t.Quad());
    }
};
} // namespace uimanagerdraw
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return uimanagerdraw::Run<uimanagerdraw::Original>(argc,argv);
}