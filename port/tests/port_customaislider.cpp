#include "customaiwidgets_native.h"

namespace customaiwidgets {
struct Native : NativeScene {
    void Test(Case t) {
        Setup(t);
        unsigned measures=0;
        host.labelWidth=[&](const char* font,const char* text) {
            Check(std::strcmp(font,"pc_button_font_1")==0 && std::strcmp(text,"WWWW")==0);
            ++measures;
            return t.Measure();
        };
        auto* row=menu.AddRange(t.Title(),t.Left(),t.Top());
        Check(scene.Layers().size()==7 && measures==2 && Find(row->group)==-2);
        Trace(row->group);
        int i=0;
        for (auto* node:{row->back,row->name,row->value,row->track,row->bar,row->left,row->right}) {
            Check(Find(node)==i++);
            Trace(node);
        }
        Release(row);
    }
};
} // namespace customaiwidgets

int main(int argc,char** argv) { return customaiwidgets::Run<customaiwidgets::Native>(argc,argv); }