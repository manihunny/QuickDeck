#pragma once

#include <switch.h>

namespace qd {

struct RadioState {
    bool wifi = false;
    bool bt = false;
    bool nfc = false;
    bool wifiKnown = false;
    bool btKnown = false;
    bool nfcKnown = false;
};

inline bool g_nifmOk = false;
inline bool g_btmOk = false;
inline bool g_nfcOk = false;
inline bool g_lblOk = false;
inline bool g_setsysOk = false;
inline bool g_apmOk = false;
inline bool g_busy = false;

inline void initServices() {
    g_nifmOk = R_SUCCEEDED(nifmInitialize(NifmServiceType_System));
    g_btmOk = R_SUCCEEDED(btmInitialize());
    g_nfcOk = R_SUCCEEDED(nfcInitialize(NfcServiceType_System));
    g_lblOk = R_SUCCEEDED(lblInitialize());
    g_setsysOk = R_SUCCEEDED(setsysInitialize());
    g_apmOk = R_SUCCEEDED(apmInitialize());
}

inline void exitServices() {
    if (g_apmOk) {
        apmExit();
        g_apmOk = false;
    }
    if (g_setsysOk) {
        setsysExit();
        g_setsysOk = false;
    }
    if (g_lblOk) {
        lblExit();
        g_lblOk = false;
    }
    if (g_nfcOk) {
        nfcExit();
        g_nfcOk = false;
    }
    if (g_btmOk) {
        btmExit();
        g_btmOk = false;
    }
    if (g_nifmOk) {
        nifmExit();
        g_nifmOk = false;
    }
}

/*
 * Tesla overlays are not applets: appletGetOperationMode() stays Handheld.
 * Status Monitor / sys-clk use APM: Boost ~= docked TV mode.
 */
inline bool isDocked() {
    if (!g_apmOk) {
        return false;
    }
    ApmPerformanceMode mode = ApmPerformanceMode_Invalid;
    if (R_FAILED(apmGetPerformanceMode(&mode))) {
        return false;
    }
    return mode == ApmPerformanceMode_Boost;
}

inline bool wifiGet(bool *out) {
    if (!g_nifmOk || !out) {
        return false;
    }
    return R_SUCCEEDED(nifmIsWirelessCommunicationEnabled(out));
}

inline bool btIsRadioOn(BtmState st) {
    /* Only explicit RadioOff* / NotInitialized count as off. */
    switch (st) {
        case BtmState_NotInitialized:
        case BtmState_RadioOff:
        case BtmState_RadioOffMinorSlept:
        case BtmState_RadioOffSlept:
            return false;
        default:
            return true;
    }
}

inline bool btGet(bool *out) {
    if (!g_btmOk || !out) {
        return false;
    }
    BtmState st = BtmState_NotInitialized;
    if (R_FAILED(btmGetState(&st))) {
        return false;
    }
    *out = btIsRadioOn(st);
    return true;
}

inline Result nfcSetEnabledRaw(bool enable) {
    Service *iface = nfcGetServiceSession_Interface();
    if (!iface || !serviceIsActive(iface)) {
        return MAKERESULT(Module_Libnx, LibnxError_NotInitialized);
    }
    u8 v = enable ? 1 : 0;
    if (hosversionAtLeast(4, 0, 0)) {
        return serviceDispatchIn(iface, 500, v);
    }
    return serviceDispatchIn(iface, 100, v);
}

inline bool nfcGet(bool *out) {
    if (!g_nfcOk || !out) {
        return false;
    }
    return R_SUCCEEDED(nfcIsNfcEnabled(out));
}

inline bool waitUntil(bool (*getter)(bool *), bool want, u32 tries, u64 delayNs) {
    for (u32 i = 0; i < tries; i++) {
        bool cur = !want;
        if (getter(&cur) && cur == want) {
            return true;
        }
        svcSleepThread(delayNs);
    }
    bool cur = false;
    return getter(&cur) && cur == want;
}

/* Returns true only if final HW state matches `on`. */
inline bool wifiSet(bool on) {
    if (!g_nifmOk) {
        return false;
    }
    bool cur = false;
    if (wifiGet(&cur) && cur == on) {
        return true;
    }
    if (R_FAILED(nifmSetWirelessCommunicationEnabled(on))) {
        return false;
    }
    if (waitUntil(wifiGet, on, 20, 50000000ULL)) {
        return true;
    }
    /* One retry. */
    (void)nifmSetWirelessCommunicationEnabled(on);
    return waitUntil(wifiGet, on, 20, 50000000ULL);
}

inline bool btSet(bool on) {
    if (!g_btmOk) {
        return false;
    }
    bool cur = false;
    if (btGet(&cur) && cur == on) {
        return true;
    }
    if (R_FAILED(on ? btmEnableRadio() : btmDisableRadio())) {
        return false;
    }
    /* BT state machine is slow. */
    if (waitUntil(btGet, on, 40, 50000000ULL)) {
        return true;
    }
    (void)(on ? btmEnableRadio() : btmDisableRadio());
    return waitUntil(btGet, on, 40, 50000000ULL);
}

inline bool nfcSet(bool on) {
    if (!g_nfcOk) {
        return false;
    }
    bool cur = false;
    if (nfcGet(&cur) && cur == on) {
        return true;
    }
    if (R_FAILED(nfcSetEnabledRaw(on))) {
        return false;
    }
    if (waitUntil(nfcGet, on, 20, 50000000ULL)) {
        return true;
    }
    (void)nfcSetEnabledRaw(on);
    return waitUntil(nfcGet, on, 20, 50000000ULL);
}

inline void readRadios(RadioState *st) {
    if (!st) {
        return;
    }
    st->wifi = false;
    st->bt = false;
    st->nfc = false;
    st->wifiKnown = wifiGet(&st->wifi);
    st->btKnown = btGet(&st->bt);
    st->nfcKnown = nfcGet(&st->nfc);
}

/* Toggle one radio relative to current HW, then return fresh state. */
inline void toggleWifi(RadioState *out) {
    bool cur = false;
    if (wifiGet(&cur)) {
        (void)wifiSet(!cur);
    }
    readRadios(out);
}

inline void toggleBt(RadioState *out) {
    bool cur = false;
    if (btGet(&cur)) {
        (void)btSet(!cur);
    }
    readRadios(out);
}

inline void toggleNfc(RadioState *out) {
    bool cur = false;
    if (nfcGet(&cur)) {
        (void)nfcSet(!cur);
    }
    readRadios(out);
}

/* --- Display --- */

inline bool consoleBrightGet(float *out) {
    if (!g_lblOk || !out) {
        return false;
    }
    return R_SUCCEEDED(lblGetCurrentBrightnessSetting(out));
}

inline bool consoleBrightSet(float value) {
    if (!g_lblOk) {
        return false;
    }
    if (value < 0.0f) {
        value = 0.0f;
    }
    if (value > 1.0f) {
        value = 1.0f;
    }
    if (R_FAILED(lblSetCurrentBrightnessSetting(value))) {
        return false;
    }
    (void)lblApplyCurrentBrightnessSettingToBacklight();
    (void)lblSaveCurrentSetting();
    return true;
}

/*
 * Docked level via VI contrast + CMU luma (live HDMI).
 * Stock picture ≈ 0.0; raising the value brightens (confirmed on hardware).
 * Negative values are allowed so dimming below stock can be tried.
 * UI shows the raw float (not 0..100%), step 0.05, soft clamp only.
 */
inline u64 g_tvDispId = 0;
inline bool g_tvDispOk = false;

static constexpr float kTvLevelMin = -1.00f;
static constexpr float kTvLevelMax = 2.00f;
static constexpr float kTvLevelStep = 0.05f;
/* After sleep/power-off, restore stock level if stuck at full black. */
static constexpr float kTvLevelFailsafe = 0.00f;

inline bool ensureTvDisplay() {
    if (g_tvDispOk) {
        return true;
    }
    Service *sys = viGetSession_ISystemDisplayService();
    if (!sys || !serviceIsActive(sys)) {
        return false;
    }
    ViDisplay disp{};
    Result rc = viOpenDisplay("External", &disp);
    if (R_FAILED(rc)) {
        rc = viOpenDefaultDisplay(&disp);
    }
    if (R_FAILED(rc)) {
        return false;
    }
    g_tvDispId = disp.display_id;
    g_tvDispOk = true;
    return true;
}

inline Result viGetDisplayFloat(u32 cmd_id, float *out) {
    Service *sys = viGetSession_ISystemDisplayService();
    return serviceDispatchInOut(sys, cmd_id, g_tvDispId, *out);
}

inline Result viSetDisplayFloat(u32 cmd_id, float value) {
    struct {
        float value;
        u32 pad;
        u64 display_id;
    } in = {value, 0, g_tvDispId};
    return serviceDispatchIn(viGetSession_ISystemDisplayService(), cmd_id, in);
}

inline float clampf(float v, float lo, float hi) {
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

inline bool tvBrightGet(float *out) {
    if (!out || !ensureTvDisplay()) {
        return false;
    }
    /* Prefer live contrast; luma as fallback. */
    if (R_SUCCEEDED(viGetDisplayFloat(3210, out))) {
        return true;
    }
    if (R_SUCCEEDED(viGetDisplayFloat(3216, out))) {
        return true;
    }
    *out = 0.0f;
    return true;
}

inline bool tvBrightSet(float value) {
    if (!ensureTvDisplay()) {
        return false;
    }
    value = clampf(value, kTvLevelMin, kTvLevelMax);
    Result rcContrast = viSetDisplayFloat(3211, value);
    Result rcLuma = viSetDisplayFloat(3217, value);
    return R_SUCCEEDED(rcContrast) || R_SUCCEEDED(rcLuma);
}

/*
 * If level is full black (-1.00), restore stock 0.00.
 * Overlay cannot run during sleep; call this on open and after a long tick gap (wake).
 */
inline bool tvLevelFailsafe() {
    if (!isDocked() || !ensureTvDisplay()) {
        return false;
    }
    float contrast = 0.0f;
    float luma = 0.0f;
    bool gotContrast = R_SUCCEEDED(viGetDisplayFloat(3210, &contrast));
    bool gotLuma = R_SUCCEEDED(viGetDisplayFloat(3216, &luma));
    if (!gotContrast && !gotLuma) {
        return false;
    }
    bool black =
        (gotContrast && contrast <= kTvLevelMin + 0.01f) ||
        (gotLuma && luma <= kTvLevelMin + 0.01f);
    if (!black) {
        return false;
    }
    return tvBrightSet(kTvLevelFailsafe);
}

inline bool brightnessGet(float *out) {
    return isDocked() ? tvBrightGet(out) : consoleBrightGet(out);
}

inline bool brightnessSet(float value) {
    return isDocked() ? tvBrightSet(value) : consoleBrightSet(value);
}

inline bool brightnessStep(int dir) {
    float cur = isDocked() ? 0.0f : 0.5f;
    if (!brightnessGet(&cur)) {
        return false;
    }
    float step = isDocked() ? kTvLevelStep : 0.10f;
    return brightnessSet(cur + dir * step);
}

inline bool autoBrightGet(bool *out) {
    /* ALS auto-brightness is console-screen only. */
    if (isDocked() || !g_lblOk || !out) {
        return false;
    }
    return R_SUCCEEDED(lblIsAutoBrightnessControlEnabled(out));
}

inline bool autoBrightSet(bool on) {
    if (isDocked() || !g_lblOk) {
        return false;
    }
    return R_SUCCEEDED(on ? lblEnableAutoBrightnessControl() : lblDisableAutoBrightnessControl());
}

} // namespace qd
