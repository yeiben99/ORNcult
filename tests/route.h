// Diagnostic binary only. Exercise the original transition handlers by
// supplying the clear flags at their checks after 240 gameplay iterations.
void routeProbe() {
    static int loops;
    static bool fading;
    if (pc == 0x5014a || pc == 0x50186)
        fading = true;
    if (fading && pc == 0x51970) {
        if (!prefs::outside())
            stop("HUD lost during exit fade");
        if (!reg[0]) {
            fprintf(logFile, "F%d HUD fade OK\n", frame);
            fading = false;
        }
    }
    if (pc == 0x59584)
        fprintf(logFile, "F%d ending\n", frame);
    if (pc == 0x50046 && frame > 500)
        fprintf(logFile, "F%d returned\n", frame);
    if (pc != 0x52372 && pc != 0x52552)
        return;
    if (rw(0x52686) || ++loops < 240)
        return;
    loops = 0;
    fprintf(logFile, "F%d injected %u/%u\n", frame, rw(0x704a), rw(0x7120));
    if (pc == 0x52372) {
        if (rw(0x704a) == 6)
            ww(0x716c, 1);
        ww(0x716a, 0);
        ww(0x7166, 1);
    } else {
        ww(0x7000, 0xf800);
    }
}

