/*
 * Zelda Navi's Quest - Android port (The Soim)
 * Storage (asset extraction), persistent port settings, phone language detection.
 */
#include "PortInternal.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

namespace Port {

/* ------------------------------------------------------------------ settings */
static Settings g_settings;
static bool g_settingsReady = false;

static const char* kControlName[NCTRL] = {
    "stick", "navi_stick", "sword", "item", "carry", "talk", "run",
    "heal", "attack", "defense", "ulti",
    "menu", "map", "barter", "oni", "help", "pause"
};

static void defaults() {
    g_settings.opacity = 75;
    g_settings.size = 100;
    g_settings.autosave = true;
    g_settings.filter = 0;
    for (int i = 0; i < NCTRL; i++) {
        g_settings.layout[i].custom = false;
        g_settings.layout[i].x = 0.5f;
        g_settings.layout[i].y = 0.5f;
        g_settings.layout[i].scale = 1.0f;
    }
}

Settings& settings() {
    if (!g_settingsReady) {
        defaults();
        g_settingsReady = true;
    }
    return g_settings;
}

static int clampi(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }

void loadSettings() {
    Settings& s = settings();
    std::ifstream f("config/port.cfg");
    if (!f.is_open()) {
        return;
    }
    std::string line;
    while (std::getline(f, line)) {
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);
        if (key == "opacity") s.opacity = clampi(atoi(val.c_str()), 20, 100);
        else if (key == "size") s.size = clampi(atoi(val.c_str()), 60, 160);
        else if (key == "autosave") s.autosave = atoi(val.c_str()) != 0;
        else if (key == "filter") s.filter = clampi(atoi(val.c_str()), 0, 1);
        else if (key.compare(0, 4, "ctl.") == 0) {
            std::string name = key.substr(4);
            for (int i = 0; i < NCTRL; i++) {
                if (name == kControlName[i]) {
                    float x, y, sc;
                    if (sscanf(val.c_str(), "%f,%f,%f", &x, &y, &sc) == 3) {
                        s.layout[i].custom = true;
                        s.layout[i].x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
                        s.layout[i].y = y < 0.f ? 0.f : (y > 1.f ? 1.f : y);
                        s.layout[i].scale = sc < 0.5f ? 0.5f : (sc > 2.5f ? 2.5f : sc);
                    }
                    break;
                }
            }
        }
    }
}

void saveSettings() {
    Settings& s = settings();
    std::ofstream f("config/port.cfg", std::ios::out | std::ios::trunc);
    if (!f.is_open()) {
        return;
    }
    f << "opacity=" << s.opacity << "\n";
    f << "size=" << s.size << "\n";
    f << "autosave=" << (s.autosave ? 1 : 0) << "\n";
    f << "filter=" << s.filter << "\n";
    for (int i = 0; i < NCTRL; i++) {
        if (s.layout[i].custom) {
            f << "ctl." << kControlName[i] << "=" << s.layout[i].x << "," << s.layout[i].y << ","
              << s.layout[i].scale << "\n";
        }
    }
}

void resetLayout() {
    Settings& s = settings();
    for (int i = 0; i < NCTRL; i++) {
        s.layout[i].custom = false;
        s.layout[i].scale = 1.0f;
    }
    saveSettings();
}

/* ------------------------------------------------------------------ language */
static std::string phoneLanguage() {
    static std::string lang;
    if (lang.empty()) {
        lang = "en";
        SDL_Locale* loc = SDL_GetPreferredLocales();
        if (loc != NULL) {
            if (loc[0].language != NULL) {
                lang = loc[0].language;
            }
            SDL_free(loc);
        }
        for (size_t i = 0; i < lang.size(); i++) {
            if (lang[i] >= 'A' && lang[i] <= 'Z') lang[i] = (char)(lang[i] - 'A' + 'a');
        }
    }
    return lang;
}

int uiLanguage() {
    std::string l = phoneLanguage();
    if (l == "ar") return UI_AR;
    if (l == "ru") return UI_RU;
    return UI_EN;
}

int gameLanguageForPhone() {
    std::string l = phoneLanguage();
    if (l == "fr") return 0;
    if (l == "ar") return 2;
    return 1;
}

/* ------------------------------------------------------------------ storage */
static bool makeDir(const std::string& path) {
    struct stat st;
    if (stat(path.c_str(), &st) == 0) {
        return S_ISDIR(st.st_mode);
    }
    return mkdir(path.c_str(), 0775) == 0;
}

static void makeDirs(const std::string& path) {
    for (size_t i = 1; i < path.size(); i++) {
        if (path[i] == '/') {
            makeDir(path.substr(0, i));
        }
    }
    makeDir(path);
}

#ifdef __ANDROID__
/* Android: the original engine reads its data with std::ifstream / relative paths, which cannot
 * see inside the APK. The assets are therefore extracted once (and again after an update) into the
 * app's private storage, and the working directory is moved there. Original code stays untouched. */
static bool copyAsset(const std::string& rel, const std::string& dstRoot) {
    SDL_RWops* in = SDL_RWFromFile(rel.c_str(), "rb");
    if (in == NULL) {
        return false;
    }
    std::string dst = dstRoot + "/" + rel;
    size_t slash = dst.rfind('/');
    if (slash != std::string::npos) {
        makeDirs(dst.substr(0, slash));
    }
    FILE* out = fopen(dst.c_str(), "wb");
    if (out == NULL) {
        SDL_RWclose(in);
        return false;
    }
    char buf[65536];
    size_t n;
    bool ok = true;
    while ((n = SDL_RWread(in, buf, 1, sizeof(buf))) > 0) {
        if (fwrite(buf, 1, n, out) != n) {
            ok = false;
            break;
        }
    }
    fclose(out);
    SDL_RWclose(in);
    return ok;
}
#endif

bool prepareStorage(ProgressFn progress) {
#ifdef __ANDROID__
    const char* base = SDL_AndroidGetInternalStoragePath();
    if (base == NULL) {
        return false;
    }
    std::string root = std::string(base) + "/game";
    makeDirs(root);

    /* manifest: first line = build stamp, then one relative file path per line */
    std::string manifest;
    SDL_RWops* mf = SDL_RWFromFile("assets_manifest.txt", "rb");
    if (mf == NULL) {
        SDL_Log("assets_manifest.txt missing from the APK");
        return false;
    }
    char tmp[4096];
    size_t n;
    while ((n = SDL_RWread(mf, tmp, 1, sizeof(tmp))) > 0) {
        manifest.append(tmp, n);
    }
    SDL_RWclose(mf);

    std::istringstream is(manifest);
    std::string stamp;
    std::getline(is, stamp);
    while (!stamp.empty() && (stamp[stamp.size() - 1] == '\r' || stamp[stamp.size() - 1] == ' ')) {
        stamp.erase(stamp.size() - 1);
    }

    std::string installed;
    {
        std::ifstream f((root + "/.installed").c_str());
        if (f.is_open()) std::getline(f, installed);
    }

    if (installed != stamp) {
        std::vector<std::string> files;
        std::string line;
        while (std::getline(is, line)) {
            while (!line.empty() && (line[line.size() - 1] == '\r' || line[line.size() - 1] == ' ')) {
                line.erase(line.size() - 1);
            }
            if (!line.empty()) files.push_back(line);
        }
        for (size_t i = 0; i < files.size(); i++) {
            if (!copyAsset(files[i], root)) {
                SDL_Log("could not extract %s", files[i].c_str());
                return false;                         /* never mark a half extraction as installed */
            }
            if (progress != NULL && (i % 8 == 0 || i + 1 == files.size())) {
                progress((float)(i + 1) / (float)files.size());
            }
        }
        std::ofstream f((root + "/.installed").c_str(), std::ios::out | std::ios::trunc);
        f << stamp << "\n";
    }
    if (chdir(root.c_str()) != 0) {
        return false;
    }
#else
    (void)progress;
    const char* d = getenv("ZNSQ_DATA");
    if (d != NULL && d[0] != 0) {
        if (chdir(d) != 0) {
            return false;
        }
    }
#endif
    makeDir("saves");
    makeDir("config");
    return true;
}

} // namespace Port
