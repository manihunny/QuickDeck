#define TESLA_INIT_IMPL
#include <tesla.hpp>

#include "qd_i18n.hpp"
#include "qd_services.hpp"

#include <cstdio>
#include <string>

namespace {

using qd::i18n::tr;

char g_brightLine[64] = "Brightness: ?";

void refreshBrightLine() {
    float v = 0.0f;
    if (!qd::brightnessGet(&v)) {
        std::snprintf(
            g_brightLine,
            sizeof(g_brightLine),
            "%s",
            tr("Brightness: unavailable", "Яркость: недоступна")
        );
        return;
    }
    int pct = (int)(v * 100.0f + 0.5f);
    if (pct < 0) {
        pct = 0;
    }
    if (pct > 100) {
        pct = 100;
    }
    std::snprintf(
        g_brightLine,
        sizeof(g_brightLine),
        "%s: %d%%",
        tr("Brightness", "Яркость"),
        pct
    );
}

/* UI value only from hardware - never from the click itself. */
void setHwValue(tsl::elm::ListItem *item, bool known, bool on) {
    if (!item) {
        return;
    }
    if (!known) {
        item->setValue("?", true);
        return;
    }
    if (on) {
        item->setValue(tr("On", "Вкл"), false);
    } else {
        item->setValue(tr("Off", "Выкл"), true);
    }
}

void applyRadioState(tsl::elm::ListItem *wifi,
                     tsl::elm::ListItem *bt,
                     tsl::elm::ListItem *nfc,
                     const qd::RadioState &st) {
    setHwValue(wifi, st.wifiKnown, st.wifi);
    setHwValue(bt, st.btKnown, st.bt);
    setHwValue(nfc, st.nfcKnown, st.nfc);
}

} // namespace

class QuickGui : public tsl::Gui {
public:
    tsl::elm::Element *createUI() override {
        const std::string subtitle =
            std::string(tr("Quick system settings", "Быстрые настройки системы")) + "  ·  v1.0";
        auto *frame = new tsl::elm::OverlayFrame("QuickDeck", subtitle);
        auto *list = new tsl::elm::List();

        list->addItem(new tsl::elm::CategoryHeader(tr("Connectivity", "Связь")));

        /*
         * ListItem instead of ToggleListItem: Tesla toggle flips UI before HW.
         * Here the value is rewritten only after confirmed hardware state.
         */
        m_wifi = new tsl::elm::ListItem(tr("Wi-Fi", "Wi-Fi"));
        m_wifi->setClickListener([this](u64 keys) {
            return onRadioClick(keys, [](qd::RadioState *st) { qd::toggleWifi(st); });
        });
        list->addItem(m_wifi);

        m_bt = new tsl::elm::ListItem(tr("Bluetooth", "Bluetooth"));
        m_bt->setClickListener([this](u64 keys) {
            return onRadioClick(keys, [](qd::RadioState *st) { qd::toggleBt(st); });
        });
        list->addItem(m_bt);

        m_nfc = new tsl::elm::ListItem(tr("NFC", "NFC"));
        m_nfc->setClickListener([this](u64 keys) {
            return onRadioClick(keys, [](qd::RadioState *st) { qd::toggleNfc(st); });
        });
        list->addItem(m_nfc);

        {
            qd::RadioState st{};
            qd::readRadios(&st);
            applyRadioState(m_wifi, m_bt, m_nfc, st);
        }

        list->addItem(new tsl::elm::CategoryHeader(tr("Display", "Экран")));

        refreshBrightLine();
        list->addItem(
            new tsl::elm::CustomDrawer([](tsl::gfx::Renderer *renderer, s32 x, s32 y, s32 w, s32 h) {
                renderer->drawString(
                    g_brightLine,
                    false,
                    x + 13,
                    y + 18,
                    15,
                    a(tsl::style::color::ColorDescription)
                );
            }),
            28
        );

        auto *dim = new tsl::elm::ListItem(tr("Brightness −", "Яркость −"));
        dim->setClickListener([](u64 keys) {
            if (keys & HidNpadButton_A) {
                (void)qd::brightnessStep(-1);
                refreshBrightLine();
                return true;
            }
            return false;
        });
        list->addItem(dim);

        auto *bright = new tsl::elm::ListItem(tr("Brightness +", "Яркость +"));
        bright->setClickListener([](u64 keys) {
            if (keys & HidNpadButton_A) {
                (void)qd::brightnessStep(1);
                refreshBrightLine();
                return true;
            }
            return false;
        });
        list->addItem(bright);

        m_autoBright = new tsl::elm::ListItem(tr("Auto-brightness", "Автояркость"));
        {
            bool on = false;
            bool ok = qd::autoBrightGet(&on);
            setHwValue(m_autoBright, ok, on);
        }
        m_autoBright->setClickListener([this](u64 keys) {
            if (!(keys & HidNpadButton_A) || qd::g_busy) {
                return false;
            }
            qd::g_busy = true;
            bool cur = false;
            if (qd::autoBrightGet(&cur)) {
                (void)qd::autoBrightSet(!cur);
            }
            bool on = false;
            bool ok = qd::autoBrightGet(&on);
            setHwValue(m_autoBright, ok, on);
            refreshBrightLine();
            qd::g_busy = false;
            return true;
        });
        list->addItem(m_autoBright);

        frame->setContent(list);
        return frame;
    }

    void update() override {
        static u32 tick = 0;
        tick++;
        if ((tick % 30) == 0) {
            refreshBrightLine();
        }
        /* Idle poll only - never while an operation holds the UI thread busy flag. */
        if (!qd::g_busy && (tick % 180) == 0) {
            qd::RadioState st{};
            qd::readRadios(&st);
            applyRadioState(m_wifi, m_bt, m_nfc, st);
            bool on = false;
            bool ok = qd::autoBrightGet(&on);
            setHwValue(m_autoBright, ok, on);
        }
    }

private:
    bool onRadioClick(u64 keys, void (*op)(qd::RadioState *)) {
        if (!(keys & HidNpadButton_A) || qd::g_busy || !op) {
            return false;
        }
        qd::g_busy = true;
        if (m_wifi) {
            m_wifi->setValue("...", true);
        }
        if (m_bt) {
            m_bt->setValue("...", true);
        }
        if (m_nfc) {
            m_nfc->setValue("...", true);
        }

        qd::RadioState st{};
        op(&st);
        applyRadioState(m_wifi, m_bt, m_nfc, st);
        qd::g_busy = false;
        return true;
    }

    tsl::elm::ListItem *m_wifi = nullptr;
    tsl::elm::ListItem *m_bt = nullptr;
    tsl::elm::ListItem *m_nfc = nullptr;
    tsl::elm::ListItem *m_autoBright = nullptr;
};

class QuickOverlay : public tsl::Overlay {
public:
    void initServices() override {
        fsdevMountSdmc();
        setInitialize();
        qd::i18n::init();
        if (R_SUCCEEDED(setsysInitialize())) {
            SetSysFirmwareVersion fw{};
            if (R_SUCCEEDED(setsysGetFirmwareVersion(&fw))) {
                hosversionSet(MAKEHOSVERSION(fw.major, fw.minor, fw.micro));
            }
            setsysExit();
        }
        qd::initServices();
        setExit();
    }

    void exitServices() override {
        qd::exitServices();
    }

    std::unique_ptr<tsl::Gui> loadInitialGui() override {
        return initially<QuickGui>();
    }
};

int main(int argc, char **argv) {
    return tsl::loop<QuickOverlay>(argc, argv);
}
