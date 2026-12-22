#pragma once
#include "UIScene.h"
#include "gpg/Str.h"

namespace Moho::ui {
inline std::string ChatLine(const std::string& name,const std::string& message) {
    return gpg::STR_Printf("[%s] %s",name.c_str(),message.c_str());
}

inline std::string DisconnectSuffix(const std::string& message) {
    // The PC passes a byte length as the count, with a seven-character prefix.
    return gpg::STR_Utf8SubString(message.c_str(),7,int(message.size())-7);
}

inline std::string ChatDeparture(const std::string& name,const std::string& suffix) {
    return gpg::STR_Printf("[%s %s]",name.c_str(),suffix.c_str());
}

inline void AppendChatLine(Scene* scene,const std::string& line,
                           const std::function<void(Element&)>& scrollBottom) {
    auto* label=scene?scene->Find("label_chat_area"):nullptr;
    if (!label) return;
    auto& text=label->style.text;
    if (!text.empty()) text+='\n';
    text=gpg::STR_Printf("%s%s",text.c_str(),line.c_str());
    if (scrollBottom) scrollBottom(*label);
}
} // namespace Moho::ui
