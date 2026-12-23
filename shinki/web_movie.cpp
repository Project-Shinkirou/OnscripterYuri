#include "web_movie.hpp"
#include <SDL_events.h>
#include <SDL_timer.h>
#include <SDL_log.h>
#include <atomic>

namespace {
enum Phase { Ready, Requested, Playing, Cancelled, Closing };
std::atomic<Phase> phase{Ready};
YuriMovie decoder;
std::string relativePath;
bool repeat;
}

// Called only before the script starts or when Manager closes the session.
void yuriMovieSession(bool opening) {
    phase.store(Closing);
    decoder.close();
    if (opening) phase.store(Ready);
}

// Only this Worker owns Module.shinkiMovie and calls the SDK decoder.
bool yuriMovieTick(retro_video_refresh_t video, retro_audio_sample_batch_t audio) {
    Phase state = phase.load();
    if (state == Ready || state == Closing) return false;
    if (state == Requested && phase.compare_exchange_strong(state, Playing)) {
        if (!decoder.open(relativePath)) {
            SDL_Log("ONS movie: no matching standalone MP4");
            phase.store(Ready);
            return false;
        }
    }
    if (phase.load() != Cancelled) {
        int result = decoder.tick(video, audio);
        if (result == 1) return true;
        if (!result && repeat && decoder.open(relativePath)) return true;
        if (result < 0) SDL_Log("ONS movie: decoder rejected input");
    }
    decoder.close();
    phase.store(Ready);
    return false;
}

// Preserve the blocking ONS command on its own script thread only.
int yuriWebMovie(const char *filename, bool click, bool loop) {
    if (!filename || !*filename) return 0;
    relativePath = filename;
    std::replace(relativePath.begin(), relativePath.end(), '\\', '/');
    while (relativePath.compare(0, 2, "./") == 0) relativePath.erase(0, 2);
    repeat = loop;
    Phase expected = Ready;
    if (!phase.compare_exchange_strong(expected, Requested)) return expected == Closing;
    bool quit = false;
    for (;;) {
        Phase state = phase.load();
        if (state == Closing) return 1;
        if (state == Ready) return quit;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            quit = quit || e.type == SDL_QUIT;
            if (quit || (click && (e.type == SDL_MOUSEBUTTONUP ||
                (e.type == SDL_KEYUP && (e.key.keysym.sym == SDLK_RETURN ||
                 e.key.keysym.sym == SDLK_SPACE || e.key.keysym.sym == SDLK_ESCAPE))))) {
                Phase active = phase.load();
                while ((active == Requested || active == Playing) &&
                       !phase.compare_exchange_weak(active, Cancelled)) {}
                break;
            }
        }
        SDL_Delay(5);
    }
}
