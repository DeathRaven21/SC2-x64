#include "scoreboard_native.h"
int main(int argc,char** argv) {
    return scoreboard::Run<scoreboard::Native,scoreboard::Actions>(argc,argv);
}
