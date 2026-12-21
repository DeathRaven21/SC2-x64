static void Dump(const Pad& p) {
    auto& s = p.GetControllerState();
    if (&s != &p.current_ || &p.GetPreviousControllerState() != &p.previous_ ||
        &p.LeftThumbstick() != &s.left || &p.RightThumbstick() != &s.right ||
        &p.LeftTrigger() != &s.leftTrigger || &p.RightTrigger() != &s.rightTrigger ||
        &p.LeftVibrationMotorSpeed() != &s.leftMotor || &p.RightVibrationMotorSpeed() != &s.rightMotor)
        std::abort();
    floats::Print(s);
    floats::Print(p.previous_);
    std::printf("%d %u ", p.axisDeadZone_, unsigned(p.triggerDeadZone_));
    floats::Print(p.axisExponent_);
    floats::Print(p.triggerExponent_);
    std::puts("");
}
static void Queries(const Pad& p) {
    std::printf("%d%d%d %d%d%d%d %d%d%d ", p.WasAnyButtonPressed(), p.WasAnyButtonReleased(),
        p.IsAnyButtonDown(), p.LeftThumbstickChanged(), p.RightThumbstickChanged(),
        p.LeftTriggerChanged(), p.RightTriggerChanged(), p.IsConnected(), p.JustConnected(), p.JustDisconnected());
    for (int j = 0; j < 14; ++j) {
        Button b = Button(j);
        unsigned flags = p.IsButtonPressed(b) | p.IsButtonReleased(b)<<1 |
                         p.IsButtonDown(b)<<2 | p.IsButtonUp(b)<<3;
        std::putchar("0123456789abcdef"[flags]);
    }
    std::puts("");
}
static void Filtered(const Pad& p) {
    auto& s = p.current_;
    std::printf("%d %d %d %d %u %u ", s.left.x, s.left.y, s.right.x, s.right.y,
        unsigned(s.leftTrigger.value), unsigned(s.rightTrigger.value));
}
static int Run(int n) {
    floats::Random rng{0x1c5026};
    Pad controller;
    Dump(controller);
    for (int i = 0; i < n; ++i) {
        controller.CopyCurrentStateToPreviousState();
        auto& s = controller.current_;
        int k = (i & 16383) * 4 - 32768;
        s.left = {int16_t(k), int16_t(k+1)};
        s.right = {int16_t(k+2), int16_t(k+3)};
        s.leftTrigger.value = uint8_t(i);
        s.rightTrigger.value = uint8_t(255-i);
        for (unsigned j = 0; j < 14; ++j)
            s.buttons[j] = i%11 == 0 ? 0 : (i & (1<<j)) ? uint8_t(1 + rng.Next()%255) : 0;
        s.connected = (i & 2) != 0;
        if (i%2) s.rawLeft = s.left;
        if (i%3) s.rawRight = s.right;
        if (i%5) s.rawLeftTrigger = s.leftTrigger;
        if (i%7) s.rawRightTrigger = s.rightTrigger;
        s.vibrationPending = false;
        controller.SetLeftVibrationMotorSpeed(i%4 == 0 ? s.leftMotor.speed : uint16_t(rng.Next()));
        controller.SetRightVibrationMotorSpeed(i%6 == 0 ? s.rightMotor.speed : uint16_t(rng.Next()));
        Queries(controller);
        Pad copy(controller);
        copy.ApplyDeadZones();
        Dump(copy);
        Pad assigned;
        assigned = controller;
        assigned.ApplyExponential();
        Filtered(assigned);
        copy.ApplyExponential();
        Filtered(copy);
        copy.SetConnectedStateTo(i%3 != 0);
        Queries(copy);
        copy = assigned;
        copy.axisDeadZone_ = int16_t(rng.Next()%32767);
        copy.triggerDeadZone_ = uint8_t(rng.Next()%255);
        copy.ApplyDeadZones();
        Filtered(copy);
        copy.axisExponent_ = 0.25f + (i%95) * 0.015625f;
        copy.triggerExponent_ = 0.125f + (i%127) * 0.015625f;
        Pad second(copy);
        assigned = second;
        assigned.ApplyExponential();
        Filtered(assigned);
        if (i%128 == 0) Dump(assigned);
        floats::Print(Power((rng.Next()%65536) / 65535.0f, float(i%73)/13));
        std::puts("");
    }
    return 0;
}
