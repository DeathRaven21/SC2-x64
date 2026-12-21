#include "GameTime.h"
#include <chrono>
#include <cstring>

namespace Moho {

GameDateTime GameDateTime::Capture(const Source* source) {
    GameDateTime result{};
    // The CRT samples time twice. The calendar and fractional time can
    // therefore straddle consecutive seconds at a second boundary.
    result.timestamp=source ? source->now() : std::time(nullptr);
    if (source) source->sample(result.seconds,result.milliseconds);
    else {
        using namespace std::chrono;
        const auto now=duration_cast<std::chrono::milliseconds>(
            system_clock::now().time_since_epoch()).count();
        result.seconds=uint64_t(now/1000);
        result.milliseconds=uint32_t(now%1000);
    }
    return result;
}

bool GameDateTime::Local(LocalDate& out) const {
    const std::time_t time=timestamp;
    std::tm local{};
    if (time<0 || localtime_s(&local,&time)) return false;
    out.year=uint16_t(local.tm_year+1900);
    out.month=uint8_t(local.tm_mon+1);
    out.day=uint8_t(local.tm_mday);
    out.hour=uint8_t(local.tm_hour);
    out.minute=uint8_t(local.tm_min);
    out.second=uint8_t(local.tm_sec);
    out.weekday=uint8_t(local.tm_wday);
    out.yearday=uint16_t(local.tm_yday);
    return true;
}

bool GameDateTime::UTC(std::tm& out) const {
    const std::time_t time=timestamp;
    return time>=0 && !gmtime_s(&out,&time);
}

double GameDateTime::Since(const GameDateTime& earlier) const {
    auto value=[](const GameDateTime& t) {
        // FILD loads the two integer parts exactly. The subsequent FADD
        // rounds their sum once, as does this unsigned conversion.
        return double(t.seconds)+t.milliseconds*0.001;
    };
    return value(*this)-value(earlier);
}

std::string LogTimestamp(std::time_t now) {
    char text[32]{};
    if (now<0 || ctime_s(text,sizeof text,&now)!=0) return {};
    if (auto* end=std::strchr(text,'\n')) *end=0;
    return text;
}

} // namespace Moho
