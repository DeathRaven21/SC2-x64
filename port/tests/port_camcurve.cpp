#include "../src/moho/CameraCurve.h"
#include "camcurve_fixture.h"

int main(int argc,char** argv) {
    return camcurve::Run(argc,argv,Moho::CameraHermiteBasis,Moho::CameraZoomLog,[](auto& m,float t,auto* p) {
        return Moho::EvaluateCameraCurve(m,t,p[0],p[1],p[2],p[3]);
    });
}
