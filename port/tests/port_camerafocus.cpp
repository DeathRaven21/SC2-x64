#include "camerafocus_native.h"

int main(int argc,char** argv) {
    return camfocus::Run<Moho::HeightMap>(argc,argv,[](const auto& t,const auto& map) {
        camfocus::Driver d(t,map);
        camfocus::Exercise(d,t);
    });
}
