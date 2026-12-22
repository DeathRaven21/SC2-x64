#pragma once
#include "Console.h"
#include "UISceneBindings.h"
#include "UISceneCheckbox.h"
#include "UISceneTransitions.h"
#include <memory>

namespace Moho {
struct SCGameSessionServices;
struct UserFrameServices;
namespace ui {
class SceneEditInput;
class SceneRuntime;

struct InGameChatHost {
    bool controller=false;
    lua_State* lua=nullptr;
    SceneTransitions transitions;
    SceneActions* actions=nullptr;
    SceneEditInput* edits=nullptr;
    SceneCheckbox checkbox;
    std::function<Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove;
    std::function<unsigned(const char*)> color;
    std::function<std::string(const char*)> text;
    std::function<void(const char*)> play;
    std::shared_ptr<SCGameSessionServices> session;
    // The runtime and its edit owner outlive the chat scene.
    void Attach(SceneRuntime&);
};

class InGameChat {
    InGameChatHost& host;
    std::unique_ptr<CConFunc> show,hide;
    std::shared_ptr<SCGameSessionServices> session;
    const UserFrameServices* World() const;
    void SetLabel(bool team,bool changeChannel);
    void Append(const std::string&);
    bool Submit(const MauiEvent&);
    bool Close(const MauiEvent&);
    bool Team();
public:
    explicit InGameChat(InGameChatHost& h):host(h) {}                          // 0xbc1300
    ~InGameChat();                                                            // 0xbc13a0
    InGameChat(const InGameChat&)=delete;
    InGameChat& operator=(const InGameChat&)=delete;
    Scene* scene=nullptr;                                                      // 0x18f3348
    bool active=false;
    unsigned char channel=1;
    Element* nav=nullptr;
    Element* team=nullptr;
    unsigned color=0;
    float timer=-1;
    std::string pending,teamName;
    void Register(Console&);                                                  // 0x1090600,0x1090630
    bool Initialize();                                                        // 0xbc1440
    void Shutdown();                                                          // 0xbc1630
    void Activate(bool);                                                      // 0xbc16a0
    void Update(float delta);                                                 // 0xbc1820
    void Toggle(bool,bool,bool);                                              // 0xbc1cc0
    void Send(const std::string&);                                            // 0xbc1ed0
    void RefreshTeam();                                                       // 0xbc2120
    void SetTeam(bool enabled);                                               // 0xbc2320
};
} // namespace ui
} // namespace Moho
