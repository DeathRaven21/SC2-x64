#pragma once
#include "SavedGameSession.h"

namespace Moho {
class FrontendHosting;
class SessionExit;
class UIFrontEnd;

// The launch queue and UI hosts outlive this binding. Nested menus temporarily
// replace the outer menu's callbacks and restore them on leaving the scope.
class FrontendSaveBinding {
public:
    FrontendSaveBinding(SavedGameSession&,FrontendHosting&,UIFrontEnd&,SessionExit&);
    ~FrontendSaveBinding();
    FrontendSaveBinding(const FrontendSaveBinding&)=delete;
    FrontendSaveBinding& operator=(const FrontendSaveBinding&)=delete;
private:
    SavedGameSession& session;
    decltype(SavedGameSession::scenario) scenario;
    decltype(SavedGameSession::currentManager) currentManager;
};
} // namespace Moho