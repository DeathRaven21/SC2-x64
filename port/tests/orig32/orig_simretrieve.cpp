#include "simretrieve_original.h"

int main(int argc,char** argv) {
    return TestRefuel<retrieve::RunFlight>(argc,argv,retrieve::Run<retrieve::RunFlight>);
}
