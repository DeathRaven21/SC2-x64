#include "../src/moho/EngineStats.h"
#include "statstorage_fixture.h"

struct Node : Moho::TDatTreeItem<Node> {
    U index;
    explicit Node(U i) : TDatTreeItem(this), index(i) {
        Check(!Parent() && !FirstChild() && NextSibling() == this);
    }
};
static void CheckRecursive() {
    std::recursive_mutex mutex;
    std::lock_guard first(mutex);
    std::unique_lock second(mutex, std::try_to_lock);
    Check(second.owns_lock());
}
static U Sign(int result) { return U((result > 0) - (result < 0)); }
static void Compare(const std::string& a, const std::string& b, U start, U count) {
    std::vector<std::string> v{a, b};
    auto& first = v[0];
    auto& second = v[1];
    auto length = first.size() < second.size() ? first.size() : second.size();
    floats::Print(Sign(std::char_traits<char>::compare(first.data(), second.data(), length)));
    floats::Print(Sign(first.compare(start, count, second.data(), second.size())));
    floats::Print(U(first != second.c_str()));                                 // 0x84a160
    floats::Print(Sign(first.compare(second)));
    floats::Print(U(first == second));
}
#include "statstorage_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? std::atoi(argv[1]) : 4096); }
