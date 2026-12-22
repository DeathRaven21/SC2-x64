#include "GSMGameMessage.h"
#include "GSMMessageFields.h"
#include "GSMPlayerMessage.h"
#include <utility>

namespace Moho {
namespace {
// +0x38 is omitted. The original writes +0x2c and +0x30 as an adjacent
// pair. In the tail +0x1a5 precedes +0x1a4 and +0x15c follows +0x1b5.
template<class Game,class Field>
bool Settings(Game& g,Field field,unsigned mode) {
    if (mode==3 && !(field(g.mId) && field(g.mUnknown08))) return false;
    return field(g.mUnknown10)
        && field(g.mUnknown14) && field(g.mUnknown24) && field(g.mUnknown25)
        && field(g.mUnknown28) && field(g.mUnknown2C) && field(g.mUnknown30)
        && field(g.mUnknown40) && field(g.mUnknown44) && field(g.mUnknown48)
        && field(g.mUnknown64) && field(g.mUnknown80) && field(g.mUnknown84)
        && field(g.mVictory) && field(g.mUnknownBC) && field(g.mUnknownC0)
        && field(g.mUnknownD0) && field(g.mUnknownD1) && field(g.mUnknownD4)
        && field(g.mUnknownD8) && field(g.mUnknownDC) && field(g.mUnknownDD)
        && field(g.mSpawn) && field(g.mUnitCap) && field(g.mUnknown100)
        && field(g.mUnknown11C) && field(g.mUnknown138) && field(g.mUnknown154)
        && field(g.mUnknown158) && field(g.mUnknown160) && field(g.mUnknown17C)
        && field(g.mUnknown180) && field(g.mUnknown19C) && field(g.mUnknown1A5)
        && field(g.mUnknown1A4) && field(g.mUnknown1A0) && field(g.mUnknown1A8)
        && field(g.mUnknown1AC) && field(g.mUnknown1B0) && field(g.mUnknown1B4)
        && field(g.mUnknown1B5) && field(g.mUnknown15C) && field(g.mUnknown1B6)
        && field(g.mUnknown1B7);
}
} // namespace

bool WriteGSMGameData(gpg::Stream& stream,const GSMGameData& game,unsigned mode) {
    gsm_message::Writer write{stream};
    if (!write(std::uint8_t(game.mPlayers.size()))) return false;
    for (const auto& entry:game.mPlayers)
        if (!WriteGSMPlayerData(stream,entry.second)) return false;
    if (!write(std::uint8_t(game.mOptions.size()))) return false;
    for (const auto& option:game.mOptions) if (!write(option)) return false;
    return Settings(game,write,mode);
}

bool ReadGSMGameData(gpg::Stream& stream,GSMGameData& result,unsigned mode) {
    gsm_message::Reader read{stream};
    GSMGameData game;
    std::uint8_t players,options;
    if (!read(players)) return false;
    for (unsigned i=0;i<players;++i) {
        GSMPlayerData player;
        if (!ReadGSMPlayerData(stream,player)) return false;
        // 0xaed810. The source map key is never put on the wire.
        game.mPlayers.emplace(player.mUnknown28,std::move(player));
    }
    if (!read(options)) return false;
    for (unsigned i=0;i<options;++i) {
        std::string option;
        if (!read(option)) return false;
        game.mOptions.insert(std::move(option));
    }
    if (!Settings(game,read,mode)) return false;
    result=std::move(game);
    return true;
}
} // namespace Moho
