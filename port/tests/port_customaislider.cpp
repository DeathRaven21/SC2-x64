#include "customaiwidgets_native.h"
#include "../src/moho/UISceneButton.h"

namespace customaiwidgets {
struct Native : NativeScene {
    static void Arrow(ui::Element& item,const char* side) {
        const std::string path=std::string("/textures/ui/common/pc/frontend/common/arr_01_")+side;
        ui::SceneButton button;
        button.Initialize(item);
        auto& image=item.style.textures[8];
        Check(image==path+"_u.dds");
        button.SetState(item,1);
        Check(image==path+"_w.dds");
        button.SetState(item,2);
        Check(image==path+"_o.dds");
        button.SetState(item,1);
        Check(image==path+"_w.dds");
        button.SetState(item,0);
        item.enabled=false;
        button.Refresh(item);
        Check(image==path+"_d.dds");
        item.enabled=true;
        button.Refresh(item);
        Check(image==path+"_u.dds");
    }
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
        Arrow(*row->left,"lf");
        Arrow(*row->right,"rt");
        Release(row);
    }
};
} // namespace customaiwidgets

int main(int argc,char** argv) { return customaiwidgets::Run<customaiwidgets::Native>(argc,argv); }