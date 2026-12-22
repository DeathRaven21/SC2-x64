#include "buildtemplate_fixture.h"
#include "../src/moho/BuildTemplate.h"

namespace buildtemplate {
struct Native {
    Moho::BuildTemplate view,copy;
    void Init(U n,U count,float width,float height) {
        view.mWidth=width;
        view.mHeight=height;
        for (U i=0;i<count;++i) {
            auto e=Item(n,i);
            view.Add({{e.p.x,e.p.y,e.p.z},e.id,e.name});
        }
    }
    void Copy() { copy=view; }
    void Report(const Moho::BuildTemplate& value) {
        const auto& v=value.mTemplate;
        Summary(U(v.size()),U(v.capacity()),v.IsInline(),value.mWidth,value.mHeight);
    }
    void Clear() {
        view.ClearTemplate();
        Report(view);
    }
    void Show() {
        Report(copy);
        for (const auto& e:copy.mTemplate)
            Row({e.offset.x,e.offset.y,e.offset.z},e.index,e.name.c_str());
    }
    void Release(U) {
        copy.mTemplate.ResetStorage();
        Report(copy);
    }
};
} // namespace buildtemplate
int main(int argc,char** argv) { return buildtemplate::Run<buildtemplate::Native>(argc,argv); }
