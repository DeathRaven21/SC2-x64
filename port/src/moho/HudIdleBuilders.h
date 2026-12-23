#pragma once
#include "HudController.h"
#include "UserOrder.h"
#include <array>
#include <map>

namespace Moho { struct WorldCamera; }

namespace Moho::ui {
struct HudIdleHost {
    // A ScenePainter can lend a panel without a standalone SceneRuntime.
    HudIdleHost();
    explicit HudIdleHost(HudControllerHost&);
    HudControllerHost* hud=nullptr;
    SceneTransitions transitions;
    UserOrderContext* client=nullptr;
    std::function<Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove;
    std::function<bool(const UserUnit&)> unavailable;
    std::function<void(const UserSelection&)> focus;
    std::function<void(const UserSelection&,bool)> submit;
};

class HudIdleBuilders {
public:
    enum Slot : unsigned { Engineer,Land,Air,Sea,Special,Commander,Count };
    explicit HudIdleBuilders(HudIdleHost&);                                    // 0xbe90a0
    ~HudIdleBuilders();                                                        // 0xbe91e0
    HudIdleBuilders(const HudIdleBuilders&)=delete;
    HudIdleBuilders& operator=(const HudIdleBuilders&)=delete;
    bool Initialize();                                                         // 0xbe92f0
    void Attach(Scene&);
    void Shutdown();                                                           // 0xbe9820
    void Update(UserArmy*,const RRuleGameRules*,bool blocked=false);           // 0xbe9950
    void Invoke(const Element&,WorldCamera* camera=nullptr);                   // 0xbea420
    const UserSelection& Group(unsigned index) const { return groups.at(index); }
    unsigned Next(unsigned index) const { return next.at(index); }
    UserUnit* QuickSelect() const { return static_cast<UserUnit*>(commander.Get()); }
    Scene* Panel() const { return panel; }
    bool Requested() const { return requested; }
private:
    struct Lease { HudIdleBuilders* owner; };
    struct Row { Element *label=nullptr,*button=nullptr,*icon=nullptr; };
    using Icons=std::map<unsigned,std::string>;
    HudIdleHost& host;
    Scene* panel=nullptr;
    std::shared_ptr<Lease> lease;
    bool bound=false,owned=false,requested=true;
    std::array<UserSelection,Commander> groups;
    ScopedWeakPtr<UserEntity> commander;
    std::array<unsigned,Commander> next{1,1,1,1,1};
    std::array<Row,Count> rows{};
    Element* idle=nullptr;
    std::string prefix;
    std::array<Icons,Count> names{};
    void Bind(Scene&,bool);
    void Show(bool);
    void IconsFor(unsigned faction);                                          // 0xbe95b0
    void SetImage(Element*,const std::string&);
    void Enable(Element*,bool);
    void Paint(Row&,const UserSelection&,Icons,unsigned faction);       // 0xbea140
};
} // namespace Moho::ui
