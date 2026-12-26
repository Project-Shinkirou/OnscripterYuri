#ifdef SHINKI_YURI
#include <atomic>
#include <cstdlib>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
EM_JS(int, yuriEncoding, (), {
    return {'GBK': 0, 'SHIFTJIS': 1, 'UTF-8': 2}[Module.yuriEncoding] || 0;
});
#endif
static std::atomic<bool> yuri_finished{false};
#else
#include <libgen.h>
#endif
#include <stdarg.h>
#include <stdio.h>
#include <unistd.h>
#include <string>
#include <sys/stat.h>

#ifdef __ANDROID__
#define DEFAULT_MOUSE_MODE "Touch"
#else
#define DEFAULT_MOUSE_MODE "Classical"
#endif

#include "ONScripter.h"
#include "SDL_libretro.h"
#include "gbk2utf16.h"
#include "sjis2utf16.h"

static void fallback_log(enum retro_log_level level, const char* fmt, ...);
static retro_log_printf_t log_cb = fallback_log;
static retro_environment_t environ_cb;
static retro_video_refresh_t video_cb;
static retro_input_poll_t input_poll_cb;
static retro_input_state_t input_state_cb;
static retro_audio_sample_batch_t audio_batch_cb;

#ifdef SHINKI_YURI
static bool yuri_keys[RETROK_LAST];
#endif
struct YuriInputState {
    bool joyLeft, joyRight;
    int16_t keys[16], mouseLeft, mouseRight, x, y, pressed;
    int prevX, prevY;
    uint32_t frames;
};
static YuriInputState yuriInput{};
static SDL_Thread* game_thread;
static bool classical_mouse = false;
static int mouse_joybtn = RETRO_DEVICE_ID_JOYPAD_SELECT;
static double mouse_sensitivity = 1.0;

#ifdef SHINKI_YURI
ONScripter *yuri_instance = nullptr;
#define ons (*yuri_instance)
#else
ONScripter ons;
#endif
Coding2UTF16* coding2utf16 = NULL;
std::string g_stdoutpath = "stdout.txt";
std::string g_stderrpath = "stderr.txt";

static void
fallback_log(enum retro_log_level level, const char* fmt, ...)
{
    (void)level;
    va_list va;
    va_start(va, fmt);
    vfprintf(stderr, fmt, va);
    va_end(va);
}

unsigned
retro_api_version(void)
{
    return RETRO_API_VERSION;
}

void
retro_set_environment(retro_environment_t cb)
{
    static struct retro_log_callback log;

    static struct retro_core_option_definition opts[] = {
        {
            .key = "onsyuri_script_encoding",
            .desc = "Script Encoding",
            .info = NULL,
            .values = { { "GBK" }, { "SHIFTJIS" }, {"UTF-8"}, { NULL } },
            .default_value = "GBK",
        },
        {
            .key = "onsyuri_mouse_mode",
            .desc = "Mouse Mode",
            .info = NULL,
            .values = { { "Touch" }, { "Classical" }, { NULL } },
            .default_value = DEFAULT_MOUSE_MODE,
        },
        {
            .key = "onsyuri_mouse_joybtn",
            .desc = "Emulate mouse with this joypad button pressed",
            .info = NULL,
            .values = {
                { "SELECT" }, { "START" },
                { "L" }, { "R" }, { "L2" }, { "R2" }, { "L3" }, { "R3" },
                { NULL },
            },
            .default_value = "SELECT",
        },
        {
            .key = "onsyuri_mouse_sensitivity",
            .desc = "Classical Mouse Sensitivity",
            .info = NULL,
            .values = {
                { "0.4" }, { "0.6" }, { "0.8" }, { "1.0" }, { "1.2" }, { "1.4" },
                { "1.6" }, { "1.8" }, { "2.0" }, { "2.2" }, { "2.4" }, { "2.6 "},
                { NULL },
            },
            .default_value = "1.0",
        },
        NULL,
    };

    environ_cb = cb;
    if (environ_cb(RETRO_ENVIRONMENT_GET_LOG_INTERFACE, &log))
        log_cb = log.log;

    unsigned opts_ver = 0;
    environ_cb(RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION, &opts_ver);
    if (opts_ver >= 1) {
        environ_cb(RETRO_ENVIRONMENT_SET_CORE_OPTIONS, &opts);
    }
}

void
retro_set_video_refresh(retro_video_refresh_t cb)
{
    video_cb = cb;
}

void
retro_set_audio_sample(retro_audio_sample_t cb)
{
}

void
retro_set_audio_sample_batch(retro_audio_sample_batch_t cb)
{
    audio_batch_cb = cb;
}

void
retro_set_input_poll(retro_input_poll_t cb)
{
    input_poll_cb = cb;
}

void
retro_set_input_state(retro_input_state_t cb)
{
    input_state_cb = cb;
}

void
retro_get_system_info(struct retro_system_info* info)
{
    info->need_fullpath = true;
    info->valid_extensions = "txt|dat|___|nt2|nt3|ons|/";
    info->library_version = "0.7.4+2";
    info->library_name = "onsyuri";
    info->block_extract = false;
}

void
retro_get_system_av_info(struct retro_system_av_info* info)
{
    int width = ons.getWidth();
    int height = ons.getHeight();
    info->geometry.base_width = width;
    info->geometry.base_height = height;
    info->geometry.max_width = width;
    info->geometry.max_height = height;
    info->geometry.aspect_ratio = 0.0;
    info->timing.fps = 60.0;
#if defined(SHINKI_YURI) && defined(__EMSCRIPTEN__)
    info->timing.sample_rate = 48000.0;
#else
    info->timing.sample_rate = 44100.0;
#endif
}

void
retro_init(void)
{
#ifdef SHINKI_YURI
    classical_mouse = false;
    mouse_joybtn = RETRO_DEVICE_ID_JOYPAD_SELECT;
    mouse_sensitivity = 1.0;
#endif
    enum retro_pixel_format pixfmt = RETRO_PIXEL_FORMAT_XRGB8888;
    environ_cb(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &pixfmt);

    struct retro_variable var = { 0 };
    var.key = "onsyuri_script_encoding";
#ifdef SHINKI_YURI
#ifdef __EMSCRIPTEN__
    const char *encodings[] = {"GBK", "SHIFTJIS", "UTF-8"};
    const char *encoding = encodings[yuriEncoding()];
#else
    const char *encoding = std::getenv("SHINKI_ONSYURI_ENCODING");
#endif
    if (encoding && (!strcmp(encoding, "SHIFTJIS") || !strcmp(encoding, "UTF-8") || !strcmp(encoding, "GBK")))
        var.value = encoding;
    if (var.value || environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &var)) {
#else
    if (environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &var)) {
#endif
        if (strcmp(var.value, "SHIFTJIS") == 0) {
            coding2utf16 = new SJIS2UTF16();
        } else if (strcmp(var.value, "UTF-8") == 0) {
            coding2utf16 = new GBK2UTF16();
            coding2utf16->force_utf8 = true;
        } else {
            coding2utf16 = new GBK2UTF16();
        }
    }
    var.key = "onsyuri_mouse_mode";
    if (environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &var)) {
        if (strcmp(var.value, "Classical") == 0) {
            classical_mouse = true;
        } else {
            classical_mouse = false;
        }
    }
    var.key = "onsyuri_mouse_joybtn";
    if (environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &var)) {
        if (strcmp(var.value, "SELECT") == 0)
            mouse_joybtn = RETRO_DEVICE_ID_JOYPAD_SELECT;
        if (strcmp(var.value, "START") == 0)
            mouse_joybtn = RETRO_DEVICE_ID_JOYPAD_START;
        if (strcmp(var.value, "L") == 0)
            mouse_joybtn = RETRO_DEVICE_ID_JOYPAD_L;
        if (strcmp(var.value, "R") == 0)
            mouse_joybtn = RETRO_DEVICE_ID_JOYPAD_R;
        if (strcmp(var.value, "L2") == 0)
            mouse_joybtn = RETRO_DEVICE_ID_JOYPAD_L2;
        if (strcmp(var.value, "R2") == 0)
            mouse_joybtn = RETRO_DEVICE_ID_JOYPAD_R2;
        if (strcmp(var.value, "L3") == 0)
            mouse_joybtn = RETRO_DEVICE_ID_JOYPAD_L3;
        if (strcmp(var.value, "R3") == 0)
            mouse_joybtn = RETRO_DEVICE_ID_JOYPAD_R3;
    }
    var.key = "onsyuri_mouse_sensitivity";
    if (environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &var)) {
        mouse_sensitivity = SDL_atof(var.value);
    }

}

static int
game_main(void* data)
{
#ifdef SHINKI_YURI
    try { ons.executeLabel(); } catch (...) { yuri_finished = true; return -1; }
    yuri_finished = true;
#else
    ons.executeLabel();
#endif
    return 0;
}

bool
retro_load_game(const struct retro_game_info* game)
{
    if (!game)
        return false;

#ifdef SHINKI_YURI
    const char* save = nullptr;
    if (!environ_cb(RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY, &save) || !save || !*save) return false;
    try {
    if (yuri_instance) return false;
    if (!coding2utf16) coding2utf16 = new GBK2UTF16();
    yuri_instance = new ONScripter();
    extern void yuriDialogue(const char *);
    yuriDialogue(nullptr);
    yuri_finished = false;
    memset(yuri_keys, 0, sizeof yuri_keys);
    ons.setArchivePath(game->path);
    // The embedded player never changes the process working directory.
    // FontInfo opens this path directly instead of using the archive reader.
    ons.setFontFile((std::string(game->path) + "/default.ttf").c_str());
    ons.setSaveDir(save);
#else
    struct stat sb;
    if (stat(game->path, &sb) == -1) {
        log_cb(RETRO_LOG_ERROR, "stat: %s\n", strerror(errno));
        return false;
    }

    if (S_ISDIR(sb.st_mode)) {
        chdir(game->path);
    } else {
        char* gamedir = dirname(SDL_strdup(game->path));
        chdir(gamedir);
    }

#endif
    // Ignore SDL_AUDIODRIVER and SDL_VIDEODRIVER.
    SDL_SetHintWithPriority(SDL_HINT_AUDIODRIVER, "libretro", SDL_HINT_OVERRIDE);
    SDL_SetHintWithPriority(SDL_HINT_VIDEODRIVER, "libretro", SDL_HINT_OVERRIDE);

    if (ons.openScript() != 0)
        return false;

    if (ons.init() != 0) {
        log_cb(RETRO_LOG_ERROR, "Failed to initialize ONScripter.\n");
        return false;
    }

    SDL_CaptureMouse(SDL_TRUE);
    SDL_ShowCursor(classical_mouse ? SDL_ENABLE : SDL_DISABLE);

    struct retro_keyboard_callback keyboard = {
        .callback = SDL_libretro_KeyboardCallback,
    };
    environ_cb(RETRO_ENVIRONMENT_SET_KEYBOARD_CALLBACK, &keyboard);

#if defined(SHINKI_YURI) && defined(__EMSCRIPTEN__)
    extern void yuriMovieSession(bool);
    yuriMovieSession(true);
#endif
    yuriInput = {};
    game_thread = SDL_CreateThread(game_main, "onsyuri", NULL);
#ifdef SHINKI_YURI
    return game_thread != nullptr;
    } catch (...) { return false; }
#endif
    return true;
}

void
retro_set_controller_port_device(unsigned port, unsigned device)
{
}

void
retro_deinit(void)
{
#ifdef SHINKI_YURI
    delete yuri_instance;
    yuri_instance = nullptr;
    delete coding2utf16;
    coding2utf16 = nullptr;
    if (SDL_WasInit(0)) SDL_Quit();
#endif
}

void
retro_reset(void)
{
}

static void
PumpJoypadEvents(void)
{
    auto &_left = yuriInput.joyLeft;
    auto &_right = yuriInput.joyRight;
    auto &buttons = yuriInput.keys;
    static const int bkeys[16] = {
        [RETRO_DEVICE_ID_JOYPAD_B] = SDLK_SPACE,
        [RETRO_DEVICE_ID_JOYPAD_Y] = SDLK_RCTRL,
        [RETRO_DEVICE_ID_JOYPAD_SELECT] = SDLK_0,
        [RETRO_DEVICE_ID_JOYPAD_START] = SDLK_a,
        [RETRO_DEVICE_ID_JOYPAD_UP] = SDLK_UP,
        [RETRO_DEVICE_ID_JOYPAD_DOWN] = SDLK_DOWN,
        [RETRO_DEVICE_ID_JOYPAD_LEFT] = SDLK_LEFT,
        [RETRO_DEVICE_ID_JOYPAD_RIGHT] = SDLK_RIGHT,
        [RETRO_DEVICE_ID_JOYPAD_A] = SDLK_RETURN,
        [RETRO_DEVICE_ID_JOYPAD_X] = SDLK_ESCAPE,
        [RETRO_DEVICE_ID_JOYPAD_L] = SDLK_o,
        [RETRO_DEVICE_ID_JOYPAD_R] = SDLK_s,
        [RETRO_DEVICE_ID_JOYPAD_L2] = SDLK_PAGEUP,
        [RETRO_DEVICE_ID_JOYPAD_R2] = SDLK_PAGEDOWN,
        [RETRO_DEVICE_ID_JOYPAD_L3] = SDLK_TAB,
        [RETRO_DEVICE_ID_JOYPAD_R3] = SDLK_q,
    };

    for (int i = 0; i < 16; ++i) {
        int16_t state = input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, i);
        int k = bkeys[i];

        if (buttons[mouse_joybtn] && i != mouse_joybtn && state) {
            switch (i) {
            case RETRO_DEVICE_ID_JOYPAD_UP:
                SDL_libretro_SendMouseMotion(1, 0, -3 * mouse_sensitivity);
                break;
            case RETRO_DEVICE_ID_JOYPAD_DOWN:
                SDL_libretro_SendMouseMotion(1, 0, 3 * mouse_sensitivity);
                break;
            case RETRO_DEVICE_ID_JOYPAD_LEFT:
                SDL_libretro_SendMouseMotion(1, -3 * mouse_sensitivity, 0);
                break;
            case RETRO_DEVICE_ID_JOYPAD_RIGHT:
                SDL_libretro_SendMouseMotion(1, 3 * mouse_sensitivity, 0);
                break;
            case RETRO_DEVICE_ID_JOYPAD_A:
                if (!_left) {
                    _left = true;
                    buttons[i] = state;
                    SDL_libretro_SendMouseButton(SDL_PRESSED, SDL_BUTTON_LEFT);
                }
                break;
            case RETRO_DEVICE_ID_JOYPAD_B:
                if (!_right) {
                    _right = true;
                    buttons[i] = state;
                    SDL_libretro_SendMouseButton(SDL_PRESSED, SDL_BUTTON_RIGHT);
                }
                break;
            case RETRO_DEVICE_ID_JOYPAD_X:
                buttons[i] = state;
                SDL_libretro_SendMouseMotion(0, ons.getWidth() / 2, ons.getHeight() / 2);
                break;
            }
        } else {
            if (buttons[i] != state) {
                buttons[i] = state;
                if (i != mouse_joybtn) {
                    SDL_SendKeyboardKey(state ? SDL_PRESSED : SDL_RELEASED,
                                        SDL_GetScancodeFromKey(k));
                }
            }
        }
    }

    if (_left && !buttons[RETRO_DEVICE_ID_JOYPAD_A]) {
        _left = false;
        SDL_libretro_SendMouseButton(SDL_RELEASED, SDL_BUTTON_LEFT);
    }
    if (_right && !buttons[RETRO_DEVICE_ID_JOYPAD_B]) {
        _right = false;
        SDL_libretro_SendMouseButton(SDL_RELEASED, SDL_BUTTON_RIGHT);
    }
}

static Uint8
pressed_to_button(int16_t pressed)
{
    if (pressed == 1)
        return SDL_BUTTON_LEFT;
    if (pressed == 2)
        return SDL_BUTTON_RIGHT;
    return 0;
}

static void
PumpMouseEvents(void)
{
#define MOUSE(X) input_state_cb(0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_##X)
#define POINTER(X) input_state_cb(0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_##X)
    if (classical_mouse) {
        auto &_left = yuriInput.mouseLeft;
        auto &_right = yuriInput.mouseRight;
        int16_t dx     = MOUSE(X);
        int16_t dy     = MOUSE(Y);
        int16_t left  = MOUSE(LEFT);
        int16_t right = MOUSE(RIGHT);

        if (dx != 0 || dy != 0) {
            SDL_libretro_SendMouseMotion(1, dx * mouse_sensitivity, dy * mouse_sensitivity);
        }
        if (left != _left) {
            SDL_libretro_SendMouseButton(left ? SDL_PRESSED : SDL_RELEASED, SDL_BUTTON_LEFT);
            _left = left;
        }
        if (right != _right) {
            SDL_libretro_SendMouseButton(right ? SDL_PRESSED : SDL_RELEASED, SDL_BUTTON_RIGHT);
            _right = right;
        }

    } else {
        auto &_x = yuriInput.x;
        auto &_y = yuriInput.y;
        auto &_pressed = yuriInput.pressed;

        int width = ons.getWidth();
        int height = ons.getHeight();
        int16_t x = POINTER(X);
        int16_t y = POINTER(Y);
        int16_t pressed = 0;
        while (input_state_cb(0, RETRO_DEVICE_POINTER, pressed,
                              RETRO_DEVICE_ID_POINTER_PRESSED))
            pressed += 1;
        if (MOUSE(LEFT))
            pressed = 1;
        if (MOUSE(RIGHT))
            pressed = 2;

        x = width * (x + 0x7fff) / 0xffff;
        y = height * (y + 0x7fff) / 0xffff;
        if (x != _x || y != _y) {
            SDL_libretro_SendMouseMotion(0, x, y);
            _x = x;
            _y = y;
        }
        if (pressed != _pressed) {
            if (_pressed)
                SDL_libretro_SendMouseButton(SDL_RELEASED, pressed_to_button(_pressed));
            else
                SDL_libretro_SendMouseButton(SDL_PRESSED, pressed_to_button(pressed));
            _pressed = pressed;
        }
    }
#undef MOUSE
#undef POINTER
}

static void
mouse_autohide(void)
{
    auto &prev_x = yuriInput.prevX;
    auto &prev_y = yuriInput.prevY;
    auto &frames = yuriInput.frames;

    if (!classical_mouse)
        return;

    int mouse_x, mouse_y;
    SDL_GetMouseState(&mouse_x, &mouse_y);

    if (mouse_x != prev_x || mouse_y != prev_y) {
        frames = 90;            // hide cursor after 1.5s idle
        SDL_ShowCursor(SDL_ENABLE);
    }
    prev_x = mouse_x;
    prev_y = mouse_y;

    if (frames > 0) {
        frames -= 1;
    } else {
        SDL_ShowCursor(SDL_DISABLE);
    }
}

void
retro_run(void)
{
    int x, y;

#ifdef SHINKI_YURI
    if (yuri_finished) {
        environ_cb(RETRO_ENVIRONMENT_SHUTDOWN, nullptr);
        return;
    }
#endif
    input_poll_cb();
#ifdef SHINKI_YURI
    for (unsigned key = 0; key < RETROK_LAST; ++key) {
        bool down = input_state_cb(0, RETRO_DEVICE_KEYBOARD, 0, key) != 0;
        if (down != yuri_keys[key]) {
            yuri_keys[key] = down;
            SDL_libretro_KeyboardCallback(down, key, 0, 0);
        }
    }
#endif
    PumpJoypadEvents();
    PumpMouseEvents();

    // Keep mouse within the window.
    SDL_GetMouseState(&x, &y);
    SDL_WarpMouseInWindow(NULL, x, y);

    mouse_autohide();

#if defined(SHINKI_YURI) && defined(__EMSCRIPTEN__)
    extern bool yuriMovieTick(retro_video_refresh_t, retro_audio_sample_batch_t);
    if (yuriMovieTick(video_cb, audio_batch_cb)) return;
#endif
    SDL_libretro_RefreshVideo(video_cb);
    SDL_libretro_ProduceAudio(audio_batch_cb);
}

size_t
retro_serialize_size(void)
{
    return 0;
}

bool
retro_serialize(void* data, size_t size)
{
    return false;
}

bool
retro_unserialize(const void* data, size_t size)
{
    return false;
}

void
retro_cheat_reset(void)
{
}
void
retro_cheat_set(unsigned index, bool enabled, const char* code)
{
}

bool
retro_load_game_special(unsigned game_type,
                        const struct retro_game_info* info,
                        size_t num_info)
{
    return false;
}

void
retro_unload_game(void)
{
#if defined(SHINKI_YURI) && defined(__EMSCRIPTEN__)
    extern void yuriMovieSession(bool);
    yuriMovieSession(false);
#endif
    SDL_Event event = { SDL_QUIT };
    SDL_PushEvent(&event);
    SDL_WaitThread(game_thread, NULL);
#ifdef SHINKI_YURI
    game_thread = nullptr;
    try { ons.yuriShutdown(); } catch (...) { SDL_Quit(); }
#endif
}

unsigned
retro_get_region(void)
{
    return RETRO_REGION_NTSC;
}

void*
retro_get_memory_data(unsigned id)
{
    return NULL;
}

size_t
retro_get_memory_size(unsigned id)
{
    return 0;
}
