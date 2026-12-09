#include <SDL/SDL.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <algorithm>
#include <vector>
#include <thread>
#include <mutex>
#include <atomic>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

const int SCREEN_W = 640;
const int SCREEN_H = 480;
const int SAMPLE_RATE = 44100;
const int BUFFER_SIZE = 2048;

enum RGJoyButton {
    JOY_A        = 0,
    JOY_B        = 1,
    JOY_X        = 2,
    JOY_Y        = 3,
    JOY_L1       = 5,
    JOY_R1       = 6,
    JOY_SELECT   = 7,
    JOY_START    = 8,
    JOY_MENU     = 9,
    JOY_VOL_UP   = 10,
    JOY_VOL_DOWN = 11
};

static const uint8_t FONT5X7[][5] = {
    {0x00,0x00,0x00,0x00,0x00},{0x00,0x00,0x5F,0x00,0x00},{0x00,0x07,0x00,0x07,0x00},
    {0x14,0x7F,0x14,0x7F,0x14},{0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,0x08,0x64,0x62},
    {0x36,0x49,0x55,0x22,0x50},{0x00,0x05,0x03,0x00,0x00},{0x00,0x1C,0x22,0x41,0x00},
    {0x00,0x41,0x22,0x1C,0x00},{0x14,0x08,0x3E,0x08,0x14},{0x08,0x08,0x3E,0x08,0x08},
    {0x00,0x50,0x30,0x00,0x00},{0x08,0x08,0x08,0x08,0x08},{0x00,0x60,0x60,0x00,0x00},
    {0x20,0x10,0x08,0x04,0x02},{0x3E,0x51,0x49,0x45,0x3E},{0x00,0x42,0x7F,0x40,0x00},
    {0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},{0x18,0x14,0x12,0x7F,0x10},
    {0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E},{0x00,0x36,0x36,0x00,0x00},
    {0x00,0x56,0x36,0x00,0x00},{0x08,0x14,0x22,0x41,0x00},{0x14,0x14,0x14,0x14,0x14},
    {0x00,0x41,0x22,0x14,0x08},{0x02,0x01,0x51,0x09,0x06},{0x32,0x49,0x79,0x41,0x3E},
    {0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},{0x7F,0x09,0x09,0x09,0x01},
    {0x3E,0x41,0x49,0x49,0x7A},{0x7F,0x08,0x08,0x08,0x7F},{0x00,0x41,0x7F,0x41,0x00},
    {0x20,0x40,0x41,0x3F,0x01},{0x7F,0x08,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},
    {0x7F,0x02,0x0C,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},
    {0x46,0x49,0x49,0x49,0x31},{0x01,0x01,0x7F,0x01,0x01},{0x3F,0x40,0x40,0x40,0x3F},
    {0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,0x08,0x14,0x63},
    {0x07,0x08,0x70,0x08,0x07},{0x61,0x51,0x49,0x45,0x43},{0x00,0x7F,0x41,0x41,0x00},
    {0x02,0x04,0x08,0x10,0x20},{0x00,0x41,0x41,0x7F,0x00},{0x04,0x02,0x01,0x02,0x04},
    {0x40,0x40,0x40,0x40,0x40}
};

enum WaveType { WAVE_SIN = 0, WAVE_SAW, WAVE_SQR, WAVE_WHT, WAVE_PNK, WAVE_MTL, WAVE_COUNT };
const char* WAVE_NAMES[] = { "SIN", "SAW", "SQR", "WHT", "PNK", "MTL" };

enum DistType { DIST_DRV = 0, DIST_BIT, DIST_FLD, DIST_RNG, DIST_COUNT };
const char* DIST_NAMES[] = { "DRV", "BIT", "FLD", "RNG" };

struct SynthChannel {
    float wave;
    float freq;
    float distType;
    float distAmt;
    float cutoff;
    float vol;

    bool active;
    float trigEnv;

    double phase;
    double metalPhases[6];
    float pinkB0, pinkB1, pinkB2;
    float lpState;
    float holdSample;
    int holdCounter;
    double lfoPhase;
    float lastOut;

    void init(int idx) {
        wave = (idx == 0) ? 0.6f : (idx == 1 ? 0.8f : 0.2f);
        freq = (idx == 0) ? 0.25f : (idx == 1 ? 0.45f : 0.15f);
        distType = (float)idx / (float)DIST_COUNT;
        distAmt = 0.35f;
        cutoff = 0.75f;
        vol = 0.65f;
        active = (idx == 0);
        trigEnv = 0.0f;
        phase = 0.0;
        for (int i = 0; i < 6; i++) metalPhases[i] = 0.0;
        pinkB0 = pinkB1 = pinkB2 = 0.0f;
        lpState = 0.0f;
        holdSample = 0.0f;
        holdCounter = 0;
        lfoPhase = 0.0;
        lastOut = 0.0f;
    }

    int getWaveIndex() const {
        int w = (int)(wave * WAVE_COUNT);
        return std::min(w, WAVE_COUNT - 1);
    }

    int getDistIndex() const {
        int d = (int)(distType * DIST_COUNT);
        return std::min(d, DIST_COUNT - 1);
    }

    float getFreqHz() const {
        return 25.0f * std::pow(160.0f, freq);
    }
};

SynthChannel channels[3];
float scopeBuffer[SCREEN_W];
int scopeWriteIdx = 0;

std::mutex audioMtx;
std::atomic<bool> appRunning{true};
bool audioActive = false;
char audioStatusStr[64] = "INIT...";

float masterVolume = 0.8f;
const float MASTER_VOLUME_STEP = 0.05f;

float processChannel(SynthChannel& ch, float prevChOut) {
    float env = ch.active ? 1.0f : ch.trigEnv;
    if (ch.trigEnv > 0.0001f) {
        ch.trigEnv *= 0.9994f;
    } else {
        ch.trigEnv = 0.0f;
    }

    if (env <= 0.0001f || ch.vol <= 0.001f) {
        ch.lastOut = 0.0f;
        return 0.0f;
    }

    ch.lfoPhase += 2.5 / SAMPLE_RATE;
    if (ch.lfoPhase >= 1.0) ch.lfoPhase -= 1.0;
    float lfoVal = std::sin(ch.lfoPhase * 2.0 * M_PI);

    float hz = ch.getFreqHz() * (1.0f + lfoVal * 0.04f);
    double inc = hz / SAMPLE_RATE;
    ch.phase += inc;
    if (ch.phase >= 1.0) ch.phase -= 1.0;

    float osc = 0.0f;
    int wIdx = ch.getWaveIndex();
    float white = ((float)rand() / (float)RAND_MAX) * 2.0f - 1.0f;

    switch (wIdx) {
        case WAVE_SIN:
            osc = std::sin(ch.phase * 2.0 * M_PI);
            break;
        case WAVE_SAW:
            osc = (float)(ch.phase * 2.0 - 1.0);
            break;
        case WAVE_SQR:
            osc = (ch.phase < 0.5) ? 1.0f : -1.0f;
            break;
        case WAVE_WHT:
            osc = white;
            break;
        case WAVE_PNK:
            ch.pinkB0 = 0.99765f * ch.pinkB0 + white * 0.0990460f;
            ch.pinkB1 = 0.96300f * ch.pinkB1 + white * 0.2965164f;
            ch.pinkB2 = 0.57000f * ch.pinkB2 + white * 1.0526913f;
            osc = (ch.pinkB0 + ch.pinkB1 + ch.pinkB2 + white * 0.1848f) * 0.25f;
            break;
        case WAVE_MTL: {
            const double ratios[6] = {1.0, 1.483, 1.932, 2.546, 2.630, 3.897};
            float sum = 0.0f;
            for (int i = 0; i < 6; i++) {
                ch.metalPhases[i] += inc * ratios[i];
                if (ch.metalPhases[i] >= 1.0) ch.metalPhases[i] -= 1.0;
                sum += (ch.metalPhases[i] < 0.5) ? 1.0f : -1.0f;
            }
            osc = sum / 6.0f;
            break;
        }
    }

    int dIdx = ch.getDistIndex();
    float amt = ch.distAmt;
    float sig = osc;

    switch (dIdx) {
        case DIST_DRV: {
            float drive = 1.0f + amt * 18.0f;
            sig = std::tanh(sig * drive);
            break;
        }
        case DIST_BIT: {
            int downsample = 1 + (int)(amt * 38.0f);
            if (++ch.holdCounter >= downsample) {
                ch.holdCounter = 0;
                float levels = std::pow(2.0f, 1.5f + (1.0f - amt) * 6.5f);
                ch.holdSample = std::round(sig * levels) / levels;
            }
            sig = ch.holdSample;
            break;
        }
        case DIST_FLD: {
            float gain = 1.0f + amt * 6.0f;
            sig = std::sin(sig * gain * M_PI * 0.5f);
            break;
        }
        case DIST_RNG: {
            float mod = sig * prevChOut * 2.5f;
            sig = sig * (1.0f - amt) + mod * amt;
            break;
        }
    }

    float cut = std::clamp(ch.cutoff + lfoVal * 0.12f + ch.trigEnv * 0.25f, 0.02f, 0.99f);
    float alpha = cut * cut;
    ch.lpState += alpha * (sig - ch.lpState);
    sig = ch.lpState;

    sig *= ch.vol * env;
    ch.lastOut = sig;
    return sig;
}

void generateAudioBuffer(Sint16* out, int frames) {
    std::lock_guard<std::mutex> lock(audioMtx);
    for (int i = 0; i < frames; i++) {
        float c0 = processChannel(channels[0], channels[2].lastOut);
        float c1 = processChannel(channels[1], c0);
        float c2 = processChannel(channels[2], c1);

        float mix = std::tanh((c0 + c1 + c2) * 0.85f);
        Sint16 sample = (Sint16)(mix * masterVolume * 30000.0f);
        out[i * 2]     = sample;
        out[i * 2 + 1] = sample;

        if (i % 4 == 0) {
            scopeBuffer[scopeWriteIdx] = mix;
            scopeWriteIdx = (scopeWriteIdx + 1) % SCREEN_W;
        }
    }
}

void audioWorkerThread() {
    const char* cmds[] = {
        "aplay -q -t raw -f S16_LE -r 44100 -c 2 -D default",
        "aplay -q -t raw -f S16_LE -r 44100 -c 2 -D plughw:0,0",
        "aplay -q -t raw -f S16_LE -r 44100 -c 2 -D hw:0,0"
    };
    const char* names[] = { "APLAY DEFAULT", "APLAY PLUGHW", "APLAY HW:0,0" };

    Sint16 buf[BUFFER_SIZE * 2];

    for (int attempt = 0; attempt < 3 && appRunning; attempt++) {
        printf("[AUDIO] Trying %s...\n", cmds[attempt]);
        FILE* pipe = popen(cmds[attempt], "w");
        if (!pipe) continue;

        generateAudioBuffer(buf, BUFFER_SIZE);
        size_t written = std::fwrite(buf, sizeof(Sint16), BUFFER_SIZE * 2, pipe);
        std::fflush(pipe);

        if (written == BUFFER_SIZE * 2) {
            audioActive = true;
            std::snprintf(audioStatusStr, sizeof(audioStatusStr), "OK (%s)", names[attempt]);
            printf("[AUDIO] %s\n", audioStatusStr);

            while (appRunning) {
                generateAudioBuffer(buf, BUFFER_SIZE);
                if (std::fwrite(buf, sizeof(Sint16), BUFFER_SIZE * 2, pipe) != BUFFER_SIZE * 2) {
                    break;
                }
                std::fflush(pipe);
            }
            pclose(pipe);
            return;
        }
        pclose(pipe);
    }

    audioActive = false;
    std::snprintf(audioStatusStr, sizeof(audioStatusStr), "FAILED (APLAY)");
    printf("[AUDIO] %s\n", audioStatusStr);
}

// --- Графические примитивы ---

inline void putPixel(SDL_Surface* s, int x, int y, Uint32 col) {
    if (x < 0 || x >= s->w || y < 0 || y >= s->h) return;
    Uint32* pixels = (Uint32*)s->pixels;
    pixels[y * (s->pitch / 4) + x] = col;
}

void drawLine(SDL_Surface* s, int x0, int y0, int x1, int y1, Uint32 col) {
    int dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy, e2;
    while (true) {
        putPixel(s, x0, y0, col);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void drawRectOutline(SDL_Surface* s, int x, int y, int w, int h, Uint32 col) {
    drawLine(s, x, y, x + w - 1, y, col);
    drawLine(s, x, y + h - 1, x + w - 1, y + h - 1, col);
    drawLine(s, x, y, x, y + h - 1, col);
    drawLine(s, x + w - 1, y, x + w - 1, y + h - 1, col);
}

void drawFillRect(SDL_Surface* s, int x, int y, int w, int h, Uint32 col) {
    SDL_Rect r = {(Sint16)x, (Sint16)y, (Uint16)w, (Uint16)h};
    SDL_FillRect(s, &r, col);
}

void drawCircle(SDL_Surface* s, int cx, int cy, int r, Uint32 col) {
    int x = r, y = 0, err = 0;
    while (x >= y) {
        putPixel(s, cx + x, cy + y, col); putPixel(s, cx + y, cy + x, col);
        putPixel(s, cx - y, cy + x, col); putPixel(s, cx - x, cy + y, col);
        putPixel(s, cx - x, cy - y, col); putPixel(s, cx - y, cy - x, col);
        putPixel(s, cx + y, cy - x, col); putPixel(s, cx + x, cy - y, col);
        y++;
        if (err <= 0) { err += 2 * y + 1; }
        if (err > 0) { x--; err -= 2 * x + 1; }
    }
}

void drawArc(SDL_Surface* s, int cx, int cy, int r, float startDeg, float endDeg, Uint32 col, int thickness = 2) {
    float step = 1.5f;
    for (int t = 0; t < thickness; t++) {
        int rad = r - t;
        int prevX = -1, prevY = -1;
        for (float a = startDeg; a <= endDeg; a += step) {
            float radA = (a - 90.0f) * M_PI / 180.0f;
            int px = cx + (int)(std::cos(radA) * rad);
            int py = cy + (int)(std::sin(radA) * rad);
            if (prevX != -1) drawLine(s, prevX, prevY, px, py, col);
            prevX = px; prevY = py;
        }
    }
}

void drawChar(SDL_Surface* s, int x, int y, char c, Uint32 col, int scale = 1) {
    if (c >= 'a' && c <= 'z') c -= 32;
    if (c < 32 || c > 95) c = '?';
    const uint8_t* glyph = FONT5X7[c - 32];
    for (int colIdx = 0; colIdx < 5; colIdx++) {
        uint8_t line = glyph[colIdx];
        for (int rowIdx = 0; rowIdx < 7; rowIdx++) {
            if (line & (1 << rowIdx)) {
                drawFillRect(s, x + colIdx * scale, y + rowIdx * scale, scale, scale, col);
            }
        }
    }
}

void drawTextCentered(SDL_Surface* s, int cx, int y, const char* str, Uint32 col, int scale = 1) {
    int len = std::strlen(str);
    int totalW = len * (6 * scale) - scale;
    int startX = cx - totalW / 2;
    for (int i = 0; i < len; i++) {
        drawChar(s, startX + i * 6 * scale, y, str[i], col, scale);
    }
}

void drawTextLeft(SDL_Surface* s, int x, int y, const char* str, Uint32 col, int scale = 1) {
    int len = std::strlen(str);
    for (int i = 0; i < len; i++) {
        drawChar(s, x + i * 6 * scale, y, str[i], col, scale);
    }
}

void drawKnob(SDL_Surface* s, int cx, int cy, float val, const char* label, const char* valText,
              Uint32 accentCol, Uint32 bgArcCol, Uint32 textCol, bool selected, bool channelActive) {
    Uint32 activeCol = channelActive ? accentCol : 0xFF555966;
    Uint32 lblCol = selected ? 0xFFFFFFFF : (channelActive ? 0xFF9EA4B3 : 0xFF555966);

    if (selected) {
        drawRectOutline(s, cx - 44, cy - 38, 88, 82, activeCol);
        drawFillRect(s, cx - 44, cy - 38, 88, 12, activeCol);
        lblCol = 0xFF111215;
    }

    drawTextCentered(s, cx, cy - 35, label, lblCol, 1);
    drawArc(s, cx, cy, 22, -135.0f, 135.0f, bgArcCol, 2);

    float endAngle = -135.0f + val * 270.0f;
    if (val > 0.01f) {
        drawArc(s, cx, cy, 22, -135.0f, endAngle, activeCol, 3);
    }

    drawCircle(s, cx, cy, 16, selected ? 0xFF282C37 : 0xFF1A1C23);
    drawCircle(s, cx, cy, 15, 0xFF2E323E);

    float radA = (endAngle - 90.0f) * M_PI / 180.0f;
    int x0 = cx + (int)(std::cos(radA) * 5);
    int y0 = cy + (int)(std::sin(radA) * 5);
    int x1 = cx + (int)(std::cos(radA) * 15);
    int y1 = cy + (int)(std::sin(radA) * 15);
    drawLine(s, x0, y0, x1, y1, selected ? 0xFFFFFFFF : activeCol);

    drawTextCentered(s, cx, cy + 28, valText, selected ? 0xFFFFFFFF : textCol, 1);
}

void drawTopButton(SDL_Surface* s, int x, int y, int w, int h, const char* label,
                   Uint32 ledAccent, bool focused, int flashFrames) {
    Uint32 fillCol = 0xFF1A1D24;
    Uint32 borderCol = focused ? 0xFFFFFFFF : 0xFF3A3F4D;
    Uint32 txtCol = focused ? 0xFFFFFFFF : 0xFFB8BECA;

    if (flashFrames > 0) {
        fillCol = ledAccent;
        borderCol = 0xFFFFFFFF;
        txtCol = 0xFF111215;
    } else if (focused) {
        fillCol = 0xFF282D38;
    }

    drawFillRect(s, x, y + 2, w, h, 0xFF0A0B0D);
    int offsetY = (flashFrames > 0) ? 2 : 0;

    drawFillRect(s, x, y + offsetY, w, h, fillCol);
    drawRectOutline(s, x, y + offsetY, w, h, borderCol);

    Uint32 ledCol = (flashFrames > 0) ? 0xFF111215 : (focused ? ledAccent : 0xFF4B5262);
    drawFillRect(s, x + 7, y + offsetY + (h / 2) - 2, 4, 4, ledCol);

    drawTextCentered(s, x + w / 2 + 4, y + offsetY + (h / 2) - 3, label, txtCol, 1);
}

int main(int argc, char* argv[]) {
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);
    std::srand((unsigned int)std::time(nullptr));

    printf("[INIT] STARTING NOISEBRICK...\n");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK) != 0) {
        printf("[INIT] SDL_Init FAILED: %s\n", SDL_GetError());
        return 1;
    }
    SDL_ShowCursor(SDL_DISABLE);
    SDL_JoystickEventState(SDL_ENABLE);
    SDL_Joystick* joy = SDL_JoystickOpen(0);

    if (joy) {
        printf("[JOY] OPENED: %s (BTNS:%d HATS:%d)\n",
               SDL_JoystickName(0), SDL_JoystickNumButtons(joy), SDL_JoystickNumHats(joy));
    } else {
        printf("[JOY] FAILED TO OPEN JOYSTICK 0!\n");
    }

    SDL_Surface* screen = SDL_SetVideoMode(SCREEN_W, SCREEN_H, 32, SDL_SWSURFACE);
    if (!screen) {
        printf("[INIT] SDL_SetVideoMode FAILED: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    for (int i = 0; i < 3; i++) channels[i].init(i);

    const Uint32 chColors[3] = { 0xFF00E5FF, 0xFFFFB300, 0xFFFF4081 };
    const Uint32 bgCol = 0xFF111215;
    const Uint32 gridCol = 0xFF242730;
    const Uint32 bgArcCol = 0xFF2A2E39;
    const Uint32 textCol = 0xFFB8BECA;

    int curCol = 0;
    int curRow = 0;
    int topBtnIdx = 1;
    int rndFlashFrames = 0;
    int dbgFlashFrames = 0;

    bool debugMode = false;
    int lastBtnCode = -1;
    char lastBtnState[16] = "NONE";
    int lastHatVal = 0;
    std::vector<std::string> debugHistory;

    bool audioStarted = false;
    int frameCounter = 0;
    SDL_Event ev;

    auto logDebugEvent = [&](const char* msg) {
        printf("%s\n", msg);
        debugHistory.push_back(msg);
        if (debugHistory.size() > 9) debugHistory.erase(debugHistory.begin());
    };

    auto adjustParam = [&](float delta) {
        if (curRow < 0) return;
        int chIdx = curCol / 2;
        int subCol = curCol % 2;
        int paramIdx = curRow * 2 + subCol;
        SynthChannel& ch = channels[chIdx];

        float* target = nullptr;
        switch (paramIdx) {
            case 0: target = &ch.wave; break;
            case 1: target = &ch.freq; break;
            case 2: target = &ch.distType; break;
            case 3: target = &ch.distAmt; break;
            case 4: target = &ch.cutoff; break;
            case 5: target = &ch.vol; break;
        }
        if (target) {
            std::lock_guard<std::mutex> lock(audioMtx);
            *target = std::clamp(*target + delta, 0.0f, 1.0f);
        }
    };

    auto randomizeChannel = [&](int idx) {
        std::lock_guard<std::mutex> lock(audioMtx);
        channels[idx].wave     = (float)rand() / (float)RAND_MAX;
        channels[idx].freq     = (float)rand() / (float)RAND_MAX;
        channels[idx].distType = (float)rand() / (float)RAND_MAX;
        channels[idx].distAmt  = 0.15f + 0.85f * ((float)rand() / (float)RAND_MAX);
        channels[idx].cutoff   = 0.20f + 0.80f * ((float)rand() / (float)RAND_MAX);
    };

    auto triggerRandomAll = [&]() {
        for (int i = 0; i < 3; i++) randomizeChannel(i);
        rndFlashFrames = 10;
    };

    auto moveLeft = [&]() {
        if (curRow < 0) topBtnIdx = (topBtnIdx + 1) % 2;
        else curCol = (curCol + 5) % 6;
    };
    auto moveRight = [&]() {
        if (curRow < 0) topBtnIdx = (topBtnIdx + 1) % 2;
        else curCol = (curCol + 1) % 6;
    };
    auto moveUp = [&]() {
        if (curRow == 0) curRow = -1;
        else if (curRow > 0) curRow--;
        else curRow = 2;
    };
    auto moveDown = [&]() {
        if (curRow < 2) curRow++;
        else curRow = -1;
    };

    while (appRunning) {
        if (!audioStarted && frameCounter == 3) {
            std::thread(audioWorkerThread).detach();
            audioStarted = true;
        }
        frameCounter++;

        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) appRunning = false;

            if (ev.type == SDL_JOYHATMOTION) {
                lastHatVal = ev.jhat.value;
                char buf[64];
                std::snprintf(buf, sizeof(buf), "[HAT] HAT=%d VAL=%d", ev.jhat.hat, ev.jhat.value);
                logDebugEvent(buf);

                if (!debugMode) {
                    if (ev.jhat.value & SDL_HAT_LEFT)  moveLeft();
                    if (ev.jhat.value & SDL_HAT_RIGHT) moveRight();
                    if (ev.jhat.value & SDL_HAT_UP)    moveUp();
                    if (ev.jhat.value & SDL_HAT_DOWN)  moveDown();
                }
            }

            if (ev.type == SDL_JOYBUTTONUP) {
                lastBtnCode = ev.jbutton.button;
                std::snprintf(lastBtnState, sizeof(lastBtnState), "RELEASED");
            }

            if (ev.type == SDL_JOYBUTTONDOWN) {
                int btn = ev.jbutton.button;
                lastBtnCode = btn;
                std::snprintf(lastBtnState, sizeof(lastBtnState), "PRESSED");

                char buf[64];
                std::snprintf(buf, sizeof(buf), "[BTN] CODE = %d", btn);
                logDebugEvent(buf);

                if (debugMode) {
                    if (btn == JOY_A) {
                        debugMode = false;
                        dbgFlashFrames = 6;
                    } else if (btn == JOY_B) {
                        std::lock_guard<std::mutex> lock(audioMtx);
                        channels[0].active = true;
                        channels[0].wave = 0.05f;
                        channels[0].freq = 0.56f;
                        channels[0].distAmt = 0.0f;
                        channels[0].cutoff = 1.0f;
                        channels[0].vol = 0.85f;
                        logDebugEvent("[TEST] CH1 SINE 440HZ TRIGGERED!");
                    } else if (btn == JOY_START && joy && SDL_JoystickGetButton(joy, JOY_SELECT)) {
                        appRunning = false;
                    }
                    continue;
                }

                int chIdx = curCol / 2;
                bool isSelectHeld = (joy && SDL_JoystickGetButton(joy, JOY_SELECT));

                switch (btn) {
                    case JOY_L1:
                        adjustParam(isSelectHeld ? -0.12f : -0.02f);
                        break;
                    case JOY_R1:
                        adjustParam(isSelectHeld ? +0.12f : +0.02f);
                        break;
                    case JOY_A:
                        if (curRow == -1) {
                            if (topBtnIdx == 0) {
                                debugMode = true;
                                dbgFlashFrames = 8;
                            } else {
                                triggerRandomAll();
                            }
                        } else {
                            std::lock_guard<std::mutex> lock(audioMtx);
                            channels[chIdx].active = !channels[chIdx].active;
                        }
                        break;
                    case JOY_B: {
                        std::lock_guard<std::mutex> lock(audioMtx);
                        channels[chIdx].trigEnv = 1.0f;
                        break;
                    }
                    case JOY_X:
                        randomizeChannel(chIdx);
                        rndFlashFrames = 6;
                        break;
                    case JOY_Y:
                        triggerRandomAll();
                        break;
                    case JOY_MENU:
                        appRunning = false;
                        break;
                    case JOY_START:
                        if (isSelectHeld) appRunning = false;
                        break;
                    case JOY_VOL_UP: {
                        std::lock_guard<std::mutex> lock(audioMtx);
                        masterVolume = std::clamp(masterVolume + MASTER_VOLUME_STEP, 0.0f, 1.0f);
                        break;
                    }
                    case JOY_VOL_DOWN: {
                        std::lock_guard<std::mutex> lock(audioMtx);
                        masterVolume = std::clamp(masterVolume - MASTER_VOLUME_STEP, 0.0f, 1.0f);
                        break;
                    }
                    default: break;
                }
            }
        }

        if (rndFlashFrames > 0) rndFlashFrames--;
        if (dbgFlashFrames > 0) dbgFlashFrames--;

        SDL_LockSurface(screen);
        drawFillRect(screen, 0, 0, SCREEN_W, SCREEN_H, bgCol);

        int scopeH = 115;
        drawRectOutline(screen, 10, 8, SCREEN_W - 20, scopeH, gridCol);
        drawLine(screen, 11, 8 + scopeH / 2, SCREEN_W - 11, 8 + scopeH / 2, 0xFF1A1D24);
        drawTextCentered(screen, 68, 15, "NOISEBRICK // 3CH", 0xFF6B7280, 1);

        {
            std::lock_guard<std::mutex> lock(audioMtx);
            char volStr[24];
            std::snprintf(volStr, sizeof(volStr), "VOL %d%%", (int)(masterVolume * 100.0f + 0.5f));
            drawTextCentered(screen, 68, 26, volStr, 0xFF6B7280, 1);
        }

        int prevX = 12;
        int prevY = 8 + scopeH / 2;
        for (int x = 12; x < SCREEN_W - 12; x++) {
            int idx = (scopeWriteIdx + x) % SCREEN_W;
            float valS = scopeBuffer[idx];
            int y = (8 + scopeH / 2) - (int)(valS * (scopeH * 0.42f));
            y = std::clamp(y, 10, 8 + scopeH - 2);
            drawLine(screen, prevX, prevY, x, y, 0xFFE5E7EB);
            prevX = x; prevY = y;
        }

        drawTopButton(screen, SCREEN_W - 196, 13, 76, 22, "DEBUG", 0xFFFFB300,
                      (curRow == -1 && topBtnIdx == 0), dbgFlashFrames);
        drawTopButton(screen, SCREEN_W - 114, 13, 98, 22, "RANDOM [Y]", 0xFF00E5FF,
                      (curRow == -1 && topBtnIdx == 1), rndFlashFrames);

        if (debugMode) {
            int boxX = 20, boxY = 132, boxW = SCREEN_W - 40, boxH = SCREEN_H - 160;
            drawFillRect(screen, boxX, boxY, boxW, boxH, 0xFF16181F);
            drawRectOutline(screen, boxX, boxY, boxW, boxH, 0xFFFFB300);
            drawFillRect(screen, boxX, boxY, boxW, 18, 0xFFFFB300);
            drawTextCentered(screen, SCREEN_W / 2, boxY + 5, "HARDWARE & INPUT DIAGNOSTIC // DEBUG MODE", 0xFF111215, 1);

            char infoLine[96];
            std::snprintf(infoLine, sizeof(infoLine), "JOYSTICK: %s | AUDIO: %s",
                          joy ? SDL_JoystickName(0) : "NONE", audioStatusStr);
            drawTextLeft(screen, boxX + 14, boxY + 28, infoLine, audioActive ? 0xFF00E5FF : 0xFFFF4081, 1);

            char curCodeStr[96];
            if (lastBtnCode >= 0) {
                std::snprintf(curCodeStr, sizeof(curCodeStr), "LAST BUTTON: CODE = %d (%s)   |   LAST HAT = %d",
                              lastBtnCode, lastBtnState, lastHatVal);
            } else {
                std::snprintf(curCodeStr, sizeof(curCodeStr), "PRESS ANY BUTTON TO SEE ITS CODE...   |   LAST HAT = %d", lastHatVal);
            }
            drawFillRect(screen, boxX + 14, boxY + 46, boxW - 28, 22, 0xFF222631);
            drawTextLeft(screen, boxX + 20, boxY + 53, curCodeStr, 0xFFFFFFFF, 1);

            drawTextLeft(screen, boxX + 14, boxY + 76,
                         "MAP: A=0 B=1 X=2 Y=3 L1=5 R1=6 SEL=7 START=8 MENU=9 VOL+=10 VOL-=11",
                         0xFF9EA4B3, 1);

            drawTextLeft(screen, boxX + 14, boxY + 96, "EVENT LOG:", 0xFFFFB300, 1);
            for (size_t i = 0; i < debugHistory.size(); i++) {
                drawTextLeft(screen, boxX + 14, boxY + 112 + (int)i * 14, debugHistory[i].c_str(), 0xFFB8BECA, 1);
            }

            drawTextCentered(screen, SCREEN_W / 2, boxY + boxH - 16,
                             "[B] FORCE 440HZ TONE   |   [A] CLOSE DEBUG   |   [SEL+START] EXIT APP",
                             0xFF00E5FF, 1);
        } else {
            int colW = (SCREEN_W - 20) / 3;
            int topY = 130;
            int bottomY = SCREEN_H - 24;

            for (int c = 0; c < 3; c++) {
                int x0 = 10 + c * colW;
                SynthChannel& ch = channels[c];
                Uint32 accent = chColors[c];

                drawRectOutline(screen, x0 + 2, topY, colW - 4, bottomY - topY, gridCol);

                char header[32];
                std::snprintf(header, sizeof(header), "CH %d [%s]", c + 1, ch.active ? "ON" : "MUTE");
                if (ch.active) {
                    drawFillRect(screen, x0 + 2, topY, colW - 4, 16, accent);
                    drawTextCentered(screen, x0 + colW / 2, topY + 5, header, 0xFF111215, 1);
                } else {
                    drawTextCentered(screen, x0 + colW / 2, topY + 5, header, 0xFF6B7280, 1);
                }

                char valStr[6][16];
                std::snprintf(valStr[0], 16, "%s", WAVE_NAMES[ch.getWaveIndex()]);
                std::snprintf(valStr[1], 16, "%d HZ", (int)ch.getFreqHz());
                std::snprintf(valStr[2], 16, "%s", DIST_NAMES[ch.getDistIndex()]);
                std::snprintf(valStr[3], 16, "%d%%", (int)(ch.distAmt * 100));
                std::snprintf(valStr[4], 16, "%d%%", (int)(ch.cutoff * 100));
                std::snprintf(valStr[5], 16, "%d%%", (int)(ch.vol * 100));

                const char* labels[6] = { "WAVE", "FREQ", "TYPE", "DIST", "CUT", "VOL" };
                float vals[6] = { ch.wave, ch.freq, ch.distType, ch.distAmt, ch.cutoff, ch.vol };

                for (int r = 0; r < 3; r++) {
                    for (int sc = 0; sc < 2; sc++) {
                        int pIdx = r * 2 + sc;
                        int kx = x0 + (sc == 0 ? colW / 4 + 2 : (colW * 3) / 4 - 2);
                        int ky = topY + 62 + r * 95;
                        bool isSel = (curRow >= 0) && (curCol == c * 2 + sc) && (curRow == r);

                        drawKnob(screen, kx, ky, vals[pIdx], labels[pIdx], valStr[pIdx],
                                 accent, bgArcCol, textCol, isSel, ch.active);
                    }
                }
            }
        }

        drawTextCentered(screen, SCREEN_W / 2, SCREEN_H - 15,
                         "DPAD:NAV L1/R1:FINE SEL+L1/R1:FAST A:MUTE B:TRIG X:RND-CH Y:RND-ALL MENU:EXIT",
                         0xFF6B7280, 1);

        SDL_UnlockSurface(screen);
        SDL_Flip(screen);
        SDL_Delay(16);
    }

    if (joy) SDL_JoystickClose(joy);
    SDL_Quit();
    return 0;
}
