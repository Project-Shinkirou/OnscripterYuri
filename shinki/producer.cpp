#include "bridge.hpp"
#include <filesystem>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <mutex>
#include <algorithm>
#include <cctype>
namespace fs = std::filesystem;

static bool resolve(const std::string &input, RetroGame *out, bool opening) try {
    fs::path root = fs::canonical(fs::u8path(input));
    if (!fs::is_directory(root)) return false;
    bool found = false;
    for (auto name : {"0.txt","00.txt","nscr_sec.dat","nscript.___","nscript.dat","onscript.nt2","onscript.nt3"}) {
        auto p = root/name;
        if (!fs::is_regular_file(p) || fs::is_symlink(p)) continue;
        // The standalone loader has no user-supplied key table.
        if (!fs::file_size(p) || std::string(name) == "nscript.___") return false;
        if (std::string(name).find(".txt") != std::string::npos) {
            std::ifstream file(p, std::ios::binary);
            std::string data(256*1024, 0);
            file.read(data.data(), data.size());
            data.resize(file.gcount());
            std::transform(data.begin(),data.end(),data.begin(),
                [](unsigned char c){return char(std::tolower(c));});
            std::istringstream script(data);
            unsigned state = 0;
            for (std::string line; std::getline(script,line) && state < 3;) {
                auto pos = line.find_first_not_of(" \t\r");
                if (pos == std::string::npos) continue;
                auto word = line.substr(pos,line.find_first_of(":; \t\r",pos) - pos);
                if (word == (state == 0 ? "*define" : state == 1 ? "game" : "*start")) ++state;
            }
            if (state != 3) return false;
        }
        found = true;
        break;
    }
    if (!found) return false;
    out->content = out->system = root.u8string();
    if (!opening) return true;
#ifdef __EMSCRIPTEN__
    fs::path save = "/save";
#else
#if defined(__ANDROID__) || defined(__APPLE__)
    const char *base = out->data_directory.c_str();
    std::string fallback;
    if (!*base) {
        auto home = std::getenv("HOME");
        if (!home || !*home) return false;
        fallback = std::string(home) + "/.local/share";
        base = fallback.c_str();
    }
#elif defined(_WIN32)
    auto base = std::getenv("LOCALAPPDATA");
#else
    const char *base = std::getenv("XDG_DATA_HOME");
    std::string fallback;
    if (!base || !*base) {
        auto home = std::getenv("HOME");
        if (!home || !*home) return false;
        fallback = std::string(home) + "/.local/share";
        base = fallback.c_str();
    }
#endif
    if (!base || !*base) return false;
    uint64_t key = 14695981039346656037ULL;
    for (unsigned char c : out->content) key = (key ^ c) * 1099511628211ULL;
    std::ostringstream id;
    id << std::hex << key;
    auto save = fs::path(base)/"ShinkiEMU"/"onscripter-yuri"/id.str();
#endif
    if (!save.is_absolute()) return false;
    fs::create_directories(save);
    out->save = fs::canonical(save).u8string();
    return out->save != out->content;
} catch (...) { return false; }

// Script execution and CoreKit callbacks run on different threads.
static std::mutex captionMutex;
static std::string page;
static bool changed = false;
void yuriDialogue(const char *glyph) {
    std::lock_guard<std::mutex> guard(captionMutex);
    if (!glyph) page.clear();
    else if (page.size() + std::char_traits<char>::length(glyph) <= 65536) page += glyph;
    changed = true;
}
static void flushDialogue() {
    std::string snapshot;
    {
        std::lock_guard<std::mutex> guard(captionMutex);
        if (!changed) return;
        changed = false;
        snapshot = page;
    }
    shinki_retro_redraw(snapshot);
}

const RetroProducer producer = {"onscripter","onscripter-yuri","ONScripter Yuri",
    "NScripter","nscripter",resolve,nullptr,flushDialogue,SHINKI_ADAPTER_VERSION,nullptr,false};
