#include "FrontendSaveBinding.h"
#include "FrontendHosting.h"
#include "UIFrontEnd.h"
#include <utility>

namespace Moho {
FrontendSaveBinding::FrontendSaveBinding(SavedGameSession& game,FrontendHosting& host,
                                         UIFrontEnd& front,SessionExit& exit)
    : session(game),
      scenario([&host,&exit](const char* id,const char* path,GameSessionManager* manager,
                             bool prepared) {
          auto retained=manager?manager->shared_from_this():nullptr;
          if (prepared) host.StartPrepared(exit,std::move(retained));
          else host.StartOffline(exit,id,path,std::move(retained));
      }),
      currentManager([&front] {
          auto* manager=front.sessions->Current();
          return manager?manager->shared_from_this():nullptr;
      }) {
    // Both callable objects have been constructed before either hook changes.
    session.scenario.swap(scenario);
    session.currentManager.swap(currentManager);
}

FrontendSaveBinding::~FrontendSaveBinding() {
    session.currentManager.swap(currentManager);
    session.scenario.swap(scenario);
}
} // namespace Moho