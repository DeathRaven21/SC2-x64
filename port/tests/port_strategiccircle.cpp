#include "../src/moho/StrategicCircle.h"
#include "strategiccircle_fixture.h"
#include <type_traits>

int main(int argc,char** argv) {
    using namespace Moho;
    static_assert(std::is_trivially_default_constructible_v<draw::Circle2f>);
    return strategiccircle::Run<draw::Point2>(argc,argv,[](const auto& points) {
        return StrategicCircle(points,strategiccircle::Draw);
    });
}
