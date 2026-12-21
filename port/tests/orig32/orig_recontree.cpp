#include "recon_key.h"
#include "taskcounts.h"
#include "../recontree_fixture.h"

namespace recontree {
using bvser32::Word;
struct Original {
    reconkey32::References refs;
    reconkey32::Database map;
    U db[20]{};
    std::vector<U> ids;
    std::vector<U> nodes;
    Original() { Check(Call(0x76cb10,{},{P(db)})==P(db)); }
    ~Original() { Call(0x76cc90,{},{P(db)}); }
    void Add(U id,U source,U contact) { refs.Add(map.p,id,source,contact); }
    void Reverse(const Sample& d) {
        U head=Word(map.p+8),it=head;
        auto order=d.Order();
        for (auto j=order.rbegin();j!=order.rend();++j) {
            Call(0x685cd0,{0,0,P(&it)});
            Check(it!=head && Word(it+12)==refs.Source(d.Owner(*j)) && Word(it+24)==refs.Contact(d.Contact(*j)));
            Out(Word(it+20));
            Out(d.Contact(*j));
            nodes.push_back(it);
        }
        Check(it==Word(head));
        std::reverse(nodes.begin(),nodes.end());
    }
    void Links() {
        for (U j=1;j<=2;++j) {
            U count=0;
            for (U w=Word(refs.Source(j));w;w=Word(w+4)) {
                Check(std::find(nodes.begin(),nodes.end(),w-12)!=nodes.end() && ++count<=nodes.size());
                Out(Word(w+8));
            }
            Out(count);
        }
    }
    void Unlink(U k) {
        U node=nodes[k],head=Word(node+12),next=Word(node+16);
        Call(0x683100,{0,node});
        Check(Word(node+12)==head && Word(node+16)==next);
        // The map still owns the node and will destroy it on scope exit.
        // Remove the old backpointer so it cannot unlink the same key twice.
        Word(node+12)=Word(node+16)=0;
        nodes.erase(nodes.begin()+k);
    }
    void Contacts(const Sample& d) {
        auto n=d.Count();
        U values[16]{},raw[16]{},copied[16]{},end=0;
        for (U j=0;j<n;++j) values[j]=refs.Contact(d.Contact(j));
        Check(Call(0x6840e0,{0,P(values),P(values+n)},{P(raw)})==P(raw+n));
        Check(Call(0x6882b0,{P(&end)},{P(raw),P(raw+n),P(copied)})==P(&end));
        Check(end==P(copied+n));
        for (U j=0;j<n;++j) {
            U k=0;
            while (k<4 && refs.Contact(k)!=copied[j]) ++k;
            Check(k<4);Out(k);
        }
    }
    void Reserve(U prefix) {
        U id=0;
        Check(Call(0x76cd60,{},{P(db),P(&id),prefix})==P(&id));
        ids.push_back(id);
        auto root=Word(db[1]+4);
        U minimum=Call(0x685c70,{root});
        Check(minimum==Word(db[1]));
        Out(Word(minimum+12));
    }
    void ClearIds() {
        for (auto id:ids) Call(0x76cf70,{P(db)},{id});
        Check(!db[2]);
    }
};
} // namespace recontree

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    taskcounts32::Prepare();bvser32::Redirect();
    return recontree::Run<recontree::Original>(argc,argv);
}
