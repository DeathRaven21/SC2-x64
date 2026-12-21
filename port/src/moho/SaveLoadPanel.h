#pragma once
#include "UISceneDraw.h"
#include <memory>

namespace Moho::ui {

// PC frontend_manager. The host owns the simulation and all file writes.
class SaveLoadPanel {
    struct Data;
    std::unique_ptr<Data> panel;
public:
    enum class Mode { Save, Load };
    enum class Action { None, Save, Load, Cancel };
    struct Result {
        Action action=Action::None;
        std::string name; // plain file name, including the .sav extension
    };

    SaveLoadPanel();
    ~SaveLoadPanel();
    SaveLoadPanel(const SaveLoadPanel&)=delete;
    SaveLoadPanel& operator=(const SaveLoadPanel&)=delete;
    bool Initialize(ScenePainter&,lua_State*,int width,int height);
    bool Open(Mode);
    bool Visible() const;
    void Resize(int width,int height);
    void Close();
    const Element* Find(const char* name) const;
    const Element* Pick(int x,int y) const;
    void Scroll(int rows);
    Result Click(const Element&,bool doubleClick=false);
    Result Key(unsigned virtualKey);
    void Character(unsigned codepoint);
    void Error(std::string message);
    const std::string& LastError() const;
    bool Draw(PrimBatcher&,ScenePainter&,const ScenePainter::State&);
};

} // namespace Moho::ui
