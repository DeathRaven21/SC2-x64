#pragma once
#include "mauitext_native.h"
#include "mauiframe_fixture.h"
#include "../src/moho/MauiFrame.h"
#include "../src/moho/MauiFrameInput.h"
#include "../src/moho/Joystick.h"

namespace mauitest {
struct FrameRoot : maui64::State {
    MauiControlLua owner{vm.Get()};
    std::shared_ptr<CMauiFrame> frame;
    FrameRoot() {
        MAUI_RegisterTextMethods(vm.Get());
        MAUI_RegisterFrameMethods(vm.Get());
    }
    void Open(U i) {
        if (i%8==0) {
            Run("fail=true");
            Check(!MAUI_CreateFrame(vm.Get()) && !lua_gettop(vm.Get()));
            Run("fail=false");
        }
        frame=MAUI_CreateFrame(vm.Get());
        if (i%8==2) {
            auto old=std::move(frame);
            frame=MAUI_CreateFrame(vm.Get());
            old->Destroy();
        }
        Check(frame && frame->mRootFrame==frame.get() && frame.use_count()==1);
        Check(Joystick::Get().Mapper() && Joystick::Get().HandlerOwner()==&frame->Input());
        auto ref=frame->GetDerivedObjectRef();
        Check(ref.mType==frame->GetClass());
        Check(Bits(frame->GetTopmostDepth())==0xff800000u);
        Check(frame->GetTargetHead()==0);
        frame->SetTargetHead(int(i));
        Check(frame->GetTargetHead()==int(i));
        frame->SetTargetHead(0);
        frame->SetSize(i+300,i+500);
        if (i%8==0) {
            Check(&frame->Input().Frame()==frame.get());
            Check(!MauiFrameInput::HoveredControl() && !MauiFrameInput::HoveredScene());
            frame->Input().capture=[](bool active) { std::puts(active ? "capture":"release"); };
            for (bool active:{false,true,true,false,false}) {
                frame->CapturePointer(active);
                Check(MauiFrameInput::HasCapture()==active);
            }
        }
        std::weak_ptr<CMauiFrame> weak;
        std::shared_ptr<CMauiFrame> copy;
        weak=frame;
        weak=frame;
        copy=std::shared_ptr<CMauiFrame>(weak);
        Check(copy==frame && copy.use_count()==2);
        copy.reset();
        copy=frame;
        Check(frame.use_count()==2);
        copy.reset();
        weak.reset();
        Check(frame.use_count()==1);
    }
    void Update(float seconds) {
        frame->OnFrame(seconds);
        Check(frame.use_count()==1);
    }
    void End() {
        frame->Destroy();
        frame.reset();
        Check(!Joystick::Get().Mapper() && !Joystick::Get().HandlerOwner());
    }
};
} // namespace mauitest
