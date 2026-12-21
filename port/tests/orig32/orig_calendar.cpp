#include "calendar.h"
#include "../calendar_fixture.h"

static void Prepare() {
    calendar32::Prepare();
    Check(Call64(0x40c340) == 1000000);
    Tick infinite{};
    Check(Call(0x40ede0, {}, {P(&infinite)}) == P(&infinite));
    Check(infinite == (std::numeric_limits<Tick>::max)());
}
static void Messages() {
    // Exercise the original constructors, virtual what() and destruction.
    // The invalid combination path has its own text in the date constructor.
    for (U fn : {0x40d940, 0x40e000, 0x40e940}) {
        U object[10]{};
        Check(Call(fn, {0, P(object)}) == P(object));
        auto* vt = reinterpret_cast<U*>(object[0]);
        std::puts(reinterpret_cast<const char*>(Call(vt[1], {0, P(object)})));
        Call(vt[0], {0, P(object)}, {0});
    }
    std::puts(reinterpret_cast<const char*>(0x133abf8));
}
static void Specials(int tag) {
    constexpr U ctors[]{0x40cfa0, 0x40cee0, 0x40cf00, 0x40cf50, 0x40cf20};
    Tick value{}, other{};
    U day{};
    Call(0x40cfc0, {}, {P(&value), U(tag)});
    Call(ctors[U(tag) > 4 ? 0 : tag], {}, {P(&other)});
    Check(value == other);
    Print(value);
    Call(0x40d130, {}, {P(&day), U(tag)});
    Print(day);
    Call(0x40eb90, {0, P(&day)}, {U(tag)});
    Print(day);
    Call(0x40ec40, {}, {P(&value), U(tag)});
    Print(value);
}
static void Difference(Tick a, Tick b) {
    U lt = Call(0x40c270, {}, {P(&a), P(&b)});
    U le = Call(0x40c2f0, {}, {P(&a), P(&b)});
    Check(lt == Call(0x40c2b0, {0, P(&a)}, {P(&b)}));
    Print(lt + 2u * le);
    Print(Call(0x40c3e0, {}, {Lo(a), Hi(a)}));
    U invalid = Call(0x40c3b0, {}, {Lo(a), Hi(a)});
    U positive = Call(0x40cba0, {}, {Lo(a), Hi(a)});
    U negative = Call(0x40cbd0, {}, {Lo(a), Hi(a)});
    U infinite = Call(0x40cc00, {0, P(&a)});
    U special = Call(0x40c370, {0, P(&a)});
    Check(Call(0x40cae0, {0, P(&a)}) == special);
    Check(Call(0x40cb60, {0, P(&a)}) == invalid);
    Check(Call(0x40ba60, {0, P(&a)}) == positive && Call(0x40ba90, {0, P(&a)}) == positive);
    Print(special + 2u * infinite + 4u * invalid + 8u * positive + 16u * negative);
    Tick result{}, other{};
    Check(Call(0x40c470, {}, {P(&result), P(&a), P(&b)}) == P(&result));
    Check(Call(0x40c700, {0, P(&a)}, {P(&other), P(&b)}) == P(&other) && result == other);
    Check(Call(0x40c870, {0, P(&a)}, {P(&other), P(&b)}) == P(&other) && result == other);
    Print(result);
    Print(Call64(0x40c350, {0, P(&a)}));
    Check(Call(0x40c6e0, {0, P(&other)}, {Lo(a), Hi(a)}) == P(&other) && other == a);
    Check(Call64(0x40ce00, {}, {Lo(a), Hi(a)}) == Wide(a));
    Check(Call64(0x40ce10, {0, P(&a)}) == Wide(a) && Call64(0x40c450, {0, P(&a)}) == Wide(a));
}
static void Combine(U day, Tick ticks) {
    Tick out{};
    Call(0x40cc60, {0, P(&ticks)}, {P(&out), P(&day)});
    Print(out);
    Call(0x40ce30, {0, P(&out)}, {P(&day), P(&ticks)});
    Print(out);
}
static void Parts(int h, int m, int s, Tick us) {
    auto args = {U(h), U(m), U(s), Lo(us), Hi(us)};
    Wide result = Call64(0x40c8d0, {}, args);
    Wide other{};
    for (U fn : {0x40c9d0, 0x40ca10})
        Check(Call(fn, {0, P(&other)}, args) == P(&other) && result == other);
    Print(result);
}
static Wide UnixUs(Wide ft) { return Call64(0x40bad0, {}, {P(&ft)}); }

static void CheckDate(Small y, Small m, U choice) {
    U leap = Call(0x40d2b0, {}, {y});
    U length = Call(0x40d2f0, {}, {y, m});
    Small day = Small(choice ? (choice % length + 1) : length);
    auto field = [](Small v, U address) {
        Small value{};
        Call(address, {0, P(&value)}, {v});
        Check(value == v);
    };
    field(day, 0x40da50);
    field(day, 0x40da90);
    field(day, 0x40dad0);
    field(m, 0x40e110);
    field(m, 0x40e150);
    field(m, 0x40e190);
    field(y, 0x40eae0);
    field(y, 0x40eb20);
    U value{};
    Check(Call(0x40d380, {0, P(&value)}, {y, m, day}) == P(&value));
    Small date[]{y, m, day};
    Check(value == Call(0x40d190, {}, {P(date)}));
    Print(value | Wide(length) << 32 | Wide(leap) << 40);
}
static Tick Clock(Wide ft) {
    calendar32::fileTime = ft;
    Tick value = calendar32::Current(), other{};
    for (U fn : {0x40c230, 0x40c250}) {
        Check(Call(fn, {}, {P(&other)}) == P(&other));
        Check(value == other);
    }
    Print(value);
    Print(UnixUs(ft));
    return value;
}
static void Wait(Tick deadline, Tick) {
    calendar32::reads = 0;
    Print(Call(0x40c560, {}, {P(&deadline)}));
    Check(calendar32::reads == (deadline == (std::numeric_limits<Tick>::max)() ? 0u : 1u));
}
#include "../calendar_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return Run(argc > 1 ? std::atoi(argv[1]) : 8601);
}
