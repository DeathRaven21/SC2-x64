using floats::Print;
static void State(const Camera& c,bool full=false) {
    Print(c.pose);
    Print(c.matrices.projection);
    Print(c.matrices.view);
    Print(c.matrices.viewProjection);
    Print(c.inverseProjection);
    Print(c.inverseView);
    Print(c.inverseViewProjection);
    Print(c.lod);
    Print(c.width);
    Print(c.scaled);
    Print(c.pixel);
    Print(c.origin);
    Print(c.size);
    std::puts("");
    if (full) {
        planes::Dump(c.local);
        planes::Dump(c.world);
    }
}

static int Exercise(int count) {
    Print(Camera::defaultLOD);
    Print(Camera::fpsFov);
    std::puts("");
    State(Camera{},true);
    Print(Clip());
    Execute("cam_MinNearClipNIS 3.125");
    Print(Clip());
    Execute("cam_MinNearClipNIS 2.5");
    Print(Clip());
    Execute("cam_DefaultLOD 2.5");
    Execute("cam_FPSFOV = 67.125");
    Print(Camera::defaultLOD);
    Print(Camera::fpsFov);
    std::puts("");
    // Distinguish the two operand orders when projections produce NaNs.
    floats::Random special{0x520ff0};
    for (int i=0;i<64;++i) {
        gpg::Matrix4 a{},b{};
        for (auto m:{&a,&b}) for (auto& row:m->row) for (auto& v:row)
            v=special.Next()%3 ? special.Value() : floats::FromBits(special.Next()|0x7fc00000u);
        Print(MultiplyMatrices(a,b));
        std::puts("");
    }
    floats::Random random{0x48da50};
    auto vec=[&]() { return gpg::Vector3{random.Value(),random.Value(),random.Value()}; };
    for (int i=0;i<count;++i) {
        gpg::Vector3 eye=vec(),target=vec(),up=vec();
        auto scaled=[&]() { return random.Value()*.001f; };
        Pose pose{{scaled(),scaled(),scaled(),scaled()},vec()};
        Point2 pos{random.Value(),random.Value()},point{random.Value(),random.Value()};
        int w=int(random.Next()%8000+1),h=int(random.Next()%8000+1);
        float aspect=float(w)/float(h);
        float z0=-1-std::fabs(random.Value()),z1=-1000-std::fabs(random.Value());
        float horizontal=1.f+scaled(),vertical=1.f+scaled();
        gpg::Matrix4 m{};
        for (auto& row:m.row) for (auto& v:row) v=random.Value();
        gpg::Rect2f rect{random.Value(),random.Value(),random.Value(),random.Value()};
        switch (i%24) {
        case 0: m={}; break;
        case 1: eye=target; break;
        case 2: up={}; break;
        case 3: eye={}; target={0,0,1}; up=target; break;
        case 4: up=eye-target; break;
        case 5: horizontal=vertical; aspect=1; break;
        case 6: aspect=.25f; break;
        case 7: pose={{1,0,0,0},{}}; break;
        case 8: m={{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}}; break;
        case 9: m={{{1,0,0,0},{1,0,0,0},{0,0,1,0},{0,0,0,1}}}; break;
        case 10: w=-w; h=-h; break;
        case 11: rect={0,0,float(w),float(h)}; break;
        case 12: eye={0,0,0}; target={0,0,0}; up={0,0,0}; break;
        case 13: rect={0,0,0,0}; break;
        case 14: pos={}; point={float(w)*.5f,float(h)*.5f}; break;
        case 15: horizontal=vertical=0; break;
        case 16: aspect=0; break;
        case 17: z0=z1; break;
        case 18: eye={-0.f,0,-0.f}; target={1,0,0}; up={1,0,0}; break;
        case 19: up={1,1,1}; eye=up; target={}; break;
        case 20: w=0; break;
        case 21: h=0; break;
        case 22: rect.x0=rect.x1; break;
        default: break;
        }
        gpg::Matrix3 axes{{{m.row[0][0],m.row[0][1],m.row[0][2]},
                           {m.row[1][0],m.row[1][1],m.row[1][2]},
                           {m.row[2][0],m.row[2][1],m.row[2][2]}}};
        Print(RigidInverse(m));
        Print(RotationFromMatrix(axes));
        Print(RotationFromAxes(axes));
        Print(LookAtMatrix(eye,target,up));
        Print(LookAtView(eye,target,up));
        auto perspective=Perspective(horizontal,vertical,z0,z1,aspect);
        Print(perspective);
        std::puts("");

        Camera camera(pose,m);
        State(camera,true);
        camera.SetViewport(pos,{float(w),float(h)});
        camera.SetLOD(scaled());
        State(camera);
        camera.SetProjection(perspective);
        State(camera,true);
        Print(camera.Project(eye,rect));
        Print(camera.Project(eye));
        Print(camera.ScreenRay(point,rect));
        Print(camera.ScreenRay(point));
        std::puts("");
        planes::Dump(camera.Selection(rect));

        Camera other;
        other.SetViewport(pos,{float(w),float(h)});
        other.SetFPS(aspect);
        State(other);
        other.SetLookAt(eye,target,up);
        State(other,true);
        other.SetOrthographic(w,h,z0,z1);
        State(other);
        other.SetPose(pose);
        State(other);
        other.Update(other.pose,other.matrices.projection);
        State(other);
    }
    return 0;
}
