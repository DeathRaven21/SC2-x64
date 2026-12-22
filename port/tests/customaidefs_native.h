#pragma once
#include "customaidefs_fixture.h"
#include "customaiwidgets_native.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace customaidefs {
using namespace Moho;
using namespace Moho::UICustomAI;

struct NativeDefs : customaiwidgets::NativeScene {
    ScriptState vm;
    ui::Element parent,popup,list;
    NativeDefs() {
        host.lua=vm.Get();
        menu.group=&parent;
        menu.background=&popup;
        menu.dropdown=&list;
        menu.initialized=true;
        Check(!vm.Run(setup,"@options"));
    }
    void Setup(Case t) {
        customaiwidgets::NativeScene::Setup(t);
        menu.x=t.Left();menu.y=t.Top();
        host.labelWidth=[t](const char*,const char*) { return t.Measure(); };
        Check(!vm.Run(t.Init().c_str(),"@case"));
    }
    template<class T>
    static void OptionData(const AIOption<T>& item) {
        State(item.type,item.preset,0,item.controls!=nullptr);
        Text(item.name);Text(item.key);Text(item.reloadRequest);Text(item.changed);
        auto& data=item.value;
        if constexpr (std::is_same_v<T,OptionRanges>) {
            for (float f:{data.minimum,data.maximum,data.value,item.controls->bar->style.fill}) Word(floats::Bits(f));
            for (auto& [level,value]:data.defaults) {Word(level);Word(floats::Bits(value));}
        } else if constexpr (std::is_same_v<T,OptionSelection>) {
            Text(data.selected);
            for (auto& name:data.names) Text(name);
            for (auto& key:data.values) Text(key);
            for (auto& [level,value]:data.defaults) {Word(level);Word(value);}
        } else if constexpr (std::is_same_v<T,float>) {
            Word(floats::Bits(data));
            for (auto& [level,value]:item.defaults) {Word(level);Word(floats::Bits(value));}
        } else {
            Text(data);
            for (auto& [level,value]:item.defaults) {Word(level);Text(value);}
        }
    }
    static void DumpItems(const OptionList& entries) {
        for (auto* base:entries) switch (int(base->type)) {
        case ECAIT_Range:OptionData(static_cast<AIOption<OptionRanges>&>(*base));break;
        case ECAIT_Selection:OptionData(static_cast<AIOption<OptionSelection>&>(*base));break;
        case 2:OptionData(static_cast<AIOption<float>&>(*base));break;
        case ECAIT_String:OptionData(static_cast<AIOption<std::string>&>(*base));break;
        default:Check(false);
        }
    }
    void Dump() {
        Counts(menu.difficulty,menu.x,menu.y,U(menu.categories.size()),U(menu.options.size()),
               U(scene.Layers().size()),U(menu.index.elements.size()),U(menu.index.requests.size()));
        for (const auto& category:menu.categories) {Text(category.name);DumpItems(category.options);}
        DumpItems(menu.options);
        OptionList ordered;
        for (auto& category:menu.categories)
            ordered.insert(ordered.end(),category.options.begin(),category.options.end());
        ordered.insert(ordered.end(),menu.options.begin(),menu.options.end());
        for (auto& [key,value]:menu.index.requests) {
            Text(key);Word(U(std::find(ordered.begin(),ordered.end(),value)-ordered.begin()));
        }
        for (auto* item:scene.Layers()) {
            Text(item->name);
            auto r=item->rect;
            for (int n:{r.x0,r.x1,r.y0,r.y1}) Word(n);
            auto* associated=menu.index.Find(item);
            Word(associated?1+U(std::find(ordered.begin(),ordered.end(),associated)-ordered.begin()):0);
            if (item->kind==ui::Kind::Label) Text(item->style.text);
        }
    }
    void Clear() {
        menu.ClearDefinitions();
        Check(scene.Layers().empty() && parent.children.empty() && !lua_gettop(host.lua));
        Check(menu.records.empty() && menu.headings.empty() && menu.rows.empty());
    }
};
} // namespace customaidefs