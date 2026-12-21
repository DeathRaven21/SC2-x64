#pragma once
#include "world_camera.h"
#include "../worldcategory_fixture.h"

namespace worldselect {
struct CategoryTest : Click {
    using Click::Click;
    CameraRegistry registry;
    static U MaskOf(U selected) {
        U mask=0,head=Word(selected+4);
        for (U pos=Word(head);pos!=head;Call(0x74dd60,{0,0,P(&pos)}))
            mask|=1u<<((Word(Word(pos+16)+0x1a0)&0xfffff)-12);
        return mask;
    }
    static void __thiscall Stop(U*) { Show(28); }
    static void __thiscall Focus(U*,U target,U seconds) {
        Show(30);Show(Word(target+0x1a8));Show(seconds);
    }
    static void __thiscall Follow(U*,U selected,U track,U distance,U seconds) {
        Show(34);Show(MaskOf(selected));Show(track&255);Show(distance);Show(seconds);
    }
    static void __thiscall FocusBox(U*,U* box,U seconds) {
        Show(38);for (U i=0;i<6;++i) Show(box[i]);Show(seconds);
    }
    static float __thiscall Distance(U*) { Show(50);return 32.5f; }
    void Prepare(U i) {
        vtCamera[10]=P(reinterpret_cast<void*>(Stop));
        vtCamera[12]=P(reinterpret_cast<void*>(Focus));
        vtCamera[13]=P(reinterpret_cast<void*>(Follow));
        vtCamera[14]=P(reinterpret_cast<void*>(FocusBox));
        vtCamera[20]=P(reinterpret_cast<void*>(Distance));
        for (U j=0;j<3;++j) Byte(units[j].Address()+0x292)=(i+j)%13==5;
        if (!i) {
            Word(0x18ca654)=P(ui.wrapper);
            Word(0x18ca63c)=0;
            console32::ExecuteCommand(categoryName);
            Word(0x18ca63c)=view.Address();
            Word(0x18ca654)=0;
            console32::ExecuteCommand(categoryName);
        }
        Call(0xc106e0,{0,0x18f4d14},{view.Address()});
    }
    void Select(const char* command,bool active) {
        registry.Bind(camera,active);
        console32::ExecuteCommand(command);
        Show(camera[1]);Show(MaskOf(Selection()));
    }
    void End() {
        // Clear cached weak references before releasing the session fixtures.
        Selected empty;
        Call(0xa8c3f0,{},{view.Address(),empty.Address(),1});
        Call(0xc10720,{0,0x18f4d14},{view.Address()});
        Click::End();
    }
};
} // namespace worldselect
