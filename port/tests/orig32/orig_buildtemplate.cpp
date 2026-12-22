#include "statvalues.h"
#include "../buildtemplate_fixture.h"

namespace buildtemplate {
struct Record { Point p; U id; stats32::Text name; };
static_assert(sizeof(Record)==44);
struct Entries {
    Record *first,*last,*cap,*local;
    Record data[16];
};
static_assert(sizeof(Entries)==0x2d0);
struct Original {
    struct View { U pad[0x108/4]; Entries entries; float width,height; };
    View view{};
    Entries copy{};
    float width{},height{};
    void Init(U n,U count,float w,float h) {
        view.width=w;
        view.height=h;
        auto& v=view.entries;
        v.local=v.data;
        v.first=v.local;
        v.cap=v.first+16;
        if (count>16) {
            std::memcpy(v.local,&v.cap,4);
            v.first=static_cast<Record*>(std::calloc(count,sizeof(Record)));
            v.cap=v.first+count;
        }
        v.last=v.first+count;
        for (U i=0;i<count;++i) {
            auto e=Item(n,i);
            v.first[i].p=e.p;
            v.first[i].id=e.id;
            stats32::Init(v.first[i].name,e.name.c_str());
        }
    }
    void Copy() {
        Check(Call(0xa8cdf0,{P(&view),P(&width),0,0,P(&copy)},{P(&height)})==P(&copy));
    }
    static void Report(const Entries& v,float w,float h) {
        Summary(U(v.last-v.first),U(v.cap-v.first),v.first==v.local,w,h);
    }
    void Clear() {
        Call(0xa8cd90,{0,0,0,0,P(&view)});
        Report(view.entries,view.width,view.height);
    }
    void Show() {
        Report(copy,width,height);
        for (auto p=copy.first;p!=copy.last;++p) Row(p->p,p->id,p->name.c_str());
    }
    void Release(U mode) {
        constexpr U fn[]{0xa23040,0xa230b0,0xa230e0};
        Call(fn[mode],{0,0,0,0,P(&copy)});
        Report(copy,width,height);
    }
};
} // namespace buildtemplate
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return buildtemplate::Run<buildtemplate::Original>(argc,argv);
}
