#include "gpg/RType.h"
namespace fields {
struct Type final : gpg::RType {
    const char* GetName() const override { return "TestFields"; }
};
}
#include "rfieldorder_fixture.h"
int main(int argc,char** argv) { return fields::Run(argc,argv); }
