#include "PerformanceLog.h"
#include "gpg/FileStream.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include "gpg/TextIO.h"
#include "GameTime.h"

namespace Moho {

void BeginLoggingStats(EngineStats& stats,const char* filename) { // 0x419520
    if (filename && *filename) stats.mLogName=filename;
    stats.mLogging=true;
    stats.mFrame=0;
}
void LogStatFrame(EngineStats& stats) { // 0x419560
    if (stats.Root()) SampleStats(*stats.Root(),stats.mFrame);
    stats.mFrame=int(unsigned(stats.mFrame)+1);
}

void PulseStatFrame(EngineStats& stats) { // 0x419db0
    if (stats.Root()) PulseStats(*stats.Root(),STAT_PULSE_FRAME);
    if (stats.mLogging) LogStatFrame(stats);
}

static std::string LogPrefix(std::time_t now) { // 0x4a1d80
    std::tm local{};
    localtime_s(&local,&now);
    return gpg::STR_Printf("%4d-%02d-%02d.%02d-%02d",local.tm_year+1900,local.tm_mon+1,
                           local.tm_mday,local.tm_hour,local.tm_min);
}

static float WriteScores(EngineStats& stats,gpg::TextWriter& writer) {
    auto* sync=stats.GetItem("Sim_Sync",false);
    auto* dispatch=stats.GetItem("Sim_Dispatch",false);
    auto* frame=stats.GetItem("Frame_Time",false);
    stats.GetItem("Frame_FPS",false); // Lookup retained. Its result is unused.
    float simulationTime=0,frameTime=0;
    if (sync) simulationTime=SummarizeStat(*sync).average;
    if (dispatch) {
        auto s=SummarizeStat(*dispatch);
        if (s.count) simulationTime+=s.average;
    }
    if (frame) frameTime=SummarizeStat(*frame).average;
    const float simulationScore=10000.0f-simulationTime*50.0f;
    const float renderScore=10000.0f-frameTime*75.75757598876953f;
    const float composite=renderScore+simulationScore;
    writer.Printf("SupComMark (sim)       : %7.0f\n",double(simulationScore));
    writer.Printf("SupComMark (render)    : %7.0f\n",double(renderScore));
    writer.Printf("SupComMark (composite) : %7.0f\n",double(composite));
    writer.Printf("(Note: SupComMark scores represent overall system performance.  Higher is better.)\n\n");
    return composite;
}

static std::string FormatReport(const StatItem& root) {
    std::string report;
    std::vector<int> widths;
    AppendStatReport(root,report,0,widths);
    size_t total=1;
    for (int w : widths) total+=w;
    size_t indent=0;
    for (size_t depth=0;depth<widths.size();++depth) {
        const auto token=gpg::STR_Printf("*COLDEPTH%d*",int(depth));
        size_t start=0;
        while ((start=report.find(token,start))!=std::string::npos) {
            report.replace(start,token.size(),indent,' ');
            const auto lineEnd=report.find('\n',start);
            const auto marker=report.find("$$",start);
            if (marker<lineEnd && marker-start<=total)
                report.replace(marker,2,total-(marker-start),'.');
        }
        indent+=widths[depth];
    }
    return report;
}

float EndLoggingStats(EngineStats& stats,const PerformanceLogIO& io) { // 0x419580
    if (!stats.mLogging || stats.mLogName.empty()) {
        stats.mLogging=false;
        return 0.0f;
    }
    auto now=[&]() { return io.now ? io.now() : std::time(nullptr); };
    stats.mLogPath=LogPrefix(now())+"-"+stats.mLogName;
    auto stream=io.open ? io.open(stats.mLogPath.c_str())
                        : std::make_unique<gpg::FileStream>(stats.mLogPath.c_str(),gpg::Stream::ModeSend,0);
    gpg::TextWriter writer(stream.get());
    writer.Write("Stats Log Report \n\n");
    writer.Printf("Logged frames          : %d\n",stats.mFrame);
    writer.Printf("Timestamp              : %s\n\n",LogTimestamp(now()).c_str());
    const float score=WriteScores(stats,writer);
    if (stats.Root()) {
        writer.Write(FormatReport(*stats.Root()));
        ClearStatHistory(*stats.Root());
    }
    stats.mLogging=false;
    return score;
}

void LogStatTree(const StatItem& item,unsigned depth,void (*line)(const char*)) { // 0x419bc0
    for (auto* child=item.FirstChild();child;child=child->NextSibling()) {
        const auto text=std::string(4*depth,' ')+child->mName+": "+StatString(*child);
        if (line) line(text.c_str());
        else gpg::LOG_Printf("%s",text.c_str());
        LogStatTree(*child,depth+1,line);
    }
}

} // namespace Moho
