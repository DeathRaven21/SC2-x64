#include "saveloadfiles_native.h"
#include "saveloadinput_fixture.h"
#include "../src/moho/SaveLoadInput.h"
#include "../src/moho/SaveLoadRows.h"

namespace saveloadinput {
using namespace Moho;
struct Native : NativeServices {
    ui::Scene scene;
    ui::Element group,button[9],label[9],edit,list;
    SaveLoadMenuHost service;
    SaveLoadMenu owner{service};
    SaveLoadInput input{owner,files,{},{},{},{}};
    Native() {
        Begin();
        Check(!state.Run(Script(),"@scenario"));
        files.account={};
        service.load=[this](const char*,const char*) { return &scene; };
        owner.Initialize();
        owner.Open(i&1,Campaign(),false);
        rows.clear();
        for (int j=0;j<Total();++j) rows[Profile()].push_back(std::to_string(j)+"."+Suffix());
        SaveLoadRows{files,{},{}}(owner);
        Check(owner.Total()==Total());
        service.refresh=[this](ui::Element& b) { Refreshed(int(&b-button),b.buttonState); };
        service.refreshList=[](SaveLoadMenu&) { Populate(); };
        service.editFocus=[](ui::Element&,bool show) { Check(!show);Close(); };
        for (int j=0;j<9;++j) {
            auto& node=button[j];
            node.name=NameAt(j);
            node.kind=ui::Kind::Button;
            node.selectionIndex=j;
            node.userData=Enabled()?j:-1;
            node.rect={0,j*25,100,j*25+20};
            node.visible=true;
            node.parent=&group;
            group.children.push_back(&node);
            label[j].name=KeyAt(j);
            label[j].style.text=LabelAt(j);
            scene.AddLayer(node);
            scene.AddLayer(label[j]);
        }
        edit.name="edit_name";
        edit.kind=ui::Kind::Edit;
        edit.style.text="original filename";
        scene.AddLayer(edit);
        list.name="lb_manager";
        list.kind=ui::Kind::List;
        scene.AddLayer(list);
        owner.list.items.assign(choices,choices+3);
        owner.list.selected=int(i%6)-2;
        if (HasWorld()) input.scenario=[this] {
            auto* L=state.Get();
            lua_getglobal(L,"scenario");
            LuaObject info(L,-1);
            lua_pop(L,1);
            return info;
        };
        input.save=[](const std::string& text) { Action("save",text); };
        input.load=[](const std::string& text) { Action("load",text); };
        input.erase=[](const std::string& text) { Action("erase",text); };
    }
    void Pick(int row,int first) {
        auto refresh=std::move(service.refresh);
        service.refresh={};
        int values[9];
        for (int j=0;j<9;++j) values[j]=button[j].buttonState;
        owner.Select(button+row);
        for (int j=0;j<9;++j) button[j].buttonState=values[j];
        service.refresh=std::move(refresh);
        owner.SetFirst(first);
    }
    std::string Suggest() { return input.Suggest(); }
    std::string Key(bool existing) { return input.Key(existing); }
    void Send(U action,U key,U type=0,U b=0,U axis=0,int vertical=0,int y=0) {
        MauiEvent event;
        event.type=EMauiEventType(type);
        event.keyCode=int(key);
        event.button=EMauiJoystickButton(b);
        event.axis=EMauiJoystickAxis(axis);
        event.joystickY=std::int16_t(vertical);
        event.sampleY=std::int16_t(y);
        Check(input.Dispatch(SaveLoadAction(action),event));
    }
    void Dump() {
        State(int(owner.Selection()-button),owner.First(),edit.style.text,owner.Name());
    }
    void Finish() {
        auto* L=state.Get();
        Check(!lua_gettop(L));
        lua_getglobal(L,"result");
        std::printf(" %s\n",lua_tostring(L,-1));
        lua_pop(L,1);
    }
};
} // namespace saveloadinput
int main(int argc,char** argv) { return saveloadinput::Run<saveloadinput::Native>(argc,argv); }
