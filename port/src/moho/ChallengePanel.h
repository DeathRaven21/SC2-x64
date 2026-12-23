#pragma once
#include "HudController.h"
#include <cstdint>

namespace Moho {
struct FrontendPlayer;
struct GSMBet;
struct SteamAvatarSource;
class UserWorldInput;
namespace ui {
struct ChallengeHost {
    explicit ChallengeHost(HudControllerHost&);
    HudControllerHost& hud;
    SceneTransitions transitions;
    UserWorldInput* input=nullptr;
    const GSMBet* request=nullptr;                                             // UserFrameServices::request
    const FrontendPlayer* player=nullptr;
    const SteamAvatarSource* source=nullptr;
    std::function<Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove;
    std::function<bool(Element&,std::uint64_t)> avatar;
    std::function<std::string(const char*,const char*)> text;
    std::function<void(bool)> pause,respond;
};

class ChallengePanel {
public:
    explicit ChallengePanel(ChallengeHost&);                                  // 0xbebbc0
    ~ChallengePanel();                                                         // 0xbebc40
    ChallengePanel(const ChallengePanel&)=delete;
    ChallengePanel& operator=(const ChallengePanel&)=delete;
    bool Initialize();                                                         // 0xbebcb0
    void Attach(Scene&);
    void Shutdown();                                                           // 0xbec4c0
    void Show(bool state,const std::string& name={},std::int64_t id=0);        // 0xbebe10
    void Update(float elapsed);                                                // 0xbec200
    void Answer(bool accept);                                                  // 0xbec500,0xbec5a0
    // Matches SCGameSessionServices::challenge. Copies expire on shutdown.
    using Prompt=std::function<void(unsigned,const std::string&,std::int64_t)>;
    Prompt Callback();
    bool Open() const { return active; }
    float Remaining() const { return remaining; }
    float Delay() const { return delay; }
    Scene* Panel() const { return panel; }
private:
    struct Lease { ChallengePanel* owner; };
    ChallengeHost& host;
    std::shared_ptr<Lease> lease;
    Scene* panel=nullptr;
    Element *accept=nullptr,*reject=nullptr,*label=nullptr,*name=nullptr;
    Element *image=nullptr,*current=nullptr,*next=nullptr;
    bool active=false,initialized=false,owned=false;
    unsigned bound=0;
    float remaining=0,delay=0;
    void Bind(Scene&,bool);
    void PromptText();
    void Enable(bool);
    void SetAvatar(std::uint64_t);
    void Pause(bool);
    void SetTick(bool);
    static void Tick(float);
};
} // namespace ui
} // namespace Moho
