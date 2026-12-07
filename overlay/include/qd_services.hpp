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
inline bool g_busy = false;

inline void initServices() {
    g_nifmOk = R_SUCCEEDED(nifmInitialize(NifmServiceType_System));
    g_btmOk = R_SUCCEEDED(btmInitialize());
    g_nfcOk = R_SUCCEEDED(nfcInitialize(NfcServiceType_System));
    g_lblOk = R_SUCCEEDED(lblInitialize());
}

inline void exitServices() {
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

inline bool brightnessGet(float *out) {
    if (!g_lblOk || !out) {
        return false;
    }
    return R_SUCCEEDED(lblGetCurrentBrightnessSetting(out));
}

inline bool brightnessSet(float value) {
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

inline bool brightnessStep(int dir) {
    float cur = 0.5f;
    if (!brightnessGet(&cur)) {
        return false;
    }
    return brightnessSet(cur + dir * 0.10f);
}

inline bool autoBrightGet(bool *out) {
    if (!g_lblOk || !out) {
        return false;
    }
    return R_SUCCEEDED(lblIsAutoBrightnessControlEnabled(out));
}

inline bool autoBrightSet(bool on) {
    if (!g_lblOk) {
        return false;
    }
    return R_SUCCEEDED(on ? lblEnableAutoBrightnessControl() : lblDisableAutoBrightnessControl());
}

} // namespace qd
