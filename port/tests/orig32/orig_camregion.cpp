#include "camera_region.h"

int main(int argc,char** argv) {
    return camregion::WithCamera(argc,argv,camregion::Run<camregion::Original>);
}
