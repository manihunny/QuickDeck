#pragma once

#include <cstdio>
#include <cstring>
#include <switch.h>

namespace qd::i18n {

enum class Lang { En, Ru };

inline Lang g_lang = Lang::En;

inline bool looksRu(const char *s) {
    if (!s || !s[0]) {
        return false;
    }
    if (std::strncmp(s, "ru", 2) == 0) {
        return true;
    }
    return std::strstr(s, "russ") != nullptr;
}

inline void init() {
    g_lang = Lang::En;

    FILE *f = fopen("sdmc:/config/ultrahand/config.ini", "rb");
    if (!f) {
        f = fopen("/config/ultrahand/config.ini", "rb");
    }
    if (!f) {
        return;
    }

    char buf[2048];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = 0;

    const char *keys[] = {"language=", "default_lang=", "lang="};
    for (const char *key : keys) {
        char *p = std::strstr(buf, key);
        if (!p) {
            continue;
        }
        p += std::strlen(key);
        while (*p == ' ' || *p == '"') {
            p++;
        }
        if (looksRu(p)) {
            g_lang = Lang::Ru;
        }
        return;
    }
}

inline const char *tr(const char *en, const char *ru) {
    return g_lang == Lang::Ru ? ru : en;
}

} // namespace qd::i18n
