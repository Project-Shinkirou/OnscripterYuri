#pragma once
#include <libretro.h>
#include <movie.h>
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

// Owned exclusively by the CoreKit Worker. One tick = 800 stereo frames.
struct YuriMovie {
    static constexpr unsigned quantum = 800, videoLimit = 32 << 20, audioLimit = 1 << 20;
    uint32_t handle = 0;
    uint64_t clock = 0, until = 0, tailAt = 0;
    bool draining = false, started = false;
    std::vector<uint8_t> packet;
    std::vector<int16_t> pcm;
    std::array<int16_t, quantum * 2> mix{};
    static uint64_t frame(uint64_t us) { return (us * 48 + 500) / 1000; }
    void close() {
        if (handle) shinki_movie_close(handle);
        handle = 0;
        pcm.clear();
        clock = until = tailAt = 0;
        draining = started = false;
    }
    bool open(const std::string &name) {
        close();
        handle = shinki_movie_open(reinterpret_cast<const uint8_t *>(name.data()),
            name.size(), 0x7fffffffU, videoLimit, audioLimit);
        return handle != 0;
    }
    // 1 active, 0 drained, -1 decoder error. Never await or spin on PENDING.
    int tick(retro_video_refresh_t video, retro_audio_sample_batch_t audio) {
        if (!handle) return -1;
        if (draining && clock >= until) return 0;
        const uint64_t end = clock + quantum;
        mix.fill(0);
        auto copy = [&](const int16_t *src, uint64_t at, size_t frames) {
            auto start = std::max(at, clock);
            auto stop = std::min(at + frames, end);
            if (stop > start)
                std::copy_n(src + 2*(start-at), 2*(stop-start), mix.begin() + 2*(start-clock));
        };
        if (!pcm.empty()) {
            copy(pcm.data(), tailAt, pcm.size()/2);
            if (tailAt + pcm.size()/2 <= end) pcm.clear();
        }
        for (int i=0; i<8 && !draining; ++i) {
            ShinkiMoviePacket meta{};
            auto status = shinki_movie_poll(handle, &meta, nullptr, 0);
            if (status == ShinkiEmuPENDING) break;
            if (status == ShinkiEmuOK && meta.kind == 0) {
                draining = true;
                if (!started) return -1;
                break;
            }
            if (status != ShinkiEmuCAPACITY || !meta.bytes ||
                meta.pts_us > 86400000000ULL || meta.duration_us > 86400000000ULL) return -1;
            const auto at = frame(meta.pts_us);
            started = true;
            if (at >= end) break;
            if (meta.kind == 1) {
                if (!meta.width || !meta.height || meta.width > 8192 || meta.height > 8192 ||
                    meta.bytes > videoLimit || meta.bytes != meta.width * meta.height * 4) return -1;
            } else if (meta.kind == 2) {
                if (meta.bytes > audioLimit || meta.bytes % 4 || !pcm.empty()) return -1;
            } else return -1;
            packet.resize(meta.bytes);
            if (shinki_movie_poll(handle, &meta, packet.data(), packet.size()) != ShinkiEmuOK)
                return -1;
            until = std::max(until, at + frame(meta.duration_us));
            if (meta.kind == 1) {
                video(packet.data(), meta.width, meta.height, meta.width * 4);
            } else {
                auto n = meta.bytes / 4;
                until = std::max(until, at+n);
                pcm.resize(2*n);
                std::memcpy(pcm.data(), packet.data(), meta.bytes);
                tailAt = at;
                copy(pcm.data(), at, n);
                if (at+n <= end) pcm.clear();
            }
        }
        audio(mix.data(), quantum);
        if (started) clock = end;
        return 1;
    }
};
