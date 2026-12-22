#include "vector_length.h"
#include "vector_unwind.h"
#include "../graphlist_fixture.h"

namespace graphlist {
static U& W(U a) { return *reinterpret_cast<U*>(a); }
struct List {
    U sentinel[2]{P(sentinel),P(sentinel)};
    U raw[3]{0,P(sentinel),0};
    U End() const { return P(sentinel); }
    U Begin() const { return sentinel[0]; }
    U At(U i) const {
        U it=Begin();
        while (i--) { Check(it!=End());it=W(it); }
        return it;
    }
    U Append(U bytes) {
        U node=Call(0xefe00e,{},{bytes});
        std::memset(reinterpret_cast<void*>(node),0,bytes);
        W(node)=End(); W(node+4)=sentinel[1];
        W(sentinel[1])=node;
        sentinel[1]=node;
        ++raw[2];
        return node+8;
    }
    void Insert(U fn,U at,const List& src,U first,U last) {
        Call(fn,{},{P(raw),At(at),src.At(first),src.At(last),0});
        U prev=End(),n=0;
        for (U it=Begin();it!=End();it=W(it)) {
            Check(W(it+4)==prev && ++n<=raw[2]);
            prev=it;
        }
        Check(prev==sentinel[1] && n==raw[2]);
    }
    void Clear(U erase) {
        while (Begin()!=End()) {
            U next=W(Begin()),out=0;
            if (erase==0xa2ce00) Call(erase,{0,0,0,0,0,P(raw)},{P(&out),Begin()});
            else Call(erase,{0,0,0,0,P(raw),P(&out)},{Begin()});
            Check(out==next && Begin()==next);
        }
        Check(!raw[2] && sentinel[1]==End());
    }
};
struct Tables { List widths,points,edges; };
struct Original {
    Tables src,dst;
    U command=0,links[4]{},anchors[2]{},owner=0,ghost=0;
    struct Actor {
        U table,disposed=0;
        static void __thiscall Delete(Actor* self,U flags) {
            Check(flags==1 && !self->disposed++);
        }
    };
    U slot=P(reinterpret_cast<void*>(Actor::Delete));
    Actor actor{P(&slot)};
    static void Setup() {
        // The line texture tree uses its own 40-byte allocator.
        U head=Call(0xa2d900);
        Check(head && !W(head) && !W(head+4) && !W(head+8));
        Call(0xbbc8a0,{},{head});
    }
    void Start(bool active) {
        ghost=active?P(&actor):0;
        Check(Call(0xa30fc0,{0,P(&owner)},{ghost})==P(&owner));
        Check(W(owner)==0x13973fc && W(owner+4)==1 && W(owner+8)==1 && W(owner+12)==ghost);
        Check(!Call(W(W(owner)+12),{0,owner},{0}));
    }
    void Probe(Sample s) {
        U storage[32]{},row=P(storage),node=row+8;
        Call(0xa23b20,{node});
        auto before=command;
        if (s.Command()) {
            W(node+4)=P(&command);W(node+8)=command;
            command=node+4;
        }
        auto owners=W(owner+4);
        if (s.Ghost()) {
            W(node+0x20)=ghost;W(node+0x24)=owner;
            ++W(owner+4);
        }
        for (U k=0;k<2;++k) {
            U v=node+0x48+k*0x18,n=s.Edges(k);
            if (n>1) {
                W(v+16)=W(v+8);
                W(v)=Call(0xefa0e2,{},{4*n});
                W(v+8)=W(v)+4*n;
            }
            W(v+4)=W(v)+4*n;
            for (U i=0;i<n;++i) W(W(v)+4*i)=P(links+i%4);
            if (!k) {
                Call(0xa2a300,{0,0,0,0,v});
                Check(W(v)==W(v+12) && W(v+4)==W(v) && W(v+8)==W(v)+4);
            }
        }
        Call(0xa2a4e0,{row});
        Check(command==before && W(owner+4)==owners);
        Check(W(node+0x60)==W(node+0x6c) && W(node+0x64)==W(node+0x60));
    }
    void Add(Sample s) {
        Probe(s);
        auto* w=reinterpret_cast<U*>(src.widths.Append(16));
        w[0]=s.seed;w[1]=s.Bits(0);
        auto* e=reinterpret_cast<U*>(src.edges.Append(44));
        e[0]=e[5]=P(anchors+(s.seed&1));
        e[1]=e[4]=P(anchors+((s.seed>>1)&1));
        e[2]=s.seed;e[3]=s.Bits(1);e[6]=s.Bits(2);e[7]=s.Bits(3);e[8]=s.seed&1;
        U row=src.points.Append(136);
        W(row)=s.seed%2?P(&command):0;
        auto* p=reinterpret_cast<U*>(row+8);
        p[0]=s.seed;
        if (s.Command()) {
            p[1]=P(&command);p[2]=command;
            command=P(p+1);
        }
        for (U j=0;j<4;++j) p[3+j]=s.Bits(j);
        p[7]=(s.seed&1)|((s.seed&2)<<7)|((s.seed&4)<<14);
        if (s.Ghost()) { p[8]=ghost;p[9]=owner;++W(owner+4); }
        for (U j=0;j<8;++j) p[10+j]=s.Bits(4+j);
        for (U k=0;k<2;++k) {
            U* v=p+18+6*k,n=s.Edges(k);
            v[3]=P(v+4);
            v[0]=n>1?Call(0xefa0e2,{},{4*n}):v[3];
            v[1]=v[0]+4*n;
            v[2]=n>1?v[1]:v[0]+4;
            if (n>1) v[4]=v[3]+4;
            for (U j=0;j<n;++j) {
                U id=s.Link(k,j);
                W(v[0]+4*j)=id?P(links+id-1):0;
            }
        }
    }
    void Insert(U at,U first,U last) {
        dst.widths.Insert(0xa30a70,at,src.widths,first,last);
        dst.edges.Insert(0xa30c10,at,src.edges,first,last);
        dst.points.Insert(0xa30b50,at,src.points,first,last);
    }
    void Trace() {
        Print(dst.points.raw[2]);
        for (U it=dst.widths.Begin();it!=dst.widths.End();it=W(it)) { Print(W(it+8));Print(W(it+12)); }
        for (U it=dst.edges.Begin();it!=dst.edges.End();it=W(it)) {
            auto* e=reinterpret_cast<U*>(it+8);
            for (U j=0;j<9;++j) Print(j<2 || j==4 || j==5?(e[j]-P(anchors))/4:e[j]);
        }
        for (U it=dst.points.Begin();it!=dst.points.End();it=W(it)) {
            auto* p=reinterpret_cast<U*>(it+16);
            Print(U(W(it+8)==P(&command)));Print(p[0]);Print(U(p[1]==P(&command)));
            Print(*reinterpret_cast<U(*)[3]>(p+3));Print(p[6]);Print(p[7]&0xffffff);
            Print(U(p[8]!=0));Print(p[9]?W(p[9]+4):0);
            Print(*reinterpret_cast<U(*)[3]>(p+10));Print(*reinterpret_cast<U(*)[3]>(p+13));
            Print(p[16]);Print(p[17]);
            for (U k=0;k<2;++k) {
                U* v=p+18+6*k;
                if (v[1]-v[0]>8) Call(0xa2c680,{0,0,v[0]+8,0,v[0]+4},{P(v)});
                Print((v[1]-v[0])/4);Print((v[2]-v[0])/4);
                for (U ptr=v[0];ptr<v[1];ptr+=4) Print(W(ptr)?(W(ptr)-P(links))/4+1:0);
                Call(0xa2b240,{0,0,0,0,P(v)});
                Check(v[0]==v[1] && v[0]==v[3] && v[2]==v[0]+4);
            }
        }
        Owners();
    }
    void Owners() {
        Print(W(owner+4));
        U count=0;
        for (U ptr=command;ptr;ptr=W(ptr+4)) {
            Check(W(ptr)==P(&command));
            U id=0;
            bool seen=false;
            for (auto* t:{&src,&dst}) for (U it=t->points.Begin();it!=t->points.End();it=W(it)) {
                if (ptr==it+20) { Print(id);seen=true; }
                ++id;
            }
            Check(seen && ++count<=id);
        }
        Print(count);
    }
    void Clear() {
        for (auto* t:{&src,&dst}) {
            t->points.Clear(0xa2ce00);t->edges.Clear(0xa2d120);t->widths.Clear(0xa2bfe0);
            Owners();
        }
        Check(W(owner+4)==1 && !command);
        Call(0x429250,{0,owner});
        Check(actor.disposed==U(ghost!=0));
        Print(actor.disposed);
    }
    static void Limits() {
        vector32::Cleanup(0xa30a70,{0xa30ad3});
        vector32::Cleanup(0xa30b50,{0xa30bb4});
        vector32::Cleanup(0xa30c10,{0xa30c74});
        vector32::Cleanup(0xa2e5d0,{0xa2e640});
        vector32::Cleanup(0xa30fc0,{0xa3102e});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        vector32::expectedMessage="list<T> too long";
        for (U fn:{0xa2e1c0,0xa2e660,0xa2e830}) {
            U n=fn==0xa2e1c0?0x1fffffffu:fn==0xa2e660?0x1ffffffu:0x71c71c7u;
            U list[3]{0,0,n-1};
            Call(fn,{0,P(list)});
            Check(list[2]==n);
            vector32::captured=false;
            Call(fn,{0,P(list)});
            Check(vector32::captured);
        }
    }
};
} // namespace graphlist
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return graphlist::Run<graphlist::Original>(argc,argv);
}