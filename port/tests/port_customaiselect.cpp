#include "customaiwidgets_native.h"

namespace customaiwidgets {
struct Native : NativeScene {
    void Test(Case t) {
        Setup(t);
        int resets=0;
        host.clearHighlight=[&](auto& button) {
            Check(button.kind==ui::Kind::Toggle && !button.checked);
            ++resets;
        };
        auto* row=menu.AddSelection(t.Title(),t.Left(),t.Top());
        Check(row->x==t.Left() && row->y==t.Top() && scene.Layers().size()==6 && resets==1);
        int i=0;
        for (auto* node:{row->group,row->back,row->name,row->track,row->button,row->value}) {
            Check(Find(node)==i++);
            Trace(node);
        }
        Release(row);
    }
};
} // namespace customaiwidgets

int main(int argc,char** argv) { return customaiwidgets::Run<customaiwidgets::Native>(argc,argv); }