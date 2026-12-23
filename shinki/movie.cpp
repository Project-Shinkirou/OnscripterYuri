// Preserve the upstream separate video window without executing a script path.
// Opt-in only because the system player has its own audio output.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <SDL_events.h>
#include <SDL_log.h>
#include <filesystem>
#include <cstdlib>
#include <cstring>

int yuriWindowsMovie(const char *root, const char *path, bool click, bool loop) try {
    namespace fs = std::filesystem;
    auto enabled = std::getenv("SHINKI_ONSYURI_EXTERNAL_VIDEO");
    if (!enabled || std::strcmp(enabled, "1")) {
        SDL_Log("External video disabled. Set SHINKI_ONSYURI_EXTERNAL_VIDEO=1 for interactive playback.");
        return 0;
    }
    auto file = fs::canonical(fs::u8path(path));
    auto relative = file.lexically_relative(fs::canonical(fs::u8path(root)));
    if (relative.empty() || *relative.begin() == ".." || !fs::is_regular_file(file)) return 0;
    auto ext = file.extension().wstring();
    bool avi = !_wcsicmp(ext.c_str(), L".avi");
    if (!avi && _wcsicmp(ext.c_str(), L".mpg") && _wcsicmp(ext.c_str(), L".mpeg")
             && _wcsicmp(ext.c_str(), L".mp4")) return 0;
    MCI_OPEN_PARMSW spec{};
    spec.lpstrDeviceType = avi ? L"AVIVideo" : L"MPEGVideo";
    spec.lpstrElementName = file.c_str();
    auto error = mciSendCommandW(0, MCI_OPEN, MCI_OPEN_TYPE | MCI_OPEN_ELEMENT,
                                 reinterpret_cast<DWORD_PTR>(&spec));
    if (error) {
        SDL_Log("Video device could not open media (%lu)", static_cast<unsigned long>(error));
        return 0;
    }
    const auto dev = spec.wDeviceID;
    struct Close {
        MCIDEVICEID id;
        ~Close() { mciSendCommandW(id, MCI_CLOSE, MCI_WAIT, 0); }
    } close{dev};
    do {
        MCI_PLAY_PARMS play{};
        if (mciSendCommandW(dev, MCI_PLAY, MCI_FROM, reinterpret_cast<DWORD_PTR>(&play))) break;
        for (;;) {
            SDL_Event e;
            if (SDL_WaitEventTimeout(&e, 15)) {
                if (e.type == SDL_QUIT) return 1;
                if (click && (e.type == SDL_MOUSEBUTTONUP ||
                    (e.type == SDL_KEYUP && (e.key.keysym.sym == SDLK_ESCAPE ||
                     e.key.keysym.sym == SDLK_SPACE || e.key.keysym.sym == SDLK_RETURN)))) return 0;
            }
            MCI_STATUS_PARMS state{};
            state.dwItem = MCI_STATUS_MODE;
            if (mciSendCommandW(dev, MCI_STATUS, MCI_STATUS_ITEM,
                                reinterpret_cast<DWORD_PTR>(&state))) return 0;
            if (state.dwReturn != MCI_MODE_PLAY && state.dwReturn != MCI_MODE_SEEK) break;
        }
    } while (loop);
    return 0;
} catch (...) { return 0; }
