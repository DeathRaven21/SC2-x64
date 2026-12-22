#include "CustomAIMenu.h"
#include "Localization.h"
#include "LuaDiagnostic.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "UIStatusBar.h"
#include "gpg/Str.h"
extern "C" {
#include <lua.h>
}

namespace Moho::UICustomAI {
namespace {
LuaObject At(const LuaObject& table,int key) {
    auto* state=table.State();
    if (!table.Push()) return {};
    if (!lua_istable(state,-1)) {
        lua_pop(state,1);
        return {};
    }
    lua_rawgeti(state,-1,key);
    LuaObject value(state,-1);
    lua_pop(state,2);
    return value;
}

std::string Text(const LuaObject& value) {
    if (!value.Push()) return {};
    auto* state=value.State();
    auto* text=lua_tostring(state,-1);
    std::string result=text?text:"";
    lua_pop(state,1);
    return result;
}
bool Boolean(const LuaObject& value) {
    if (!value.Push()) return false;
    bool result=LuaArgument(value.State(),-1).ToBoolean();
    lua_pop(value.State(),1);
    return result;
}
float Number(const LuaObject& value) {
    if (!value.Push()) return 0;
    float result=LuaArgument(value.State(),-1).ToNumber();
    lua_pop(value.State(),1);
    return result;
}
int Integer(const LuaObject& value) {
    if (!value.Push()) return 0;
    int result=LuaArgument(value.State(),-1).ToInteger();
    lua_pop(value.State(),1);
    return result;
}

template<class T>
AIOption<T>& NewOption(Menu& menu,const LuaObject& source,ECustomAIType kind) {
    auto entry=std::make_unique<AIOption<T>>();
    auto& result=*entry;
    menu.records.push_back(std::move(entry));
    auto request=LuaRawField(source,"reloadrequest");
    if (!LuaIsNil(request)) {
        result.reloadRequest=Text(request);
        if constexpr (std::is_same_v<T,OptionSelection>)
            result.changed=LOC(menu.host.lua,Text(LuaRawField(source,"changed")).c_str());
        menu.index.ByRequest(result.reloadRequest)=&result;
    }
    result.key=Text(LuaRawField(source,"key"));
    result.name=Text(LuaRawField(source,"name"));
    result.SetPreset(Boolean(LuaRawField(source,"preset")));
    result.SetType(kind);
    return result;
}

template<class T>
void ShowOption(Menu& menu,AIOption<T>& item,OptionControls* controls) {
    item.controls=controls;
    controls->name->style.text=LOC(menu.host.lua,item.name.c_str());
    controls->back->SetVisible(true);
}

template<class T>
void Edit(Menu& menu,const LuaObject& source,ECustomAIType type,OptionList& list) {
    auto& item=NewOption<T>(menu,source,type);
    auto defaults=LuaRawField(source,"default");
    auto read=[&](int level) {
        if constexpr (std::is_same_v<T,float>) return Number(At(defaults,level));
        else return Text(At(defaults,level));
    };
    for (int level=1;level<=4;++level) item.defaults[ECustomAIDiff(level)]=read(level);
    item.Set(read(menu.difficulty));
    ShowOption(menu,item,menu.AddEdit(item.name,menu.x,menu.y));
    AddOption(list,&item);
}
} // namespace

void Menu::LoadDefinitions(ECustomAIDiff level) {
    difficulty=level;
    if (!host.lua) return;
    RegisterEnums();
    auto definitions=LuaImportedField(host.lua,"/lua/ui/lobby/aitypes.lua","aioptions");
    for (LuaTableIterator it(definitions);it;++it) {
        auto title=LuaRawField(it.Value(),"catname");
        bool named=!LuaIsNil(title);
        OptionCategory category;
        if (named) {
            category.name=Text(title);
            y=int(unsigned(y)+12);
            category.controls=AddHeading(category.name,group,x,y);
            y=int(unsigned(y)+29);
        }
        auto& entries=named?category.options:options;
        auto items=named?At(it.Value(),1):it.Value();
        for (LuaTableIterator row(items);row;++row) {
            const auto& source=row.Value();
            ECustomAIType type{};
            LuaSetEnum(host.lua,gpg::REF_Make(&type),Text(LuaRawField(source,"type")).c_str());
            switch (int(type)) {
            case ECAIT_Range: {
                auto bounds=LuaRawField(source,"selections");
                auto defaults=LuaRawField(source,"default");
                auto& item=NewOption<OptionRanges>(*this,source,type);
                auto& range=item.value;
                for (int n=1;n<=4;++n) range.SetDefault(ECustomAIDiff(n),Number(At(defaults,n)));
                range.SetBounds(Number(At(bounds,1)),Number(At(bounds,2)));
                range.Set(Number(At(defaults,level)));
                auto* controls=AddRange(item.name,x,y);
                ShowOption(*this,item,controls);
                float span=range.maximum-range.minimum;
                if (span==0.f) return;
                ui::UIStatusBar bar;
                bar.SetValue((range.value-range.minimum)/span);
                controls->bar->style.fill=bar.fill;
                controls->value->style.text=gpg::STR_Printf("%.0f%%",double(range.value)*100.);
                AddOption(entries,&item);
                for (auto* p:{controls->left,controls->right,controls->bar}) index.ByElement(p)=&item;
                break;
            }
            case ECAIT_Selection: {
                auto defaults=LuaRawField(source,"default");
                int initial=Integer(At(defaults,level));
                auto& item=NewOption<OptionSelection>(*this,source,type);
                auto& selection=item.value;
                for (int n=1;n<=4;++n) selection.SetDefault(ECustomAIDiff(n),Integer(At(defaults,n)));
                auto choices=LuaRawField(source,"selections");
                auto keys=LuaRawField(source,"selectionkeys");
                for (LuaTableIterator name(choices);name;++name)
                    selection.AddName(LOC(host.lua,Text(name.Value()).c_str()));
                for (LuaTableIterator value(keys);value;++value) selection.AddValue(Text(value.Value()));
                selection.Select(LOC(host.lua,Text(At(choices,initial)).c_str()));
                auto* controls=AddSelection(item.name,x,y);
                ShowOption(*this,item,controls);
                controls->value->style.text=selection.Selected();
                AddOption(entries,&item);
                index.ByElement(controls->button)=&item;
                index.ByElement(controls->track)=&item;
                break;
            }
            case 2:Edit<float>(*this,source,type,entries);break;
            case ECAIT_String:Edit<std::string>(*this,source,type,entries);break;
            default:continue;
            }
            y=int(unsigned(y)+unsigned(height)+5);
        }
        if (named && !entries.empty()) AddCategory(categories,category);
    }
}

void Menu::ClearDefinitions() {
    for (auto& category:categories) {
        RemoveControls(category.options);
        RemoveHeading(category.controls);
    }
    RemoveControls(options);
    categories.clear();
    options.clear();
    index.Clear();
    records.clear();
}
} // namespace Moho::UICustomAI