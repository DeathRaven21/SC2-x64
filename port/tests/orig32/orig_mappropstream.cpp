#include "statvalues.h"
#include "../mappropstream_fixture.h"

namespace mappropstream {
struct Stream {
    U* vt;
    char *start,*pos,*end,*dest,*cursor,*limit;
    Pipe& pipe;
    explicit Stream(Pipe& target)
        : start(target.bytes.data()),pos(start),end(start+target.left),
          dest(start),cursor(start),limit(end),pipe(target) {
        static U slots[]{0,0,0,P(reinterpret_cast<void*>(&Read)),0,0,0,P(reinterpret_cast<void*>(&Write))};
        vt=slots;
    }
    static U __thiscall Read(Stream* s,char* out,U n) {
        s->pipe.Transfer(s->pos,s->end,n,out,s->pos);
        return n;
    }
    static U __thiscall Write(Stream* s,const char* data,U n) {
        s->pipe.Transfer(s->cursor,s->limit,n,s->cursor,data);
        return 1;
    }
};
struct Item {
    stats32::Text text;
    float transform[7];
    float scale;
    bool flag;
    void Print() const { Prop(text.c_str(),transform,scale,flag); }
};
static_assert(sizeof(Item)==64);
struct Original {
    U list=Call(0xa87430);
    ~Original() {
        *reinterpret_cast<int*>(0x18ca638)=0;
        Call(0xa86490,{0,0,0,0,list});
    }
    void RoundTrip(int mode,Pipe& input,Pipe& output) {
        *reinterpret_cast<int*>(0x18ca638)=mode;
        U control=0;
        Stream in(input),out(output);
        Stream *reader=&in,*writer=&out;
        Check(Call(0xa868d0,{},{list,P(&reader),P(&control)})&255);
        input.Finish(in.pos,false);
        auto* first=*reinterpret_cast<Item**>(list+4);
        auto* last=*reinterpret_cast<Item**>(list+8);
        Emit(first ? U(last-first):0);
        for (auto* item=first;item!=last;++item) {
            item->Print();
            item->scale=float(item-first)*.25f;
            item->flag=false;
        }
        Check(Call(0xa86f90,{},{list,P(&writer)})&255);
        output.Finish(out.cursor,true);
    }
    void Transfer(U i) {
        Item original{},elements[10]{};
        stats32::Init(original.text,i&1 ? "/props/large/tree_prop.bp":"Rock");
        auto data=Pattern(i);
        std::memcpy(original.transform,data.data(),28);
        std::memcpy(&original.scale,&data.back(),4);
        original.flag=(i&2)!=0;
        const U src=P(&original),dest=P(elements);
        Check(Call(0xa87a60,{0,0,0,0,dest,src})==dest);
        Call(0xa87ef0,{0,dest+64,0,0,0,src});
        Call(0xa87ff0,{0,dest+128,0,0,0,src});
        Check(Call(0xa87af0,{0,0,0,0,2,dest+192},{src})==dest+320);
        Check(Call(0xa87bc0,{0,0,dest+320},{dest,dest+320})==dest+640);
        for (U j=0;j<10;++j) {
            elements[j].Print();
            elements[j].scale=float(j);
        }
        Call(0xa87d60,{0,0,0,0,0,src},{dest+256,dest+384});
        Check(Call(0xa87c00,{},{dest,dest+448,dest+640})==dest+192);
        for (U j=0;j<10;++j) {
            elements[j].Print();
            Call((j&1)?0xa861b0:0xa86360,{0,0,0,0,dest+j*64});
            Check(!elements[j].text.size && elements[j].text.capacity==15);
        }
        Call(0xa861b0,{0,0,0,0,src});
    }
};
} // namespace mappropstream

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return mappropstream::Run<mappropstream::Original>(argc,argv);
}
