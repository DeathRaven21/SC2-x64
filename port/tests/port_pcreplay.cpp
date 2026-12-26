// Offline observer for a local PC replay. Run from an isolated directory with
// port64_pcreplay.exe GAME_ROOT FILE [--first-difference|--trace|--trace-first-difference]. Exit 3 means a
// comparison differed, exit 4 means there was no recorded sync to compare.
// Default output is counts only. --trace includes running digests, unit
// changes and economy samples from the local transcript.lua probe.
// Keep those logs private. This tool does not write to the replay.
#include "rule_entities.h"
#include "../src/moho/DiskBootstrap.h"
#include "rulesdata_fixture.h"
#include "stock_simulation_native.h"
#include "stock_save_session.h"
#include "stock_replay_session.h"
#include "../src/moho/SimChecksum.h"
#include "gpg/FileStream.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {
using namespace Moho;
using stockskirmish::Require;

struct Command {
    unsigned beat,source;
    std::vector<char> bytes;
};
struct Check {
    unsigned beat;
    SimChecksum value;
};

// Index a second read of the validated input independently of the client's
// buffering, command source switches and expansion of multi-beat advances.
struct Schedule {
    std::vector<Command> commands,terminal;
    std::vector<Check> reports;
    unsigned startup=0,trailing=0;
    void Read(const char* name,const LocalReplay& replay) {
        gpg::FileStream file(name,gpg::Stream::ModeReceive,3);
        ReplayHeader header;
        Require(ReadReplayHeader(file,header),"observer header");
        CMessage packet(0);
        unsigned beat=0,source=255;
        while (!file.AtEnd()) {
            Require(packet.Read(file),"observer packet");
            CMessageStream fields(packet);
            unsigned type=packet.Type();
            if (!type) {
                unsigned delta;
                Require(fields.ReadUInt32(delta) && delta && delta<=replay.beats-beat,"observer delta");
                beat+=delta;
            } else if (type==1) source=std::uint8_t(fields.GetByte());
            else if (type!=0x1d && type!=0x1e) {
                if (type==3) {
                    auto& check=reports.emplace_back();
                    Require(fields.ReadBlock(reinterpret_cast<char*>(check.value.data()),16)==16 &&
                            fields.ReadUInt32(check.beat),"observer sync");
                }
                // Replay starts with source 255 (0x5db515). DispatchUntil
                // (0x5dbfd0) latches forwarding before reading the switch.
                if (!beat) ++startup;
                else if (beat==replay.beats) {
                    terminal.push_back({beat,source,{packet.Data(),packet.Data()+packet.Size()}});
                    ++trailing;
                }
                else commands.push_back({beat,source,{packet.Data(),packet.Data()+packet.Size()}});
            }
        }
        Require(beat==replay.beats && commands.size()+startup+trailing==replay.commands,
                "observer packet totals");
        // Remote peers may report a previous beat late, or both report it.
        std::stable_sort(reports.begin(),reports.end(),[](const Check& a,const Check& b) {
            return a.beat<b.beat;
        });
    }
};

// The existing decoder recorder receives each complete message before decode.
// Validate it without creating a second recording or issuing observer orders.
struct Delivery final : gpg::Stream {
    const Schedule& plan;
    unsigned command=0,source=255,beat=0,advances=0,terminal=0;
    bool finishing=false;
    explicit Delivery(const Schedule& input):plan(input) {}
    bool VirtWrite(const char* bytes,unsigned size) override {
        Require(size>=3,"short dispatch");
        if (finishing && bytes[0]!=1) {
            if (bytes[0]==0x1e || bytes[0]==0x1d) {
                Require(size==3,"bad replay end marker");
            } else {
                Require(terminal<plan.terminal.size(),"extra terminal action");
                const auto& expected=plan.terminal[terminal++];
                Require(expected.source==source && expected.bytes.size()==size &&
                        !std::memcmp(bytes,expected.bytes.data(),size),"changed terminal action");
            }
            return true;
        }
        if (!bytes[0]) {
            Require(size==7 && bytes[3]==1 && !bytes[4] && !bytes[5] && !bytes[6] &&
                    (command==plan.commands.size() || plan.commands[command].beat>beat),"missed command");
            ++advances;
        } else if (bytes[0]==1) {
            Require(size==4,"command source");
            source=std::uint8_t(bytes[3]);
        } else {
            Require(command<plan.commands.size(),"extra command");
            auto& expected=plan.commands[command++];
            Require(expected.beat==beat && expected.source==source && expected.bytes.size()==size &&
                    !std::memcmp(bytes,expected.bytes.data(),size),"changed command");
        }
        return true;
    }
    bool VirtFlush() override {
        if (finishing) return true;
        Require(advances==beat+1,"advance count");
        ++beat;
        return true;
    }
};

struct Result {
    unsigned steps=0,opening=0,commands=0,paused=0,stopped=0,notices=0;
    unsigned compared=0,matched=0;
    int tick=0,first=-1;
    bool wasPaused=false;

    static int Emit(lua_State* L) {
        if (auto* line=lua_tostring(L,1)) std::puts(line);
        return 0;
    }
    void Play(Sim& sim,stockreplay::Client& client,stockreplay::Playback& control,
              const LocalReplay& replay,const Schedule& plan,bool early,bool trace) {
        Require(!sim.mTick && !sim.mBeat && !control.Beat() &&
                control.TotalBeats()==replay.beats,"initial time");
        if (trace) {
            client.traceBeforePublication.emplace();
            lua_pushcfunction(sim.mLua,Emit);
            lua_setglobal(sim.mLua,"SC2_TEST_LOG");
            Require(!luaL_dofile(sim.mLua,"transcript.lua"),"Load transcript.lua");
            lua_pushnil(sim.mLua);
            lua_setglobal(sim.mLua,"SC2_TEST_LOG");
        }
        auto output=std::make_unique<Delivery>(plan);
        auto& delivery=*output;
        Require(client.decoder.BeginRecording(std::move(output)),"recorder occupied");
        auto traceFrame=[&](const SimFrame& frame) {
            SimChecksum checkpoint{};
            Require(SIM_ReadChecksum(sim,frame.mBeat,checkpoint),"No published beat");
            const auto& running=*client.traceBeforePublication;
            std::printf("SC2BEAT %u %d %d %s %s\n",frame.mBeat,int(frame.mTick),int(frame.mStopped),
                        gpg::MD5Context::Hex(running.data()).c_str(),
                        gpg::MD5Context::Hex(checkpoint.data()).c_str());
        };
        client.onFrame=[&](const SimFrame& frame) {
            Require(frame.mBeat==steps+opening && sim.mBeat==frame.mBeat+1 &&
                    frame.mTick==sim.mTick && frame.mTick==tick+int(frame.mTickComplete),"frame clock");
            if (!client.beat) {
                Require(replay.initialSync && !opening && !frame.mTick && !frame.mNewArmies.empty(),
                        "opening frame");
                ++opening;
            } else ++steps;
            Require(client.beat==steps && delivery.beat==steps,"client clock");
            if (trace) traceFrame(frame);
            const bool hold=frame.mPausedBy!=-1;
            if (hold!=wasPaused)
                std::printf("PC replay %s step %u previous %d tick %d\n",
                            hold ? "pause" : "resume",steps,tick,int(frame.mTick));
            wasPaused=hold;
            tick=frame.mTick;
            paused+=hold;
            stopped+=frame.mStopped;
            notices+=unsigned(frame.mDiscrepancies.size());
            commands=delivery.command;
            // The ordinary discrepancy callback discards same-beat reports.
            // Compare each recorded beat to the freshly published history slot.
            while (compared<plan.reports.size() && plan.reports[compared].beat==frame.mBeat) {
                const auto& report=plan.reports[compared++];
                SimChecksum actual{};
                Require(frame.mBeat%SIM_ChecksumPeriod(sim)==0 &&
                        SIM_ReadChecksum(sim,frame.mBeat,actual),"missing published sync");
                if (actual==report.value) ++matched;
                else if (first<0) first=int(frame.mBeat);
            }
        };
        while (!control.Finished() && !(early && first>=0)) {
            auto previous=steps;
            Require(control.Step() && steps==previous+1,"missing step");
        }
        Require(opening==unsigned(replay.initialSync),"opening count");
        if (steps==replay.beats)
            Require(commands==plan.commands.size() && compared==plan.reports.size() &&
                    control.Finished() && client.AtReplayEnd() && !control.Step() && !client.TryAdvance() &&
                    sim.mBeat==steps+opening && sim.mTick==tick,"replay end");
        if (trace && steps==replay.beats) {
            const bool complete=client.publishedStop;
            delivery.finishing=true;
            client.onFrame=[&](const SimFrame& frame) {
                Require(frame.mBeat+1==opening+steps+control.TailFrames() &&
                        frame.mTick==sim.mTick && client.beat==steps,"terminal clock");
                traceFrame(frame);
            };
            control.FinishStream();
            const unsigned tail=control.TailFrames();
            control.FinishStream();
            Require(control.TailFrames()==tail && control.Beat()==replay.beats &&
                    sim.mStopped && client.publishedStop && (complete ? !tail : tail>0 && tail<=2 && sim.mOthersEjected),
                    "terminal stop");
            std::printf("PC terminal frames %u tick %d stopped %d\n",tail,int(sim.mTick),int(sim.mStopped));
        }
        control.End();
        Require(control.EndRequested() && !control.Step(),"observer stop");
        client.onFrame={};
    }
};
} // namespace

int main(int argc,char** argv) {
    const bool untilMismatch=argc==4 && !std::strcmp(argv[3],"--trace-first-difference");
    const bool trace=untilMismatch || (argc==4 && !std::strcmp(argv[3],"--trace"));
    const bool early=untilMismatch || (argc==4 && !std::strcmp(argv[3],"--first-difference"));
    if (argc!=3 && !trace && !early) {
        std::fputs("Usage: port64_pcreplay.exe GAME_ROOT FILE [--first-difference|--trace|--trace-first-difference]\n",stderr);
        return 2;
    }
    Result result;
    const char* phase="mount";
    try {
        UserUnit::RegisterReflection();
        StockGameData data(argv[1]);
        LocalReplay replay;
        phase="header";
        Require(replay.Open(argv[2]),"open replay");
        Schedule plan;
        plan.Read(argv[2],replay);
        phase="launch";
        std::string archives=std::string(argv[1])+"/gamedata";
        int status=stockreplay::Run(replay,[&](Sim& sim,stockreplay::Client& client,stockreplay::Playback& control) {
            phase="playback";
            result.Play(sim,client,control,replay,plan,early,trace);
            phase="shutdown";
        },archives.c_str());
        if (status) return 1;
        std::printf("PC replay steps %u/%u ticks %d opening %u paused %u stopped %u commands %u/%zu "
                    "startup %u trailing %u\n",result.steps,replay.beats,result.tick,result.opening,
                    result.paused,result.stopped,result.commands,plan.commands.size(),plan.startup,plan.trailing);
        std::printf("PC sync matched %u different %u total %zu first %d notices %u\n",
                    result.matched,result.compared-result.matched,plan.reports.size(),result.first,result.notices);
        if (result.first>=0) return 3;
        return result.compared?0:4;
    } catch (const std::exception&) {
        // A game error may contain private paths, player names or Lua text.
        std::fprintf(stderr,"PC replay failed during %s after %u steps and %u commands\n",
                     phase,result.steps,result.commands);
        return 1;
    }
}
