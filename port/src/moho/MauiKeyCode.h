#pragma once
#include <cstdint>
#include <functional>
#include <vector>

struct lua_State;
namespace Moho {
enum EMauiKeyCode : int {
    MKEY_BACK=8, MKEY_TAB=9, MKEY_RETURN=13,
    MKEY_ESCAPE=27, MKEY_SPACE=32, MKEY_DELETE=127,
    MKEY_START=300, MKEY_LBUTTON=301, MKEY_RBUTTON=302,
    MKEY_CANCEL=303, MKEY_MBUTTON=304, MKEY_CLEAR=305,
    MKEY_SHIFT=306, MKEY_ALT=307, MKEY_CONTROL=308,
    MKEY_MENU=309, MKEY_PAUSE=310, MKEY_CAPITAL=311,
    MKEY_PRIOR=312, MKEY_NEXT=313, MKEY_END=314,
    MKEY_HOME=315, MKEY_LEFT=316, MKEY_UP=317,
    MKEY_RIGHT=318, MKEY_DOWN=319, MKEY_SELECT=320,
    MKEY_PRINT=321, MKEY_EXECUTE=322, MKEY_SNAPSHOT=323,
    MKEY_INSERT=324, MKEY_HELP=325, MKEY_NUMPAD0=326,
    MKEY_NUMPAD1=327, MKEY_NUMPAD2=328, MKEY_NUMPAD3=329,
    MKEY_NUMPAD4=330, MKEY_NUMPAD5=331, MKEY_NUMPAD6=332,
    MKEY_NUMPAD7=333, MKEY_NUMPAD8=334, MKEY_NUMPAD9=335,
    MKEY_MULTIPLY=336, MKEY_ADD=337, MKEY_SEPARATOR=338,
    MKEY_SUBTRACT=339, MKEY_DECIMAL=340, MKEY_DIVIDE=341,
    MKEY_F1=342, MKEY_F2=343, MKEY_F3=344,
    MKEY_F4=345, MKEY_F5=346, MKEY_F6=347,
    MKEY_F7=348, MKEY_F8=349, MKEY_F9=350,
    MKEY_F10=351, MKEY_F11=352, MKEY_F12=353,
    MKEY_F13=354, MKEY_F14=355, MKEY_F15=356,
    MKEY_F16=357, MKEY_F17=358, MKEY_F18=359,
    MKEY_F19=360, MKEY_F20=361, MKEY_F21=362,
    MKEY_F22=363, MKEY_F23=364, MKEY_F24=365,
    MKEY_NUMLOCK=366, MKEY_SCROLL=367, MKEY_PAGEUP=368,
    MKEY_PAGEDOWN=369, MKEY_NUMPAD_SPACE=370, MKEY_NUMPAD_TAB=371,
    MKEY_NUMPAD_ENTER=372, MKEY_NUMPAD_F1=373, MKEY_NUMPAD_F2=374,
    MKEY_NUMPAD_F3=375, MKEY_NUMPAD_F4=376, MKEY_NUMPAD_HOME=377,
    MKEY_NUMPAD_LEFT=378, MKEY_NUMPAD_UP=379, MKEY_NUMPAD_RIGHT=380,
    MKEY_NUMPAD_DOWN=381, MKEY_NUMPAD_PRIOR=382, MKEY_NUMPAD_PAGEUP=383,
    MKEY_NUMPAD_NEXT=384, MKEY_NUMPAD_PAGEDOWN=385, MKEY_NUMPAD_END=386,
    MKEY_NUMPAD_BEGIN=387, MKEY_NUMPAD_INSERT=388, MKEY_NUMPAD_DELETE=389,
    MKEY_NUMPAD_EQUAL=390, MKEY_NUMPAD_MULTIPLY=391, MKEY_NUMPAD_ADD=392,
    MKEY_NUMPAD_SEPARATOR=393, MKEY_NUMPAD_SUBTRACT=394, MKEY_NUMPAD_DECIMAL=395,
    MKEY_NUMPAD_DIVIDE=396
};

void MAUI_RegisterKeyCode();                                                   // 0x9a59c0
int KeycodeMauiToMSW(int key,bool& translated);                               // 0xcd4170
int KeycodeMSWToMaui(int key);                                                // 0xcd3d60

// The UI host supplies its own window handles and key state. Tests can drive
// the same queries using an unshown window or an injected message stream.
struct MauiKeyInput {
    using Handle=std::uintptr_t;
    struct Window { Handle frame,view; };
    std::vector<Window> windows;
    Handle foreground=0;
    bool textEntry=false;
    std::function<std::int16_t(int)> keyState;

    bool IsForeground() const;                                                 // 0x9a57c0
    bool IsKeyDown(int key) const;                                             // 0x9a5820
    // This input must remain alive while the Lua state uses its callbacks.
    void Bind(lua_State*);
};
} // namespace Moho
