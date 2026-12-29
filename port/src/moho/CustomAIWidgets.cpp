#include "CustomAIMenu.h"
#include "UILabelLines.h"
#include "UISceneButton.h"

namespace Moho::UICustomAI {
namespace {
constexpr char directory[]="/textures/ui/common/pc/frontend/options/";
int Add(int a,int b) { return int(unsigned(a)+unsigned(b)); }

constexpr char arrows[]="/textures/ui/common/pc/frontend/common/arr_01_";
constexpr char selectSound[]="SC2/SC2/Interface/Options/snd_UI_PC_OPTIONS_Arrow_Select";
constexpr char hoverSound[]="SC2/SC2/Interface/Options/snd_UI_PC_OPTIONS_Arrow_Highlight";
void Textures(ui::Element& element,const std::string& name) {
    // 0xc386d0 and 0xc3ac40 pass u, o, w, d to 0xb102c0. The PC
    // draws the third argument on hover and the second while held.
    ui::SetButtonTextures(element,(name+"_u.dds").c_str(),(name+"_o.dds").c_str(),
                          (name+"_w.dds").c_str(),(name+"_d.dds").c_str(),{},{});
}
void Label(ui::Element& label,unsigned color=0xffffffff) {
    label.style.font="pc_button_font_3";
    label.style.color=color;
}
} // namespace

OptionControls* Menu::AddEdit(const std::string& key,int left,int top) {
    auto entry=std::make_unique<OptionControls>();
    entry->x=left;
    entry->y=top;
    auto& layers=entry->layers;
    const std::string suffix=key.c_str();
    entry->group=layers.Make(ui::Kind::Group,"group_select_"+suffix);
    entry->back=layers.Make(ui::Kind::Button,"back_string_"+suffix);
    entry->back->layout.centerX=1;
    entry->name=layers.Make(ui::Kind::Label,"name_string_"+suffix);
    entry->value=layers.Make(ui::Kind::Edit,"value_string_"+suffix);
    entry->back->SetParent(entry->group);
    entry->name->SetParent(entry->back);
    entry->value->SetParent(entry->back);
    Textures(*entry->back,std::string(directory)+"bar");
    const int right=Add(left,width),bottom=Add(top,height);
    entry->group->rect=entry->back->rect={left,top,right,bottom};
    entry->back->skipHit=true;
    entry->name->rect={Add(left,30),top,right,bottom};
    entry->value->rect={right,top,Add(right,height),bottom};
    Label(*entry->name);
    if (scene) layers.Attach(*scene);
    rows.push_back(std::move(entry));
    return rows.back().get();
}

OptionControls* Menu::AddSelection(const std::string& key,int left,int top) {
    auto entry=std::make_unique<OptionControls>();
    entry->x=left;
    entry->y=top;
    auto& layers=entry->layers;
    const std::string suffix=key.c_str();
    entry->group=layers.Make(ui::Kind::Group,"group_select_"+suffix);
    entry->back=layers.Make(ui::Kind::Button,"background_select_"+suffix);
    entry->back->layout.centerX=1;
    entry->name=layers.Make(ui::Kind::Label,"name_select_"+suffix);
    entry->track=layers.Make(ui::Kind::Button,"selection_select_"+suffix);
    entry->button=layers.Make(ui::Kind::Toggle,"arrow_select_"+suffix);
    entry->value=layers.Make(ui::Kind::Label,"selected_name_select_"+suffix);
    entry->back->SetParent(entry->group);
    for (auto* p:{entry->name,entry->track,entry->button,entry->value}) p->SetParent(entry->back);
    const int right=Add(left,width),bottom=Add(top,height);
    const int start=Add(left,30),arrow=Add(start,width/2),field=Add(arrow,height);
    entry->group->rect=entry->back->rect={left,top,right,bottom};
    entry->name->rect={start,top,arrow,bottom};
    entry->button->rect={arrow,top,field,bottom};
    entry->track->rect=entry->value->rect={field,top,Add(right,-30),bottom};
    entry->name->skipHit=entry->track->skipHit=entry->value->skipHit=true;
    Label(*entry->name,0xff96c8e6);
    Label(*entry->value,0xffffbf5a);
    entry->name->style.vertical=entry->value->style.vertical=1;
    entry->value->style.horizontal=1;

    const ui::Action openDropdown{"UICustomShowDropdown",{}};
    const ui::Action select{"PlaySound",selectSound};
    entry->button->AddActions(5,{openDropdown,select});
    entry->track->AddActions(5,{openDropdown,select});
    entry->button->AddActions(6,{openDropdown});
    entry->button->AddActions(2,{{"PlaySound",hoverSound}});
    for (unsigned i=0;i<4;++i)
        entry->back->style.textures[i]=std::string(directory)+"bar_u.dds";
    // SceneDraw uses three states per direction followed by both disabled states.
    const std::string prefix=arrows;
    unsigned n=0;
    for (auto* name:{"dn_u","dn_o","dn_w","up_u","up_o","up_w","dn_d","up_d"})
        entry->button->style.textures[n++]=prefix+name+".dds";
    if (host.clearHighlight) host.clearHighlight(*entry->button);
    int order=1021;
    for (auto* p:{entry->back,entry->name,entry->track,entry->button,entry->value}) p->order=order++;
    if (scene) layers.Attach(*scene);
    rows.push_back(std::move(entry));
    return rows.back().get();
}

OptionControls* Menu::AddRange(const std::string& key,int left,int top) {
    auto entry=std::make_unique<OptionControls>();
    auto& layers=entry->layers;
    const std::string suffix=key.c_str();
    entry->group=layers.Make(ui::Kind::Group,"group_range_"+suffix);
    entry->back=layers.Make(ui::Kind::Button,"back_range_"+suffix);
    entry->back->layout.centerX=1;
    entry->name=layers.Make(ui::Kind::Label,"name_range_"+suffix);
    entry->value=layers.Make(ui::Kind::Label,"value_range_"+suffix);
    entry->track=layers.Make(ui::Kind::Image,"backimg_range_"+suffix);
    entry->bar=layers.Make(ui::Kind::Bar,"status_range_"+suffix);
    entry->left=layers.Make(ui::Kind::Button,"leftarrow_range_"+suffix);
    entry->right=layers.Make(ui::Kind::Button,"rightarrow_range_"+suffix);
    entry->back->SetParent(entry->group);
    for (auto* p:{entry->name,entry->value,entry->bar}) p->SetParent(entry->back);
    for (auto* p:{entry->track,entry->left,entry->right}) p->SetParent(entry->bar);
    const int right=Add(left,width),bottom=Add(top,height);
    entry->back->rect={left,top,right,bottom};
    const int start=Add(left,30);
    entry->name->rect={start,top,Add(start,width/2),bottom};
    entry->name->style.font=entry->value->style.font="pc_button_font_1";
    entry->name->style.color=0xff96c8e6;
    entry->name->style.vertical=entry->value->style.vertical=1;
    entry->value->style.horizontal=2;
    entry->value->style.text="WWWW";
    // The original measures the placeholder before assigning the percentage.
    ui::LabelLines placeholder;
    placeholder.lines.push_back(entry->value->style.text);
    auto measure=[&]() {
        return placeholder.Width([&](const char* text) {
            return host.labelWidth?host.labelWidth(entry->value->style.font.c_str(),text):0.f;
        });
    };
    const int a=Add(left,width/2-measure()/2),b=Add(a,measure());
    entry->value->rect={a,top,b,bottom};
    const int lo=Add(b,height),hi=int(unsigned(right)-15-unsigned(height));
    entry->left->rect={b,top,lo,bottom};
    entry->right->rect={hi,top,Add(right,-15),bottom};
    entry->bar->rect={Add(lo,4),Add(top,height/4),Add(hi,-4),Add(bottom,-(height/4))};
    entry->track->rect={Add(lo,2),Add(top,height/6),Add(hi,-2),Add(bottom,-(height/6))};
    entry->name->skipHit=entry->value->skipHit=entry->track->skipHit=true;

    const ui::Action select{"PlaySound",selectSound};
    entry->bar->AddActions(1,{{"UICustomAISetRange","0"}});
    entry->bar->AddActions(5,{{"UICustomAISetRange","0"},select});
    for (auto* arrow:{entry->left,entry->right}) {
        arrow->AddActions(5,{{"UICustomAISetRange","1"},select});
        arrow->AddActions(2,{{"PlaySound",hoverSound}});
    }
    for (unsigned i=0;i<4;++i)
        entry->back->style.textures[i]=std::string(directory)+"bar_u.dds";
    entry->track->style.textures[0]=std::string(directory)+"statusbar_bg.dds";
    entry->bar->style.textures[0]=std::string(directory)+"statusbar.dds";
    entry->bar->style.fill=1.f;
    Textures(*entry->left,std::string(arrows)+"lf");
    Textures(*entry->right,std::string(arrows)+"rt");
    int order=901;
    for (auto* p:{entry->back,entry->name,entry->value,entry->track,
                  entry->bar,entry->left,entry->right}) p->order=order++;
    // The range group is a parent only. Its seven children participate in the scene.
    if (scene) layers.Attach(*scene,entry->group);
    rows.push_back(std::move(entry));
    return rows.back().get();
}
} // namespace Moho::UICustomAI
