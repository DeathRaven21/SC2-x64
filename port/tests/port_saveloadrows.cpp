#include "saveloadfiles_native.h"
#include "saveloadrows_fixture.h"
#include "../src/moho/SaveLoadRows.h"

namespace saveloadrows {
using namespace Moho;
struct Native : NativeServices {
    void Test() {
        Begin();
        SaveLoadMenuHost service;
        SaveLoadMenu owner(service);
        ui::Scene scene;
        ui::Element widgets[Count];
        for (int j=0;j<Count;++j) {
            auto& control=widgets[j];
            control.name=NameAt(j);
            control.visible=true;
            control.userData=41;
            if (j<N) {
                control.selectionIndex=j;
                control.buttonState=int((i+j)%3);
            }
            scene.AddLayer(control);
        }
        service.controller=Pad();
        service.load=[&](const char*,const char*) { return &scene; };
        service.setText=[](ui::Element& label,const std::string& value) { Label(label.name.c_str(),value.c_str()); };
        service.refresh=[](ui::Element& button) { Refresh(button.name.c_str()); };
        owner.Initialize();
        owner.Open(LoadMode(),Campaign(),false);
        Check(owner.HasSelection()==Pad());
        if (Pad()) owner.Select(widgets+Selected());
        owner.SetFirst(First());
        auto& list=owner.list;
        list.items={"previous"};
        list.selected=0;
        list.hover=3;
        list.first=4;
        service.refreshList=SaveLoadRows{files,[] { return suggestion; },[](const char* key) {
            Check(!std::strcmp(key,"save_active"));
            return color;
        }};
        service.refreshList(owner);
        ListState(owner.Total(),list.selected,list.first,list.hover);
        for (auto& text:list.items) std::printf(" (%s)",text.c_str());
        if (Pad()) {
            Check(!owner.HasSelection());
            owner.Select(nullptr);
            Check(!owner.Selection());
            for (int j=0;j<N;++j)
                RowState(widgets[j].visible,widgets[j].buttonState,widgets[j].userData,widgets[Keys+j].style.color);
            for (int j=3*N;j<Count;++j) if (j!=List) Check(!widgets[j].visible);
        }
    }
};
} // namespace saveloadrows
int main(int argc,char** argv) { return saveloadrows::Run<saveloadrows::Native>(argc,argv); }
