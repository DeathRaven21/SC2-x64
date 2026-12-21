#pragma once
#include "worldclick_native.h"
#include "worldcategory_fixture.h"
#include "../src/moho/SelectionConsole.h"

namespace worldselect {
struct CategoryTest : Click,WorldCamera {
    using Click::Click;
    Console console;
    SelectionConsole commandsForView{console,view};
    void Orbit(float,float) override { std::abort(); }
    void Adjust(float) override { std::abort(); }
    void Pan(float,float) override { std::abort(); }
    void Reset() override { std::abort(); }
    void SetPointer(float,float) override { std::abort(); }
    void Zoom(float) override { std::abort(); }
    void SetStickStrength(float) override { std::abort(); }
    void CapturePointer(bool) override { std::abort(); }
    static void Float(float v) {
        U bits;
        std::memcpy(&bits,&v,sizeof bits);
        Show(bits);
    }
    U MaskOf(const UserSelection& s) const {
        U mask=0;
        for (U j=0;j<3;++j) if (s.count(units+j)) mask|=1u<<j;
        return mask;
    }
    void StopTracking() override { Show(28); }
    void FocusEntity(UserEntity* target,float seconds) override {
        Show(30);Show(target->mId.value);Float(seconds);
    }
    void FocusSelection(const UserSelection& selected,bool track,float distance,float seconds) override {
        Show(34);Show(MaskOf(selected));Show(track);Float(distance);Float(seconds);
    }
    void FocusBounds(const gpg::AxisAlignedBox& b,float seconds) override {
        Show(38);
        for (auto p:{b.low,b.high}) for (int k=0;k<3;++k) Float(p[k]);
        Float(seconds);
    }
    float Distance() const override { Show(50);return 32.5f; }
    void Prepare(U i) {
        for (U j=0;j<3;++j) units[j].mUnitVariable.mFlags68[2]=(i+j)%13==5;
        if (!i) console.Execute(categoryName);
        view.session=&driver;
        if (!i) console.Execute(categoryName);
    }
    void Select(const char* command,bool active) {
        input.camera=active ? this : nullptr;
        if (active) input.selection.visibleEntities=[this]{ ++calls;return visible; };
        else input.selection.visibleEntities={};
        console.Execute(command);
        Show(calls);Show(MaskOf(orders.Selected()));
    }
};
} // namespace worldselect
