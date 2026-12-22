#include "MauiMouse.h"

namespace Moho {
namespace {
using Message=MauiMouseMessage;
bool Match(Message current,int selector,Message left,Message middle,Message right) {
    switch (selector) {
    case -1:return current==left || current==middle || current==right;
    case 1:return current==left;
    case 2:return current==middle;
    case 3:return current==right;
    default:return false;
    }
}
} // namespace
bool MauiMouseEvent::ButtonDClick(int selector) const {
    return Match(message,selector,Message::LeftDClick,Message::MiddleDClick,Message::RightDClick);
}
bool MauiMouseEvent::ButtonDown(int selector) const {
    return Match(message,selector,Message::LeftDown,Message::MiddleDown,Message::RightDown);
}
bool MauiMouseEvent::ButtonUp(int selector) const {
    return Match(message,selector,Message::LeftUp,Message::MiddleUp,Message::RightUp);
}
bool MauiMouseEvent::Button(int selector) const {
    return ButtonUp(selector) || ButtonDown(selector) || ButtonDClick(selector);
}
bool MauiMouseEvent::IsButtonDown(int selector) const {
    switch (selector) {
    case -1:return left || middle || right;
    case 1:return left;
    case 2:return middle;
    case 3:return right;
    default:return false;
    }
}
int MauiMouseEvent::GetButton() const {
    for (int i=1;i<=3;++i) if (Button(i)) return i;
    return -1;
}
unsigned MauiMouseEvent::Modifiers() const {
    return (shift?1u:0u)|(control?2u:0u)|(alt?4u:0u)|
           (left?8u:0u)|(middle?16u:0u)|(right?32u:0u);
}
} // namespace Moho
