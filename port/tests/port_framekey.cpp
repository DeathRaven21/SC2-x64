#include "mauiframe_native.h"
#include "framekey_fixture.h"
#include "../src/moho/MauiKeyCode.h"
#include "../src/moho/MauiInputCapture.h"

namespace mauitest {
struct Native : FrameRoot {
    MauiKeyInput keys;
    Native() {
        keys.windows={{1,2}};
        keys.foreground=1;
        keys.keyState=[](int){ return std::int16_t(-1); };
    }
    bool Submit(KeySample sample) {
        auto* label=frame->Next(frame.get());
        Check(label);
        MauiSceneTarget target;
        target.handle=[&](const MauiEvent& e) {
            SceneKey(e.type,Bits(e.x),Bits(e.y),e.keyCode,e.rawKeyCode,e.modifiers,e.button,e.control.Get()!=nullptr);
            return sample.Consume();
        };
        target.onKeyboardFocusChange=[](){ std::printf("K%u ",MAUI_SceneKeyboardFocus()!=nullptr); };
        auto* focus=sample.Focus()?label:nullptr;
        auto* scene=sample.Scene()?&target:nullptr;
        MAUI_SetKeyboardFocus(focus,false);
        MAUI_SetSceneKeyboardFocus(scene,sample.Block());
        Check(MAUI_KeyboardFocus()==focus && MAUI_SceneKeyboardFocus()==scene);
        Check(keys.IsKeyDown(65)==!((focus || scene) && sample.Block()));
        if (sample.Scene() && sample.i%5==0) MAUI_SetSceneKeyboardFocus(scene,sample.Block());
        if (sample.Capture()) MAUI_InputCaptures().Add(sample.Expired()?nullptr:frame.get());
        auto& input=frame->Input();
        input.disabled=sample.Disabled();
        MauiKeyEvent e{EMauiEventType(sample.Type()),sample.Key(),sample.Raw(),
                       sample.Shift(),sample.Control(),sample.Alt(),sample.Skipped()};
        input.HandleKey(e);
        MAUI_InputCaptures().Clear();
        MAUI_SetSceneKeyboardFocus(nullptr,true);
        MAUI_SetKeyboardFocus(nullptr,true);
        input.disabled=false;
        return e.skipped;
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::FrameKeyCases<mauitest::Native>(argc,argv); }
