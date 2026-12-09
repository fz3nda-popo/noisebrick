#include <SDL/SDL.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <algorithm>
#include <vector>
#include <string>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

const int SCREEN_W = 640;
const int SCREEN_H = 480;
const int SAMPLE_RATE = 44100;
const int BUFFER_SIZE = 2048;

// Текущая карта кнопок джойстика (будем уточнять через вкладку DEBUG)
enum RGJoyButton {
    JOY_B        = 0,
    JOY_A        = 1,
    JOY_Y        = 2,
    JOY_X        = 3,
    JOY_L1       = 4,
    JOY_R1       = 5,
    JOY_L2       = 6,
    JOY_R2       = 7,
    JOY_SELECT   = 8,
    JOY_START    = 9,
    JOY_MENU     = 10,
    JOY_VOL_UP   = 11,
    JOY_VOL_DOWN = 12
};

// Компактный встроенный шрифт 5x7 (ASCII 32..95)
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

float masterVolume = 0.8f;
const float MASTER_VOLUME_STEP = 0.05f;

// Журнал событий для окна DEBUG
std::vector<std::string> debugLogs;
void pushDebugLog(const char* fmt, ...) {
    char buf[128];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    printf("%s\n", buf);
    debugLogs.push_back(std::string(buf));
    if (debugLogs.size() > 14) {
        debugLogs.erase(debugLogs.begin());
    }
}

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
        case WAVE_SIN: osc = std::sin(ch.phase * 2.0 * M_PI); break;
        case WAVE_SAW: osc = (float)(ch.phase * 2.0 - 1.0); break;
        case WAVE_SQR: osc = (ch.phase < 0.5) ? 1.0f : -1.0f; break;
        case WAVE_WHT: osc = white; break;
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

void audioCallback(void* userdata, Uint8* stream, int len) {
    Sint16* out = (Sint16*)stream;
    int frames = len / (2 * sizeof(Sint16));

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

void drawTextLeft(SDL_Surface* s, int x, int y, const char* str, Uint32 col, int scale = 1) {
    int len = std::strlen(str);
    for (int i = 0; i < len; i++) {
        drawChar(s, x + i * 6 * scale, y, str[i], col, scale);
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

void drawTopButton(SDL_Surface* s, int x, int y, int w, int h, const char* text,
                   bool focused, bool activeState, Uint32 activeColor, int flashFrames) {
    Uint32 fillCol = 0xFF1A1D24;
    Uint32 borderCol = focused ? 0xFFFFFFFF : 0xFF3A3F4D;
    Uint32 txtCol = focused ? 0xFFFFFFFF : 0xFFB8BECA;

    if (flashFrames > 0 || activeState) {
        fillCol = activeColor;
        borderCol = 0xFFFFFFFF;
        txtCol = 0xFF111215;
    } else if (focused) {
        fillCol = 0xFF282D38;
    }

    drawFillRect(s, x, y + 2, w, h, 0xFF0A0B0D);
    int offsetY = (flashFrames > 0 || activeState) ? 2 : 0;

    drawFillRect(s, x, y + offsetY, w, h, fillCol);
    drawRectOutline(s, x, y + offsetY, w, h, borderCol);

    Uint32 ledCol = (flashFrames > 0 || activeState) ? 0xFF111215 : (focused ? activeColor : 0xFF4B5262);
    drawFillRect(s, x + 7, y + offsetY + (h / 2) - 2, 4, 4, ledCol);

    drawTextCentered(s, x + w / 2 + 4, y + offsetY + (h / 2) - 3, text, txtCol, 1);
}

int main(int argc, char* argv[]) {
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);
    std::srand((unsigned int)std::time(nullptr));

    pushDebugLog("[INIT] STARTING NOISEBRICK...");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_AUDIO) != 0) {
        pushDebugLog("[ERR] SDL_INIT: %s", SDL_GetError());
        return 1;
    }
    SDL_ShowCursor(SDL_DISABLE);
    SDL_JoystickEventState(SDL_ENABLE);
    SDL_Joystick* joy = SDL_JoystickOpen(0);
    if (joy) {
        pushDebugLog("[JOY] OPENED: %s (BTNS:%d HATS:%d)",
                     SDL_JoystickName(0), SDL_JoystickNumButtons(joy), SDL_JoystickNumHats(joy));
    } else {
        pushDebugLog("[JOY] NONE (%s)", SDL_GetError());
    }

    SDL_Surface* screen = SDL_SetVideoMode(SCREEN_W, SCREEN_H, 32, SDL_SWSURFACE);
    if (!screen) {
        pushDebugLog("[ERR] VIDEOMODE: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    char audioDriverName[64] = "NONE";
    bool audioOK = false;

    for (int i = 0; i < 3; i++) channels[i].init(i);

    const Uint32 chColors[3] = { 0xFF00E5FF, 0xFFFFB300, 0xFFFF4081 };
    const Uint32 bgCol = 0xFF111215;
    const Uint32 gridCol = 0xFF242730;
    const Uint32 bgArcCol = 0xFF2A2E39;
    const Uint32 textCol = 0xFFB8BECA;

    // Навигация:
    // curRow == -1 -> верхняя панель: topBtnIdx == 0 (DEBUG), topBtnIdx == 1 (RANDOM)
    // curRow == 0..2 -> сетка крутилок curCol == 0..5
    int curCol = 0;
    int curRow = 0;
    int topBtnIdx = 1; // По умолчанию при переходе вверх фокус на RANDOM, влево -> DEBUG
    int rndFlashFrames = 0;
    bool debugMode = false;

    bool running = true;
    bool audioStarted = false;
    int frameCounter = 0;
    SDL_Event ev;

    auto adjustParam = [&](float delta) {
        if (curRow < 0 || debugMode) return;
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
            SDL_LockAudio();
            *target = std::clamp(*target + delta, 0.0f, 1.0f);
            SDL_UnlockAudio();
        }
    };

    auto randomizeChannel = [&](int idx) {
        SDL_LockAudio();
        channels[idx].wave     = (float)rand() / (float)RAND_MAX;
        channels[idx].freq     = (float)rand() / (float)RAND_MAX;
        channels[idx].distType = (float)rand() / (float)RAND_MAX;
        channels[idx].distAmt  = 0.15f + 0.85f * ((float)rand() / (float)RAND_MAX);
        channels[idx].cutoff   = 0.20f + 0.80f * ((float)rand() / (float)RAND_MAX);
        SDL_UnlockAudio();
    };

    auto triggerRandomAll = [&]() {
        for (int i = 0; i < 3; i++) randomizeChannel(i);
        rndFlashFrames = 10;
        pushDebugLog("[ACT] RANDOM ALL CHANNELS");
    };

    auto moveLeft = [&]() {
        if (curRow == -1) {
            topBtnIdx = (topBtnIdx == 0) ? 1 : 0;
        } else {
            curCol = (curCol + 5) % 6;
        }
    };
    auto moveRight = [&]() {
        if (curRow == -1) {
            topBtnIdx = (topBtnIdx == 0) ? 1 : 0;
        } else {
            curCol = (curCol + 1) % 6;
        }
    };
    auto moveUp = [&]() {
        if (debugMode) return;
        if (curRow == 0) curRow = -1;
        else if (curRow > 0) curRow--;
        else curRow = 2;
    };
    auto moveDown = [&]() {
        if (debugMode) return;
        if (curRow < 2) curRow++;
        else curRow = -1;
    };

    // Тестовый звуковой импульс из меню DEBUG (включает 440 Гц синус на 1-м канале)
    auto triggerTestTone = [&]() {
        SDL_LockAudio();
        channels[0].wave = 0.0f; // SIN
        channels[0].freq = 0.56f; // ~440 Hz
        channels[0].distType = 0.0f;
        channels[0].distAmt = 0.0f;
        channels[0].cutoff = 1.0f;
        channels[0].vol = 0.85f;
        channels[0].active = true;
        SDL_UnlockAudio();
        pushDebugLog("[TEST] 440HZ TONE TRIGGERED ON CH1");
    };

    while (running) {
        if (!audioStarted && frameCounter == 3) {
            SDL_AudioSpec desired;
            std::memset(&desired, 0, sizeof(desired));
            desired.freq = SAMPLE_RATE;
            desired.format = AUDIO_S16SYS;
            desired.channels = 2;
            desired.samples = BUFFER_SIZE;
            desired.callback = audioCallback;
            desired.userdata = NULL;
            if (SDL_OpenAudio(&desired, NULL) == 0) {
                SDL_AudioDriverName(audioDriverName, sizeof(audioDriverName));
                audioOK = true;
                SDL_PauseAudio(0);
                pushDebugLog("[AUDIO] OK! DRIVER: %s", audioDriverName);
            } else {
                pushDebugLog("[AUDIO] FAIL: %s", SDL_GetError());
            }
            audioStarted = true;
        }
        frameCounter++;

        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;

            if (ev.type == SDL_JOYHATMOTION) {
                pushDebugLog("[HAT] HAT=%d VAL=%d", (int)ev.jhat.hat, (int)ev.jhat.value);
                if (!debugMode) {
                    if (ev.jhat.value & SDL_HAT_LEFT)  moveLeft();
                    if (ev.jhat.value & SDL_HAT_RIGHT) moveRight();
                    if (ev.jhat.value & SDL_HAT_UP)    moveUp();
                    if (ev.jhat.value & SDL_HAT_DOWN)  moveDown();
                }
            }

            if (ev.type == SDL_JOYBUTTONDOWN) {
                int btn = (int)ev.jbutton.button;
                int chIdx = curCol / 2;

                // В режиме DEBUG фиксируем абсолютно ВСЕ нажатия без выхода!
                if (debugMode) {
                    pushDebugLog("[BTN DOWN] CODE = %d", btn);
                    if (btn == JOY_A) {
                        // Выход из режима DEBUG по кнопке A
                        debugMode = false;
                        pushDebugLog("[DEBUG] CLOSED");
                    } else if (btn == JOY_B) {
                        // Тестовый звук по кнопке B
                        triggerTestTone();
                    } else if (btn == JOY_START && joy && SDL_JoystickGetButton(joy, JOY_SELECT)) {
                        // Надёжный аварийный выход только при одновременном зажатии SELECT + START
                        running = false;
                    }
                    continue;
                }

                // Обычный режим работы синтезатора
                pushDebugLog("[BTN] %d", btn);
                switch (btn) {
                    case JOY_L1: adjustParam(-0.02f); break;
                    case JOY_R1: adjustParam(+0.02f); break;
                    case JOY_L2: adjustParam(-0.12f); break;
                    case JOY_R2: adjustParam(+0.12f); break;

                    case JOY_A:
                        if (curRow == -1) {
                            if (topBtnIdx == 0) {
                                debugMode = true;
                                pushDebugLog("[DEBUG] OPENED - PRESS ANY KEY");
                            } else {
                                triggerRandomAll();
                            }
                        } else {
                            SDL_LockAudio();
                            channels[chIdx].active = !channels[chIdx].active;
                            SDL_UnlockAudio();
                        }
                        break;
                    case JOY_B:
                        SDL_LockAudio();
                        channels[chIdx].trigEnv = 1.0f;
                        SDL_UnlockAudio();
                        break;
                    case JOY_X:
                        randomizeChannel(chIdx);
                        rndFlashFrames = 6;
                        break;
                    case JOY_Y:
                        triggerRandomAll();
                        break;
                    case JOY_START:
                        if (joy && SDL_JoystickGetButton(joy, JOY_SELECT)) {
                            running = false;
                        }
                        break;
                    case JOY_VOL_UP:
                        SDL_LockAudio();
                        masterVolume = std::clamp(masterVolume + MASTER_VOLUME_STEP, 0.0f, 1.0f);
                        SDL_UnlockAudio();
                        break;
                    case JOY_VOL_DOWN:
                        SDL_LockAudio();
                        masterVolume = std::clamp(masterVolume - MASTER_VOLUME_STEP, 0.0f, 1.0f);
                        SDL_UnlockAudio();
                        break;
                    default:
                        break;
                }
            }

            if (ev.type == SDL_JOYBUTTONUP && debugMode) {
                pushDebugLog("[BTN UP]   CODE = %d", (int)ev.jbutton.button);
            }

            // Клавиатура для тестов на ПК
            if (ev.type == SDL_KEYDOWN) {
                if (ev.key.keysym.sym == SDLK_d) debugMode = !debugMode;
                if (ev.key.keysym.sym == SDLK_ESCAPE) running = false;
                if (!debugMode) {
                    int chIdx = curCol / 2;
                    switch (ev.key.keysym.sym) {
                        case SDLK_LEFT:  moveLeft(); break;
                        case SDLK_RIGHT: moveRight(); break;
                        case SDLK_UP:    moveUp(); break;
                        case SDLK_DOWN:  moveDown(); break;
                        case SDLK_e:     adjustParam(-0.02f); break;
                        case SDLK_t:     adjustParam(+0.02f); break;
                        case SDLK_LCTRL:
                            if (curRow == -1) {
                                if (topBtnIdx == 0) debugMode = true;
                                else triggerRandomAll();
                            } else {
                                SDL_LockAudio();
                                channels[chIdx].active = !channels[chIdx].active;
                                SDL_UnlockAudio();
                            }
                            break;
                        case SDLK_LALT:
                            SDL_LockAudio();
                            channels[chIdx].trigEnv = 1.0f;
                            SDL_UnlockAudio();
                            break;
                        case SDLK_SPACE: randomizeChannel(chIdx); rndFlashFrames = 6; break;
                        case SDLK_LSHIFT: triggerRandomAll(); break;
                        default: break;
                    }
                } else {
                    pushDebugLog("[KEY] SYM = %d", (int)ev.key.keysym.sym);
                }
            }
        }

        if (rndFlashFrames > 0) rndFlashFrames--;

        // --- Рендеринг ---
        SDL_LockSurface(screen);
        drawFillRect(screen, 0, 0, SCREEN_W, SCREEN_H, bgCol);

        // 1. Верхняя панель (общая для обоих режимов)
        int scopeH = 115;
        drawRectOutline(screen, 10, 8, SCREEN_W - 20, scopeH, gridCol);
        drawLine(screen, 11, 8 + scopeH / 2, SCREEN_W - 11, 8 + scopeH / 2, 0xFF1A1D24);
        drawTextCentered(screen, 68, 15, "NOISEBRICK // 3CH", 0xFF6B7280, 1);

        {
            SDL_LockAudio();
            float mv = masterVolume;
            SDL_UnlockAudio();
            char volStr[24];
            std::snprintf(volStr, sizeof(volStr), "VOL %d%%", (int)(mv * 100.0f + 0.5f));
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

        // Две кнопки в правом верхнем углу: [ DEBUG ] слева от [ RANDOM [Y] ]
        drawTopButton(screen, SCREEN_W - 204, 13, 82, 22, "DEBUG",
                      (curRow == -1 && topBtnIdx == 0), debugMode, 0xFFFFB300, 0);
        drawTopButton(screen, SCREEN_W - 114, 13, 98, 22, "RANDOM [Y]",
                      (curRow == -1 && topBtnIdx == 1), false, 0xFF00E5FF, rndFlashFrames);

        int topY = 130;
        int bottomY = SCREEN_H - 24;

        if (debugMode) {
            // --- ВКЛАДКА ОТЛАДКИ (DEBUG CONSOLE) ---
            drawRectOutline(screen, 10, topY, SCREEN_W - 20, bottomY - topY, 0xFFFFB300);
            drawFillRect(screen, 10, topY, SCREEN_W - 20, 18, 0xFFFFB300);
            drawTextCentered(screen, SCREEN_W / 2, topY + 6, "HARDWARE & INPUT DEBUGGER (EXIT LOCKED)", 0xFF111215, 1);

            // Системная сводка
            char sysInfo[128];
            std::snprintf(sysInfo, sizeof(sysInfo), "AUDIO: %s (%s)  |  JOYSTICK: %s",
                          audioOK ? "ACTIVE" : "FAILED", audioDriverName,
                          joy ? SDL_JoystickName(0) : "NONE");
            drawTextLeft(screen, 22, topY + 26, sysInfo, 0xFF00E5FF, 1);

            drawTextLeft(screen, 22, topY + 42,
                         "PRESS BUTTONS IN ORDER: L1 -> R1 -> L2 -> R2 -> VOL+ -> VOL- -> SELECT -> START -> MENU",
                         0xFFE5E7EB, 1);
            drawLine(screen, 20, topY + 54, SCREEN_W - 20, topY + 54, gridCol);

            // Вывод последних 14 событий в реальном времени
            int logY = topY + 62;
            for (size_t i = 0; i < debugLogs.size(); i++) {
                Uint32 rowCol = (i == debugLogs.size() - 1) ? 0xFF00E5FF : 0xFFB8BECA;
                drawTextLeft(screen, 24, logY + (int)i * 17, debugLogs[i].c_str(), rowCol, 1);
            }

            drawTextCentered(screen, SCREEN_W / 2, SCREEN_H - 15,
                             "[A]: CLOSE DEBUG   [B]: TEST 440HZ TONE   [SELECT+START]: FORCE EXIT",
                             0xFFFFB300, 1);
        } else {
            // --- ОСНОВНОЙ ЭКРАН СИНТЕЗАТОРА (3 КОЛОНКИ КРУТИЛОК) ---
            int colW = (SCREEN_W - 20) / 3;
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

            drawTextCentered(screen, SCREEN_W / 2, SCREEN_H - 15,
                             "DPAD:NAV  L1/R1:FINE  L2/R2:FAST  A:ACT/MUTE  B:TRIG  X:RND-CH  Y:RND-ALL  SEL+ST:EXIT",
                             0xFF6B7280, 1);
        }

        SDL_UnlockSurface(screen);
        SDL_Flip(screen);
        SDL_Delay(16);
    }

    if (audioStarted) SDL_CloseAudio();
    if (joy) SDL_JoystickClose(joy);
    SDL_Quit();
    return 0;
}
