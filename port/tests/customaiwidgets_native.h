#pragma once
#include "customaiwidgets_fixture.h"
#include "../src/moho/CustomAIMenu.h"

namespace customaiwidgets {
using namespace Moho;
using namespace Moho::UICustomAI;
struct NativeScene {
    Host host;
    ui::Scene scene;
    Menu menu{host};
    NativeScene() { menu.scene=&scene; }
    void Setup(Case t) {
        menu.width=t.Width();
        menu.height=t.Height();
    }
    int Find(const ui::Element* item) {
        if (!item) return -1;
        auto& layers=scene.Layers();
        auto pos=std::find(layers.begin(),layers.end(),item);
        return pos==layers.end()?-2:int(pos-layers.begin());
    }
    void Trace(ui::Element* item) {
        U type=0;
        switch (item->kind) {
        case ui::Kind::Image:type=2;break;
        case ui::Kind::Bar:type=17;break;
        case ui::Kind::Group:type=3;break;
        case ui::Kind::Button:type=7;break;
        case ui::Kind::Toggle:type=8;break;
        case ui::Kind::Label:type=6;break;
        case ui::Kind::Edit:type=13;break;
        default:Check(false);
        }
        auto r=item->rect;
        Layer(type,item->name,Find(static_cast<ui::Element*>(item->parent)),U(item->children.size()),
              item->order,item->visible,item->skipHit,r.x0,r.y0,r.x1,r.y1);
        if (type==2) Text(item->style.textures[0]);
        if (type==17) {
            Text(item->style.textures[0]);
            Word(floats::Bits(item->style.fill));Word(floats::Bits(item->style.barStep));
            Word(item->style.barDirection);Word(item->style.barAdjustUV);
            Word(menu.rows.front()->barActive);
        }
        if (type==6) {
            Label(item->style.font,item->style.text,item->style.color);
            Word(item->style.horizontal);
            Word(item->style.vertical);
        }
        // The original probe reads the four sequential strings at +0xa0.
        // Packed scenes index them by visual state instead (0xb10000).
        if (type==7) for (U i:{0u,2u,1u,3u}) Text(item->style.textures[i]);
        if (type==8) {
            Word(item->checked);
            for (U i=0;i<8;++i) Text(item->style.textures[i]);
        }
        Word(U(item->events.size()));
        for (auto& [code,actions]:item->events) {
            Word(code);
            for (auto& action:actions) {
                Text(action.name);
                Text(action.argument);
            }
        }
    }
    void Release(OptionControls* row) {
        Check(menu.rows.size()==1 && menu.rows.front().get()==row);
        menu.rows.clear();
        Check(scene.Layers().empty());
    }
};
} // namespace customaiwidgets