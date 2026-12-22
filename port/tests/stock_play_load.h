#pragma once
#include "../src/moho/SaveLoadPanel.h"
#include "stock_play_window.h"

namespace stockplay {
// The title screen uses the same PC file manager as the pause menu. No
// simulation is active yet. Only return the selected name to the launcher.
struct MenuLoad {
    using Panel=ui::SaveLoadPanel;
    Panel panel;
    bool initialized=false,twice=false;
    const ui::Element* hover=nullptr;
    const ui::Element* down=nullptr;
    int wheel=0;
    std::string file;

    bool Open(ui::ScenePainter& painter,lua_State* state) {
        if (!initialized) {
            if (!panel.Initialize(painter,state,width,height)) return false;
            initialized=true;
        }
        hover=down=nullptr;
        twice=false;
        wheel=0;
        return panel.Open(Panel::Mode::Load);
    }
    void Accept(Panel::Result result) {
        if (result.action==Panel::Action::None) return;
        if (result.action==Panel::Action::Load) file=std::move(result.name);
        hover=down=nullptr;
        panel.Close();
    }
    void Input(Window::Input e) {
        auto hit=[&] { return panel.Pick(short(LOWORD(e.point)),short(HIWORD(e.point))); };
        switch (e.type) {
        case WM_MOUSEMOVE:hover=hit();break;
        case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:
            twice=e.type==WM_LBUTTONDBLCLK;
            down=hover=hit();
            break;
        case WM_LBUTTONUP:
            hover=hit();
            if (hover && hover==down) Accept(panel.Click(*hover,twice));
            down=nullptr;
            break;
        case WM_MOUSELEAVE:hover=nullptr;break;
        case WM_CANCELMODE:case WM_KILLFOCUS:case WM_CAPTURECHANGED:
            twice=false;
            down=nullptr;
            break;
        case WM_MOUSEWHEEL:
            wheel+=short(HIWORD(e.key));
            panel.Scroll(-(wheel/WHEEL_DELTA));
            wheel%=WHEEL_DELTA;
            break;
        case WM_KEYDOWN:
            if ((e.key!=VK_RETURN && e.key!=VK_ESCAPE) || !(e.point&(1<<30)))
                Accept(panel.Key(unsigned(e.key)));
            break;
        }
    }
    bool Draw(PrimBatcher& batch,ui::ScenePainter& painter) {
        return panel.Draw(batch,painter,{width,height,hover,down,{},{}});
    }
};
} // namespace stockplay
