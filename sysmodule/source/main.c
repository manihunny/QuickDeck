/*
 * QuickDeck sysmodule: after wake, if TV level is full black (-1.00), restore 0.00.
 *
 * Safety (previous build hung sleep):
 * - NEVER touch VI during ReadySleep / ReadyShutdown / ReadySleepCritical
 * - ALWAYS pscPmModuleAcknowledge BEFORE any VI or FS
 * - Failsafe only after awaken, with a short settle delay
 */
#include <switch.h>

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#define INNER_HEAP_SIZE 0x40000
#define QD_PSC_MODULE_ID ((PscPmModuleId)126)

#define QD_TV_LEVEL_MIN (-1.00f)
#define QD_TV_LEVEL_FAILSAFE (0.00f)

u32 __nx_applet_type = AppletType_None;
u32 __nx_fs_num_sessions = 1;

static bool g_fsOk = false;
static bool g_viOk = false;
/* Set on sleep edge; cleared after a post-wake failsafe attempt. */
static bool g_pendingWakeFailsafe = false;

void __libnx_initheap(void) {
    static u8 inner_heap[INNER_HEAP_SIZE];
    extern void *fake_heap_start;
    extern void *fake_heap_end;
    fake_heap_start = inner_heap;
    fake_heap_end = inner_heap + sizeof(inner_heap);
}

static void qdLog(const char *msg) {
    if (!g_fsOk || !msg) {
        return;
    }
    mkdir("sdmc:/config", 0777);
    mkdir("sdmc:/config/quickdeck", 0777);
    FILE *f = fopen("sdmc:/config/quickdeck/sysmodule.log", "a");
    if (!f) {
        return;
    }
    fprintf(f, "%s\n", msg);
    fflush(f);
    fclose(f);
}

static void qdLogRc(const char *msg, Result rc) {
    if (!g_fsOk || !msg) {
        return;
    }
    mkdir("sdmc:/config", 0777);
    mkdir("sdmc:/config/quickdeck", 0777);
    FILE *f = fopen("sdmc:/config/quickdeck/sysmodule.log", "a");
    if (!f) {
        return;
    }
    fprintf(f, "%s rc=0x%x\n", msg, rc);
    fflush(f);
    fclose(f);
}

void __appInit(void) {
    Result rc = smInitialize();
    if (R_FAILED(rc)) {
        diagAbortWithResult(MAKERESULT(Module_Libnx, LibnxError_InitFail_SM));
    }

    rc = setsysInitialize();
    if (R_SUCCEEDED(rc)) {
        SetSysFirmwareVersion fw;
        if (R_SUCCEEDED(setsysGetFirmwareVersion(&fw))) {
            hosversionSet(MAKEHOSVERSION(fw.major, fw.minor, fw.micro));
        }
        setsysExit();
    }

    rc = fsInitialize();
    if (R_SUCCEEDED(rc) && R_SUCCEEDED(fsdevMountSdmc())) {
        g_fsOk = true;
    }

    rc = pscmInitialize();
    if (R_FAILED(rc)) {
        qdLogRc("pscmInitialize fail", rc);
        diagAbortWithResult(rc);
    }

    rc = viInitialize(ViServiceType_Manager);
    if (R_FAILED(rc)) {
        rc = viInitialize(ViServiceType_System);
    }
    if (R_FAILED(rc)) {
        qdLogRc("viInitialize fail", rc);
        diagAbortWithResult(rc);
    }
    g_viOk = true;
}

void __appExit(void) {
    if (g_viOk) {
        viExit();
        g_viOk = false;
    }
    pscmExit();
    if (g_fsOk) {
        fsdevUnmountAll();
        g_fsOk = false;
    }
    fsExit();
    smExit();
}

static bool qdEnsureDisplay(ViDisplay *out_disp) {
    if (!g_viOk || !out_disp) {
        return false;
    }
    Service *sys = viGetSession_ISystemDisplayService();
    if (!sys || !serviceIsActive(sys)) {
        return false;
    }
    memset(out_disp, 0, sizeof(*out_disp));
    Result rc = viOpenDisplay("External", out_disp);
    if (R_FAILED(rc)) {
        rc = viOpenDefaultDisplay(out_disp);
    }
    return R_SUCCEEDED(rc);
}

static Result qdGetFloat(u64 display_id, u32 cmd_id, float *out) {
    return serviceDispatchInOut(viGetSession_ISystemDisplayService(), cmd_id, display_id, *out);
}

static Result qdSetFloat(u64 display_id, u32 cmd_id, float value) {
    struct {
        float value;
        u32 pad;
        u64 display_id;
    } in = {value, 0, display_id};
    return serviceDispatchIn(viGetSession_ISystemDisplayService(), cmd_id, in);
}

/* Call only after PSC acknowledge. May use FS for logging. */
static bool qdTvLevelFailsafe(void) {
    ViDisplay disp;
    if (!qdEnsureDisplay(&disp)) {
        qdLog("failsafe: open display failed");
        return false;
    }

    float contrast = 0.0f;
    float luma = 0.0f;
    bool gotContrast = R_SUCCEEDED(qdGetFloat(disp.display_id, 3210, &contrast));
    bool gotLuma = R_SUCCEEDED(qdGetFloat(disp.display_id, 3216, &luma));

    if (!gotContrast && !gotLuma) {
        qdLog("failsafe: get contrast/luma failed");
        viCloseDisplay(&disp);
        return false;
    }

    bool black =
        (gotContrast && contrast <= QD_TV_LEVEL_MIN + 0.01f) ||
        (gotLuma && luma <= QD_TV_LEVEL_MIN + 0.01f);

    if (!black) {
        char buf[96];
        snprintf(
            buf,
            sizeof(buf),
            "failsafe: skip contrast=%.3f luma=%.3f",
            (double)(gotContrast ? contrast : 0.0f),
            (double)(gotLuma ? luma : 0.0f)
        );
        qdLog(buf);
        viCloseDisplay(&disp);
        return false;
    }

    /*
     * Previous hang log: set3211=0x872 while 3217 succeeded early after wake.
     * Retry contrast a few times; luma usually takes on first try.
     */
    Result rcLuma = qdSetFloat(disp.display_id, 3217, QD_TV_LEVEL_FAILSAFE);
    Result rcContrast = 0x872;
    for (int i = 0; i < 5; i++) {
        rcContrast = qdSetFloat(disp.display_id, 3211, QD_TV_LEVEL_FAILSAFE);
        if (R_SUCCEEDED(rcContrast)) {
            break;
        }
        svcSleepThread(200000000ULL); /* 200ms */
    }

    viCloseDisplay(&disp);

    char buf[128];
    snprintf(
        buf,
        sizeof(buf),
        "failsafe: bump -> %.2f set3211=0x%x set3217=0x%x",
        (double)QD_TV_LEVEL_FAILSAFE,
        rcContrast,
        rcLuma
    );
    qdLog(buf);

    return R_SUCCEEDED(rcContrast) || R_SUCCEEDED(rcLuma);
}

static void qdPscLoop(void) {
    PscPmModule mod;
    memset(&mod, 0, sizeof(mod));

    static const u32 deps[] = {PscPmModuleId_Display};
    Result rc = pscmGetPmModule(&mod, QD_PSC_MODULE_ID, deps, 1, true);
    if (R_FAILED(rc)) {
        qdLogRc("pscmGetPmModule fail", rc);
        diagAbortWithResult(rc);
    }
    qdLog("psc module ready (ack-first)");

    while (true) {
        eventWait(&mod.event, UINT64_MAX);

        PscPmState state = PscPmState_Awake;
        u32 flags = 0;
        rc = pscPmModuleGetRequest(&mod, &state, &flags);
        if (R_FAILED(rc)) {
            continue;
        }

        const bool sleepEdge =
            state == PscPmState_ReadySleep ||
            state == PscPmState_ReadySleepCritical ||
            state == PscPmState_ReadyShutdown;
        const bool wakeEdge =
            state == PscPmState_ReadyAwaken ||
            state == PscPmState_ReadyAwakenCritical ||
            state == PscPmState_Awake;

        if (sleepEdge) {
            g_pendingWakeFailsafe = true;
        }

        /* Critical: release PSC before any VI/FS. */
        (void)pscPmModuleAcknowledge(&mod, state);

        if (!wakeEdge || !g_pendingWakeFailsafe) {
            continue;
        }

        /* Let Display/VI finish coming up (0x872 was early contrast set). */
        if (state == PscPmState_ReadyAwaken || state == PscPmState_ReadyAwakenCritical) {
            svcSleepThread(1000000000ULL); /* 1s */
        } else {
            svcSleepThread(200000000ULL); /* 200ms on Awake */
        }

        (void)qdTvLevelFailsafe();
        g_pendingWakeFailsafe = false;
    }
}

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    qdLog("QuickDeck sysmodule start v1.1");
    qdPscLoop();
    return 0;
}
