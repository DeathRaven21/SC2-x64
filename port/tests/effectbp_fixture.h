#pragma once
#include "blueprint_vm.h"

namespace effectbp {
void Setup(bool binary);
void Finish();
std::string Apply(bptest::Environment&,int,bool);

inline std::string Synthetic(int i) {
    if (i<3) return "{}";
    std::string s=R"({BlueprintId="FX\\NAME)",name=std::to_string(i);
    s+=name+R"(",HighFidelity=false,MedFidelity=false,LowFidelity=false,
                  Lifetime=2.25,SortOrder=-10.5,LODCutoff=42,unknown=91,)";
    switch (i%3) {
    case 0: {
        s+=R"(Blendmode=5,Repeattime=9,TextureStripcount=1,TextureFramecount=4,
              Texture="long texture filename",RampTexture="ramp",DistortionMapTexture="noise",
              LocalVelocity=true,LocalAcceleration=true,Gravity=true,AlignRotation=true,
              AlignToBone=true,EmitIfVisible=false,ParticleResistance=true,CatchupEmit=false,
              CreateIfVisible=true,Flat=true,InterpolateEmission=false,SnapToWaterline=true,
              OnlyEmitOnWater=true,)";
        const char* curves[]{
            "SizeCurve", "XDirectionCurve", "YDirectionCurve",
            "ZDirectionCurve", "EmitRateCurve", "LifetimeCurve",
            "VelocityCurve", "XAccelCurve", "YAccelCurve",
            "ZAccelCurve", "ResistanceCurve", "StartSizeCurve",
            "EndSizeCurve", "InitialRotationCurve", "RotationRateCurve",
            "FrameRateCurve", "TextureSelectionCurve", "XPosCurve",
            "YPosCurve", "ZPosCurve", "RampSelectionCurve",
            "DistMapScaleCurve", "DistMapBeginStrengthCurve", "DistMapEndStrengthCurve",
            "DistMapUShiftRateCurve", "DistMapVShiftRateCurve", "DistMapRotationRateCurve"
        };
        unsigned n=unsigned(i);
        for (auto field:curves) {
            ++n;
            s+=std::string(field)+"={XRange="+std::to_string(n)+",Keys={";
            for (unsigned j=0;j<n%5;++j)
                s+="{x="+std::to_string(j)+",y="+std::to_string(n+j)+",z=-0.625},";
            s+="}},";
        }
        break;
    }
    case 1:
        s+=R"(BlendMode=2,Size=1.5,TrailLength=-3.25,TextureRepeatRate=10.5,
              RepeatTexture="a long repeating texture",RampTexture="a long ramp texture",
              EmitIfVisible=false,CatchupEmit=false,)";
        break;
    case 2:
        s+=R"(Blendmode=2,Length=42,Thickness=2,TextureName="another long filename",
              RepeatRate=0.125,UShift=0.25,VShift=-0.5,
              StartColor={x=0,y=0.25,z=0.5,w=1},EndColor={x=1,y=0.5,z=0.25,w=0},)";
        break;
    }
    return s+"}";
}

inline int Run(int argc,char** argv) {
    bool binary=bptest::InputMode(argc,argv);
    Setup(binary);
    bptest::Environment env;
    if (binary) {
        std::string path,kind;
        while (env.Next(path,kind)) {
            int type=kind=="EmitterBlueprint" ? 0 : kind=="TrailEmitterBlueprint" ? 1 :
                     kind=="BeamBlueprint" ? 2 : -1;
            if (type<0) return 3;
            bptest::Print(Apply(env,type,false),true);
        }
    } else {
        int n=argc>1 ? std::atoi(argv[1]) : 192;
        for (int i=0;i<n;++i) {
            env.Synthetic(Synthetic(i));
            bptest::Print(Apply(env,i%3,true),false);
        }
    }
    Finish();
    return 0;
}
} // namespace effectbp
