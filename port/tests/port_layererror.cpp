#include "gpg/LayerError.h"
#include "float_fixture.h"
#include <type_traits>
static_assert(!std::is_same_v<gpg::ial::Error,gpg::gal::Error>);

static void Classes() {
    gpg::ial::Class a, b(a);
    gpg::gal::Class g;
    if (&(b=a) != &b || sizeof(g) != sizeof(void*)) std::abort();
}
template<class T>
static void Show(const T& e) {
    const std::exception& base = e;
    std::printf("%s/%d/%s\n", e.whatFile(), e.whatLine(), base.what());
}
static void Errors(const std::string& f, int l, const std::string& m) {
    gpg::ial::Error a;
    gpg::gal::Error g;
    Show(a);
    Show(g);
    gpg::ial::Error b(f,l,m);
    gpg::gal::Error h(f,l,m);
    Show(b);
    Show(h);
    auto copy = b;
    a = b;
    b = gpg::ial::Error();
    Show(a);
    Show(copy);
    Show(b);
}
#include "layererror_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? std::atoi(argv[1]) : 5000); }
