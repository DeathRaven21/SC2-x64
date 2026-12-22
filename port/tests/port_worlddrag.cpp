#include "worldclick_native.h"
#include "worlddrag_fixture.h"
#include "../src/moho/SelectionPass.h"
#include "../src/moho/Camera.h"
#include "../src/moho/DrawBounds.h"
#include "../src/moho/UnitBlueprint.h"

namespace worldselect {
struct Drag : Click {
    using Click::Click;
    draw::SelectionPass pass;
    draw::Camera cam;
    draw::Box3f box[3];
    bool visibleBox[3]{},captured=false;
    void Init(const DragPlan& p) {
        SetCamera(cam,p.n);
        for (U j=0;j<3;++j) {
            auto* bp=units[j].mBlueprint->AsUnit();
            bp->mGeneral.mSelectionPriority=p.Priority(j);
            bp->mSelectionMeshScaleX=p.Scale(j,0);
            bp->mSelectionMeshScaleY=p.Scale(j,1);
            bp->mSelectionMeshScaleZ=p.Scale(j,2);
            visibleBox[j]=p.Visual(j);
            float raw[15];
            p.Box(raw,j);
            std::memcpy(box+j,raw,sizeof raw);
        }
        input.selection.camera=&cam;
        input.selection.bounds=[this](const UserUnit& u,draw::Box3f& out) {
            auto j=&u-units;
            out=box[j];
            return visibleBox[j];
        };
        input.selection.capturePointer=[this](bool on) {
            VerifyInput(captured!=on);
            captured=on;
        };
        point.position=view.cursor;
        if (p.n%4<3) point.target.Set(units+p.n%4);
    }
    void Display(const UserSelection& s) {
        U mask=0;
        for (U j=0;j<3;++j) if (s.count(units+j)) mask|=1u<<j;
        Show(mask);Show(s.size());
    }
    MauiEvent Event(EMauiEventType type,Pixel p,unsigned mods=0) {
        MauiEvent e;
        e.type=type;e.x=p.x;e.y=p.y;e.modifiers=mods;e.keyCode=1;
        return e;
    }
    void BeginDrag(Pixel p) {
        point.feedback={p.x,p.y,0};
        input.BeginSelection(Event(MET_ButtonPress,p),point);
        auto* d=input.SelectionDrag();
        VerifyInput(captured && d && input.SelectionKey()==1);
        Show(AsBits(d->Origin().x));Show(AsBits(d->Origin().z));
        VerifyInput(&pass.Additional(orders)==&d->Highlights());
        Display(pass.Additional(orders));
    }
    void Update(Pixel p) {
        VerifyInput(input.Handle(Event(MET_MouseMotion,p),point));
        auto* d=input.SelectionDrag();
        Show(d->Dragging());
        VerifyInput(&pass.Additional(orders)==&d->Highlights());
        Display(pass.Additional(orders));
    }
    void Cancel() {
        input.CancelSelection();
        VerifyInput(&pass.Additional(orders)==&pass.additional);
        VerifyInput(!captured && !input.SelectionDrag() && !input.SelectionKey());
    }
    void Release(Pixel p,U mods) {
        VerifyInput(input.Handle(Event(MET_ButtonRelease,p,mods),point));
        VerifyInput(!captured && !input.SelectionDrag());
        Display(orders.Selected());
    }
    void Pad(bool consume) {
        services.controller=true;
        input.selection.routeControl=[consume](const MauiEvent&){ Show(0xdd);return consume; };
        BeginDrag({300,100});
        Update({600,200});
        auto e=Event(MET_JoystickButtonRelease,{640,240},0x200);
        e.button=EMJB_A;e.control.Set(&widget);
        VerifyInput(input.Handle(e,point));
        Display(orders.Selected());
        services.controller=false;
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::clickUnits,[](auto rules,unsigned n) {
        worldselect::Drags<worldselect::Drag>(rules,n);
    });
}
