#include "web_movie.hpp"
#include <emscripten.h>
#include <cassert>
#include <cstdlib>

static YuriMovie movie;
static unsigned frames, audible, played, ticks;
static void receive(const void *data, unsigned w, unsigned h, size_t pitch) {
    assert(data && w == 160 && h == 90 && pitch == w*4);
    auto pixel = static_cast<const uint8_t *>(data);
    assert(pixel[2] > 180 && pixel[1] < 50 && pixel[0] < 50);
    ++frames;
}
// Clocked null sink. Keep PCM and reject a duplicate or oversized tick.
static size_t consume(const int16_t *data, size_t count) {
    assert(count == 800);
    played += count;
    for (size_t i=0; i<count*2; ++i) if (std::abs(int(data[i])) > 100) ++audible;
    return count;
}
extern "C" {
EMSCRIPTEN_KEEPALIVE int startVideo(int silent) {
    movie.close();
    played = ticks = frames = audible = 0;
    return movie.open(silent == 2 ? "tone441.mp4" : silent ? "silent.mp4" : "tone.mp4");
}
EMSCRIPTEN_KEEPALIVE int tickVideo() {
    ticks++;
    return movie.tick(receive,consume);
}
EMSCRIPTEN_KEEPALIVE int videoCount() { return frames; }
EMSCRIPTEN_KEEPALIVE int audibleSamples() { return audible; }
EMSCRIPTEN_KEEPALIVE int videoTime() { return movie.clock; }
EMSCRIPTEN_KEEPALIVE int stopVideo() {
    auto id = movie.handle;
    movie.close();
    ShinkiMoviePacket meta{};
    return shinki_movie_poll(id,&meta,nullptr,0);
}
}
