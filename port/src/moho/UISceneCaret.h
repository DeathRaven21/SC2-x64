#pragma once
#include "gpg/Rect.h"
#include <string>

namespace Moho::ui {
struct SceneCaret {
    int cursor=0,start=0,end=0,first=0,visible=0,limit=1024,anchor=0;
    bool focused=false;
    float elapsed=0,alpha=1;

    void GainFocus() { focused=true; }                                           // 0xb15f50
    void LoseFocus() { focused=false; Deselect(); }                              // 0xb15f60
    bool Selected() const { return start!=0 || end!=0; }                         // 0xb16890
    void Deselect() { start=end=0; }                                             // 0xb15d40
    void Tick(float dt,float period,float low,float high);                       // 0xb14f10
};

// Width and Fit use the font's whole-string metrics. The two scrolling
// operations instead walk the cached glyph advances, one character at a time.
struct EditMetrics {
    void* font=nullptr;
    float (*width)(void*,const char*)=nullptr;
    float (*advance)(void*,wchar_t)=nullptr;
    int (*fit)(void*,const char*,float)=nullptr;

    EditMetrics()=default;
    template<class Font> explicit EditMetrics(Font* f):font(f) {
        width=[](void* p,const char* s) { return static_cast<Font*>(p)->Width(s); };
        advance=[](void* p,wchar_t c) { return static_cast<Font*>(p)->Glyph(c).advance; };
        fit=[](void* p,const char* s,float x) { return static_cast<Font*>(p)->Fit(s,x); };
    }
};

struct SceneEdit {
    SceneCaret& c;
    std::string& text;
    const gpg::Rect2i& rect;
    EditMetrics metrics{};

    void SetText(const std::string&);                                           // 0xb15bd0
    void Clear();                                                               // 0xb15c40
    std::string Selection() const;                                              // 0xb15c70
    void SelectAll();                                                           // 0xb15d50
    void EraseSelection();                                                      // 0xb168b0
    void Insert(wchar_t);                                                       // 0xb16990
    void Insert(const std::string&);                                            // 0xb16a10
    void Erase(bool forward);                                                   // 0xb16ca0
    void FitRight(int tail);                                                    // 0xb16e90
    void FitLeft(int first);                                                    // 0xb170d0
    void Move(int position);                                                    // 0xb172a0
    void Left(int count);                                                       // 0xb17340
    void Right(int count);                                                      // 0xb17360
    void SelectLeft(int count);                                                 // 0xb17380
    void SelectRight(int count);                                                // 0xb17400
    void Drag(float x);                                                         // 0xb17480
    void Drop(float x);                                                         // 0xb175b0
    int Hit(float x) const;
    int Length() const;
    std::string Visible() const;
};
} // namespace Moho::ui