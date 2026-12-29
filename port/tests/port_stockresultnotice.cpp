#include "stock_replay_record_fixture.h"
#include "stock_play_cinematic.h"
#include "../src/moho/PrimitiveBatch.h"
#include "stock_play_result_notice.h"
#include "stock_play_skirmish_results.h"

namespace {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;
using stockrecord::Title;

// Route the frame's draw pass into a CPU glyph target. This catches
// wrong render passes, invisible controls and missing font geometry.
struct Glyphs final : PrimitiveBatch,IGlyphRenderer {
    unsigned glyphs=0,shadows=0;
    void Submit() override { throw std::runtime_error("unexpected UI geometry"); }
    void SetTexture(const std::shared_ptr<CD3DBatchTexture>& texture) override {
        Require(bool(texture),"glyph texture");
    }
    void DrawQuad(const TextureVertex& a,const TextureVertex& b,
                  const TextureVertex& c,const TextureVertex& d) override {
        for (auto* v:{&a,&b,&c,&d})
            Require(std::isfinite(v->position.x) && std::isfinite(v->position.y) && v->color==a.color,
                    "announcement glyph vertices");
        if ((a.color&0xffffffu)==0xffffffu) ++glyphs;
        else if (!(a.color&0xffffffu)) ++shadows;
        else throw std::runtime_error("announcement glyph color");
    }
    void Collect(CMauiFrame& frame) {
        glyphs=shadows=0;
        frame.RebuildDrawOrder();
        frame.DrawControls(*this,1);
    }
};

// The supplied map normally publishes both score rows immediately.
// Exercise the native no-score dialog before the first publication too.
void CheckNoScores(stockworld::Session& world,Title& title,SessionLaunch& pending,
                   const stockplay::SkirmishResultsLaunch& launch) {
    Require(world.receiver.ArmyScores().empty(),"scores before first publication");
    ui::GamePauseHost pause(title.ui);
    stockplay::SkirmishResults results(world,title,pending,launch,nullptr);
    results.BindPause(pause);
    stockplay::SessionChange change;
    pause.summary();
    auto* ok=results.Find("b_1_1");
    Require(ok && ok->visible && !results.Summary().Visible() && !results.Change(change),
            "scoreless manager dialog");
    // The offline PC dialog stays open through Enter and Escape.
    // Confirm it through the actual visible button.
    for (auto key:{VK_RETURN,VK_ESCAPE}) {
        Require(results.Input(WM_KEYDOWN,key,0) && results.Input(WM_CHAR,key,0) &&
                results.Input(WM_KEYUP,key,0) && results.Find("b_1_1")==ok &&
                results.Visible() && !results.Change(change),"scoreless dialog key handling");
    }
    const auto point=MAKELPARAM((ok->rect.x0+ok->rect.x1)/2,(ok->rect.y0+ok->rect.y1)/2);
    for (auto type:{WM_MOUSEMOVE,WM_LBUTTONDOWN,WM_LBUTTONUP})
        Require(results.Input(type,0,point),"scoreless acknowledgement click");
    results.Update();
    Require(!results.Visible() && results.Change(change) && change.kind==stockplay::SessionChange::Kind::Lobby,
            "scoreless manager exit");
    results.Shutdown();
    Require(!pause.current && !title.ui.ticks.focus && title.display.scenes.empty(),"early dialog teardown");
    std::puts("scoreless manager fallback passed");
}

int Run(const char* data,bool won) {
    stockplay::SkirmishResultsLaunch launch;
    std::unique_ptr<Title> title;
    std::unique_ptr<SessionLaunch> queued;
    {
        stockfiles::Mount files(data);
        title=std::make_unique<Title>();
        launch.Prepare(title->frontend);
        queued=stockrecord::Queue(*title);
    }
    auto start=[&](Sim& sim,freshproduction::LocalClient& client,stocksave::Session&) {
        stockworld::Session world(sim,client);
        if (won) CheckNoScores(world,*title,*queued,launch);
        UIFocusBindings focus(world.groups,world.orders);
        stockplay::PlayerLayers layers;
        stockplay::SkirmishResults results(world,*title,*queued,launch,nullptr);
        world.Prepare("factory={}",{},nullptr,[&](lua_State* L) {
            layers.InitializeSkirmish(L);
            stockplay::ResultNotice::Prepare(L);
        });
        stockplay::ResultNotice notice;
        std::vector<std::string> cues;
        notice.music=[&](const std::string& path) { cues.push_back(path); };
        notice.Bind(world,*title,*queued);
        // Substitute a late-bound wrapper like the rendered player's
        // ordinary music service, counting only the game result callback.
        Script(world.L,R"lua(
            local original=import
            local normal=original('/lua/user/usermusic.lua')
            local wrapped={SetMusicEvent=function(path)
                if path=='SC2/MUSIC/MP/Win' or path=='SC2/MUSIC/MP/Lose' then
                    playerSync.sentResults=(playerSync.sentResults or 0)+1
                end
                normal.SetMusicEvent(path)
            end}
            function import(name)
                if string.lower(name)=='/lua/user/usermusic.lua' then return wrapped end
                return original(name)
            end
        )lua");
        notice.Update(world);
        Require(layers.frame->mChildren.empty() && cues.empty(),"no early notice");
        // One controlled win and an unassisted AI loss on the same map.
        if (won) Script(sim.mLua,"ArmyBrains[2]:GetListOfUnits(categories.COMMAND,false)[1]:Kill()");
        while (sim.mTick<16000 && !sim.mStopped && cues.empty()) {
            client.Advance();
            notice.Update(world);
            results.Update();
        }
        int first=sim.mTick;
        Require(!results.Visible() && !sim.mStopped,"announcement before summary");
        auto& children=layers.frame->mChildren;
        std::printf("tick %d labels %zu music %s\n",sim.mTick,children.size(),notice.lastMusic.c_str());
        auto path=std::string("SC2/MUSIC/MP/")+(won?"Win":"Lose");
        Require(cues.size()==1 && cues[0]==path && children.size()==2,"result announcement and score");
        auto* a=dynamic_cast<CMauiText*>(children[0]);
        auto* b=dynamic_cast<CMauiText*>(children[1]);
        Require(a && b && a->mHitTestDisabled && b->mHitTestDisabled,"passive native text");
        Require(a->mFont && b->mFont && a->mTextColor==0xffffffffu && b->mTextColor==0xffffffffu &&
                a->mDropShadow && b->mDropShadow,"white text with shadow");
        auto center=[](auto& control) { return .5f*(control.mLeft.Get()+control.mRight.Get()); };
        auto y=.5f*(a->mTop.Get()+a->mBottom.Get());
        std::printf("notices %s | %s at %.1f %.1f\n",a->GetText().c_str(),b->GetText().c_str(),center(*a),y);
        Require(std::abs(center(*a)-center(*layers.frame))<=1.f &&
                std::abs(y-(float(layers.frame->mBottom.Get())*.5f+125.f))<=1.f &&
                a->mLeft.Get()==b->mLeft.Get() && a->mBottom.Get()==b->mTop.Get(),
                "centered notice and next result below it");
        Glyphs target;
        target.Collect(*layers.frame);
        std::printf("drawn glyphs %u shadows %u\n",target.glyphs,target.shadows);
        Require(target.glyphs>10 && target.shadows==target.glyphs,"glyph draw pass");
        auto expected=LOC(title->L,won?"<LOC GAMERESULT_0000>Victory!":
                                           "<LOC GAMERESULT_0001>You have been defeated!");
        Require((won?b:a)->GetText()==expected,"localized player message");
        Script(world.L,won?"assert(SessionGetScenarioInfo().MapVictory==true)":
                           "assert(SessionGetScenarioInfo().MapVictory==false)");
        Script(world.L,"import('/lua/ui/game/gameresult.lua').DoGameResult(1,playerSync.results[1])");
        notice.Update(world);
        Require(cues.size()==1 && children.size()==2,"duplicate result");
        Script(world.L,"assert(playerSync.sentResults==1 and playerSync.music==playerSync.resultMusic)");
        auto tick=[&](float seconds) { layers.frame->OnFrame(seconds); };
        tick(15.0f);
        Require(!a->mHidden && a->mAlpha==1 && b->mAlpha==1,"visible at 15 seconds");
        tick(.5f);
        Require(a->mAlpha==.5f && b->mAlpha==.5f,"notice fade");
        tick(.6f);
        Require(a->mHidden && b->mHidden && !a->mNeedsFrameUpdate && !b->mNeedsFrameUpdate,"retire notices");
        target.Collect(*layers.frame);
        Require(!target.glyphs && !target.shadows,"hidden notices were still drawn");
        // The campaign's UserSync and skirmish notices share one message
        // pool. A new message must be drawable on the first frame and
        // retire on the Lua timer, without disturbing the outcome cue.
        Script(world.L,R"lua(
            import('/lua/ui/game/textdisplay.lua').PrintToScreen({
                location='center', text='Display check', size=24,
                color='ffffffff', duration=5
            })
        )lua");
        layers.frame->Invalidate();
        target.Collect(*layers.frame);
        Require(children.size()==2 && a->GetText()=="Display check" && !a->IsHidden() &&
                a->mNeedsFrameUpdate && a->mAlpha==1 && a->mHitTestDisabled && b->IsHidden() &&
                target.glyphs && target.glyphs==target.shadows,"shared screen text pool");
        tick(5.f);
        Require(a->mAlpha==1.f,"full screen text lifetime");
        tick(.5f);
        Require(a->mAlpha==.5f,"screen text fade");
        tick(.6f);
        Require(a->IsHidden() && !a->mNeedsFrameUpdate,"retired screen text");
        while (sim.mTick-first<250 && !sim.mStopped) {
            client.Advance();
            notice.Update(world);
            results.Update();
        }
        Require(cues.size()==1 && sim.mStopped && sim.mTick-first>=150 &&
                results.Visible() && results.Summary().localWon==won,"summary follows the notice");
        std::printf("summary visible tick %d localWon %d\n",sim.mTick,results.Summary().localWon);
        Require(!lua_gettop(world.L) && !lua_gettop(title->L) && !lua_gettop(sim.mLua),"notice stack balance");
    };
    auto rc=stocksave::Run(true,start,data,nullptr,nullptr,nullptr,nullptr,{},queued.get());
    Require(!rc,"notice world shutdown");
    std::puts("released game result notice");
    return rc;
}
}
int main(int argc,char** argv) {
    if (argc!=3) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try { return Run(argv[1],std::string(argv[2])=="victory"); }
    catch (const std::exception& e) {
        std::fprintf(stderr,"stockresultnotice: %s\n",e.what());
        return 1;
    }
}
