#include "entity_db_archive.h"
#include "../dbhelpers_fixture.h"

namespace dbhelpers {
using bvser32::Word;
struct Original {
    unit32::Entity objects[4];
    dbarchive32::Database db;
    ~Original() { db.Clear(); }
    void Append(U i) { db.Append(objects[i].Obj()); }
    void First() {
        U start=0;
        Check(Call(0x770000,{P(&start),db.Deferred()})==P(&start));
        Check(start==Word(db.raw[9]));
        Show(start!=db.raw[9]);
        if (start!=db.raw[9]) Check(Word(start+8)==objects[0].Obj());
    }
    U Size() const { return db.raw[5]; }
    void AddPool(U key,U n) {
        U pool=db.Pool(key);
        while (n--) Call(0x403850,{0,pool});
        Call(0x403880,{0,pool},{0});
        Call(0x4038c0,{},{pool});
    }
    void Pools() {
        U head=db.raw[4],root=Word(head+4),it=head;
        if (Size()) {
            Check(Call(0x770bf0,{root})==Word(head));
            Check(Call(0x771390,{root})==Word(head+8));
        }
        Show(Size());
        for (U i=0;i<Size();++i) {
            Call(0x7711a0,{0,0,P(&it)});
            Check(it!=head);
            Show(Word(it+16));
            Show(Word(it+24));
        }
        Check(it==Word(head));
    }
    void Erase(U index) {
        U head=db.raw[4],node=Word(head),result=0;
        while (index--) Call(0x770400,{0,0,P(&node)});
        Check(node!=head);
        Show(Word(node+16));
        Check(Call(0x7707c0,{},{db.Pools(),P(&result),node})==P(&result));
        Show(result!=head);
        if (result!=head) Show(Word(result+16));
    }
    void Insert(U index,U owner,U first,U second,U handle) {
        U value[]{first,second,0,0,handle};
        if (owner<4) Call(0x664000,{P(value+2),objects[owner].Obj()});
        Call(0x770dc0,{},{P(db.raw+11),db.raw[12]+20*index,P(value)});
        Call(0x76eb80,{0,P(value)});
        Check((db.raw[13]-db.raw[12])/20==handle+1);
    }
    void Copy(U index,U source) {
        U first=db.raw[12];
        Call(0x770dc0,{},{P(db.raw+11),first+20*index,first+20*source});
    }
    void Records() {
        U assigned[4]{};
        for (U p=db.raw[12];p<db.raw[13];p+=20) {
            U head=Word(p+8),i=0;
            while (i<4 && head!=objects[i].Obj()+4) ++i;
            if (i==4) Check(!head);
            else ++assigned[i];
            Show(Word(p));Show(Word(p+4));Show(i);Show(Word(p+16));
        }
        for (U i=0;i<4;++i) {
            U head=objects[i].Obj()+4,count=0;
            for (U p=Word(head);p;p=Word(p+4)) {
                Check(Word(p)==head && ++count<=assigned[i]);
                Check(p>=db.raw[12]+8 && p<db.raw[13] && (p-db.raw[12])%20==8);
            }
            Check(count==assigned[i]);
            Show(count);
        }
    }
};
} // namespace dbhelpers
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return dbhelpers::Run<dbhelpers::Original>(argc,argv);
}
