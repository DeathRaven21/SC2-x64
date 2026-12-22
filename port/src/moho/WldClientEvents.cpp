#include "WldClientEvents.h"
#include "ConsoleOutput.h"
#include "Localization.h"
#include "ThreadDispatch.h"
#include "UIState.h"

namespace Moho {

void CWldUiInterface::OnDisconnected(IClient& client) {
    std::weak_ptr<Callbacks> owner=mCallbacks;
    MainThreadDispatcher().Post([owner,name=client.mNickname] {
        if (auto callbacks=owner.lock()) {                                   // 0xa80e70
            auto* state=callbacks->user?callbacks->user():nullptr;
            auto format=LOC(state,"<LOC Engine0002>%s disconnected.");
            ConsolePrint(format.c_str(),name.c_str());
        }
    });
}

void CWldUiInterface::OnPayload(IClient& client,const gpg::MemBuffer<const char>& bytes) {
    if (mCallbacks->payload) mCallbacks->payload(client.mId,bytes);           // 0xaf1020
}

void CWldUiInterface::OnGameSpeed(IClient& client,int speed) {
    std::weak_ptr<Callbacks> owner=mCallbacks;
    MainThreadDispatcher().Post([owner,index=client.mIndex,speed] {
        if (auto callbacks=owner.lock()) {                                   // 0xa80f00
            auto* state=callbacks->playing?callbacks->playing():nullptr;
            if (state) state->NoteGameSpeedChanged(int(index),speed);
        }
    });
}

} // namespace Moho
