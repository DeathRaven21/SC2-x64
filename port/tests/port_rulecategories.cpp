#include "rule_categories.h"
int main(int argc,char** argv) {
    return rulecategories::Run<rulecategories::Fixture>(argc>1 ? std::atoi(argv[1]) : 128);
}
