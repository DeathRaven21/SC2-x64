#include "maui_text.h"
#include "../mauiinputlua_fixture.h"

namespace mauitest {
struct Original : TextRoot {
    Original() {
        for (U form:{0x18ecd80,0x18ecd5c})
            Call(Slot(form,0),{0,form},{P(vm.wrapper)});
    }
    void Append(bool value) { Byte(0x18ca544)=value; }
    bool Disabled() { return Byte(0x18ca543)!=0; }
    U Tag() {
        U value[5]{};
        Global(value,"hash");
        Check(value[1]==2);
        U token=value[2];
        Release(value);
        return token;
    }
    void CloseControls() {
        child=Call(0x983d70,{0,P(root),P(root)});
        Check(child && Word(child)==0x1391804);
        End();
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    mauitest::PrepareText();
    for (unsigned fn=0x1087430;fn<=0x10874d0;fn+=16) Call(fn);
    mauitest::Check(bvser32::Word(0x1528288)==0x18ecd80);
    mauitest::Check(bvser32::Word(0x1528298)==0x18ecd38);
    int result=mauitest::InputLuaCases<mauitest::Original>(argc,argv);
    Call(0x10b9d70);
    mauitest::FinishText();
    return result;
}
