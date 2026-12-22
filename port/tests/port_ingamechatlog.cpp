#include "InGameChat.h"
#include "LanguageSettings.h"
#include "SCGameSessionManager.h"
#include "SCGameSessionServices.h"
#include "UISceneLabel.h"
#include "ingamechatlog_fixture.h"

namespace ingamechat {
using namespace Moho;
struct NativeLog {
    LogTrial t;
    ui::Scene scene;
    ui::Element nodes[count];
    ui::SceneActions actions;
    ui::InGameChatHost host;
    ui::InGameChat chat{host};
    std::shared_ptr<SCGameSessionManager> manager;
    explicit NativeLog(LogTrial trial):t(trial) {
        LanguageSettings::Get().SetWhitespaceWrap(true);
        for (int i:{3,4,6}) {
            nodes[i].name=names[i];
            if (t.Has(i)) scene.AddLayer(nodes[i]);
        }
        host.actions=&actions;
        host.load=[this](const char*,const char*) { return &scene; };
        host.play=Sound;
        SCGameSessionHost h;
        h.ticks=[] { return 42; };
        h.services=host.session=std::make_shared<SCGameSessionServices>();
        manager=SCGameSessionManager::Create(h);
        Check(chat.Initialize());
        host.transitions.show=[](auto&) { std::printf(" show"); };
        host.transitions.hide=[](auto&) { std::printf(" hide"); };
        scene.visible=t.Visible();
        scene.active=t.Active();
        chat.active=t.Chatting();
        nodes[4].visible=false;
    }
    ~NativeLog() {
        host.transitions={};
        chat.Shutdown();
        Check(!host.session->chatLog);
    }
    void Receive(const std::string& message) {
        manager->Payload(1,gpg::CopyMemBuffer(message.data(),U(message.size())));
    }
    void Update(float dt) {
        chat.Update(dt);
        Snapshot(floats::Bits(chat.timer),scene.visible,nodes[3].visible,nodes[4].visible,chat.pending.c_str());
        for (int id:{4,6}) {
            const auto& s=nodes[id].style;
            if (s.text.empty()) { Scroll("",0,0);continue; }
            ui::SceneLabel label;
            label.height=10;
            label.SetText(s.text,nullptr,false,t.Width(),t.Wrap(),Measure);
            label.ApplyView(s.widget.GetLabelView(),t.Height(id));
            Scroll(s.text.c_str(),label.first,U(label.lines.size()));
            for (const auto& row:label.lines) Row(row.c_str());
        }
    }
};
} // namespace ingamechat
int main(int argc,char** argv) { return ingamechat::LogCases<ingamechat::NativeLog>(argc,argv); }
