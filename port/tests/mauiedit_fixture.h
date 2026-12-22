#pragma once
#include "maui_host.h"

namespace mauitest {
inline bool dump=false;

template<class Host> int EditCases(int argc,char** argv) {
    U n=argc>1 ? std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        Host e;
        e.Build();
        std::printf("Case %u\n",i);
        e.Run(R"(
            box(edit,10,20,512,22,3)
            function edit:OnTextChanged(s,old) emit('T('..s..'/'..old..')') end
            function edit:OnKeyboardFocusChange() emit('K') end
            function edit:OnLoseKeyboardFocus() emit('L') end
            function edit:OnLoseJoystickFocus() emit('J') end
            function edit:OnFrame(dt) emit('F') end
        )");
        e.Trace();
        e.Style(i);
        e.Trace();
        e.Focus(i);
        e.Trace();
        e.Set(i%2 ? u8"Aé中ß bcdefghi 日本":u8"é café ABCDE 0123");
        e.Trace();
        e.Caret(i%18);
        e.Trace();
        e.Move(i);
        e.Trace();
        e.Insert(i%3==0?"":u8"øäç");
        e.Trace();
        e.Char(i%2?'x':0x3bb);
        e.Trace();
        e.Back(i);
        e.Trace();
        e.Maximum(i%11);
        e.Trace();
        e.Set(u8"Δ dog 猫 horse");
        e.Trace();
        e.Insert("full");
        e.Trace();
        e.Clear();
        e.Trace();
        e.Maximum(90);
        e.Run("box(edit,10,20,28,22,3)");
        e.Set("0123456789abcdef0123456789abcdef");
        e.Trace();
        e.Caret(i%7);
        e.Trace();
        e.Caret(15+i%4);
        e.Trace();
        e.Set(i%2 ? u8"12é34ä56ü78ç90éabc":"ABCDEFGHIJKLMNOPQRSTUVWXYZ");
        e.Trace();
        // Use a complete in-range scan for the original's font change.
        e.Caret(0);
        e.Trace();
        e.Font(i);
        e.Trace();
        e.Clear();
        e.Trace();
        std::printf("events [%s]\n",e.Result().c_str());
        e.End();
    }
    return 0;
}
} // namespace mauitest
