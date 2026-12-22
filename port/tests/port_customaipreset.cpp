#include "customaipreset_fixture.h"
#include "../src/moho/CustomAIMenu.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace customaipreset {
using namespace Moho;
using namespace Moho::UICustomAI;
struct Native {
    ScriptState vm;
    Host host;
    Native() {
        host.lua=vm.Get();
        Check(!vm.Run(setup,"@setup"));
    }
    void Test(Case t) {
        Menu menu{host};
        AIOption<OptionRanges> range;
        AIOption<OptionSelection> choice;
        AIOption<float> number;
        AIOption<std::string> str;
        ui::Element bar,labels[4];
        OptionControls controls[4];
        auto init=[&](auto& option,U kind) {
            option.SetType(ECustomAIType(kind));option.SetPreset(t.Enabled(kind));
            labels[kind].style.text="initial";
            controls[kind].value=labels+kind;
            option.controls=controls+kind;
        };
        init(range,0);init(choice,1);init(number,2);init(str,3);
        controls[0].bar=&bar;
        bar.style.fill=.4f;
        auto level=ECustomAIDiff(t.Difficulty());
        range.value.SetBounds(t.Low(),t.High());
        range.value.value=.25f;
        if (t.Have()) range.value.SetDefault(level,t.Range());
        for (U j=0;j<9;++j) choice.value.AddName(Item(j));
        choice.value.SetDefault(level,t.Index());
        number.defaults[level]=t.Numeric();
        str.defaults[level]=t.String();
        OptionCategory first,second;
        first.options={&number,&range};
        second.options={&choice,&str};
        AddCategory(menu.categories,first);AddCategory(menu.categories,second);
        menu.ApplyPreset(level);
        Check(!lua_gettop(host.lua));
        Check(!vm.Run("assert(calls=="+std::to_string(t.i+1)+")","@probe"));
        Dump(menu.difficulty,range.value.value,bar.style.fill,choice.value.selected,number.value,
             str.value,labels[0].style.text,labels[1].style.text,labels[2].style.text,labels[3].style.text);
    }
};
} // namespace customaipreset

int main(int argc,char** argv) { return customaipreset::Run<customaipreset::Native>(argc,argv); }