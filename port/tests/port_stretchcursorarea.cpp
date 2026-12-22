#include "stretchcursorarea_fixture.h"
#include "ClientManager.h"
#include "StretchCursor.h"
#include "WorldViewPad.h"

namespace stretchcursor {
using namespace Moho;
struct NativeArea {
    struct Control final : CScriptObject {
        gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
        gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    };
    struct Manager final : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage&) override {}
    } client;
    CMarshaller send{client};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    UserWorldView world{orders};
    WorldOrderServices services;
    Control control;
    UserWorldInput input{world,services,control};
    UserUnit units[3];
    ReticleHost host;
    UIReticleManager m{host};
    NativeArea() {
        host.world=&input;
        orders.endCommandMode=[] {};
        services.sound={};
    }
    void Begin(BrushTrial t) {
        host.controller=t.Pad();
        host.input={t.Device() && t.A(),t.Device() && t.X(),false,t.Shift(),t.Trigger()};
        for (unsigned i=0;i<3;++i) {
            units[i].mId={i+1};
            units[i].mUnitVariable.mAttributes.mCommandCaps=t.Attackers()&(1u<<i)?RULEUCC_Attack:RULEUCC_Move;
            if (t.Selection()&(1u<<i)) view.selected.try_emplace(i,&units[i]);
            orders.highlighted.try_emplace(&units[i],&units[i]);
            m.painted.try_emplace(&units[i],&units[i]);
        }
        m.paint.selectColor=t.Color();
        m.paint.attackColor=~t.Color();
        m.paint.color=m.PaintColor(t.Color()^0xff00ff00u);
        input.areaSelection=true;
        input.pad.areaMode=1;
        WorldViewPad::held=2;
    }
    void Mode(U request) { m.SetArea(int(request)); }
    void Trace() {
        auto& rgba=m.paint.color;
        Brush(m.AreaMode(),input.areaSelection,WorldViewPad::held,unsigned(view.selected.size()),
              unsigned(orders.highlighted.size()),unsigned(m.painted.size()),
              {Bits(rgba[0]),Bits(rgba[1]),Bits(rgba[2]),Bits(rgba[3])});
    }
    void End() {
        m.painted.clear();view.selected.clear();
        for (auto& unit:units) Check(!static_cast<UserEntity&>(unit).mWeakHead);
    }
};
} // namespace stretchcursor
int main(int argc,char** argv) { return stretchcursor::Paint<stretchcursor::NativeArea>(argc,argv); }
