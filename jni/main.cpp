// Render Horizon Fix (Android / AML port of luk234's eASIer "III Style Render Horizon Gradient")
// Target: GTA Vice City Android (libGTAVC.so, ARM32)
//
// What it does:
//   Replaces CClouds::RenderHorizon so the haze below the horizon uses the
//   sky-bottom colour (III style) instead of the dark ambient-based colour.
//   Optional: [Settings] Colour = R G B  overrides the haze colour.

#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

MYMODCFG(net.gtavc.renderhorizonfix, Render Horizon Fix, 1.0.0, luk234)

struct CRGBA { uint8_t r, g, b, a; };

// ---- game symbols (all exported by libGTAVC.so) ----
typedef void (*DrawAnyRect_t)(float, float, float, float, float, float, float, float,
                              const CRGBA&, const CRGBA&, const CRGBA&, const CRGBA&);

static DrawAnyRect_t DrawAnyRect = nullptr;
static float*  ms_horizonZ    = nullptr;
static float*  ms_HorizonTilt = nullptr;
static CRGBA*  ms_colourTop    = nullptr;
static CRGBA*  ms_colourBottom = nullptr;
static CRGBA*  ms_colourBkGrd  = nullptr;
static int*    RsGlobal   = nullptr;   // [3] = width, [4] = height
static void*   TheCamera  = nullptr;   // +24 = forward.z

// ---- config ----
static bool    g_bCustom = false;
static uint8_t g_Col[3]  = { 255, 255, 255 };

static int HexVal(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// Accepts: "255 128 0"  "255,128,0"  "#FF8000"  "0xFF8000"  ("auto"/empty -> false)
static bool ParseColour(const char* s, uint8_t out[3])
{
    while (*s == ' ' || *s == '\t') ++s;
    if (*s == '#' || (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')))
    {
        s += (*s == '#') ? 1 : 2;
        int v[6];
        for (int i = 0; i < 6; ++i)
        {
            v[i] = HexVal(s[i]);
            if (v[i] < 0) return false;
        }
        out[0] = (uint8_t)(v[0] * 16 + v[1]);
        out[1] = (uint8_t)(v[2] * 16 + v[3]);
        out[2] = (uint8_t)(v[4] * 16 + v[5]);
        return true;
    }
    int n = 0, val[3] = { 0, 0, 0 };
    while (*s && n < 3)
    {
        if (*s >= '0' && *s <= '9')
        {
            int x = 0;
            while (*s >= '0' && *s <= '9') { x = x * 10 + (*s - '0'); if (x > 9999) x = 9999; ++s; }
            val[n++] = x > 255 ? 255 : x;
        }
        else ++s;
    }
    if (n != 3) return false;
    for (int i = 0; i < 3; ++i) out[i] = (uint8_t)val[i];
    return true;
}

// ---- replacement for CClouds::RenderHorizon ----
static void RenderHorizon_Hook()
{
    // Same early-out as the original: camera looking almost straight down.
    if (*(float*)((char*)TheCamera + 24) < -0.9f) return;

    ms_colourTop->a    = 80;
    ms_colourBottom->a = 230;

    CRGBA base;
    if (g_bCustom) { base.r = g_Col[0]; base.g = g_Col[1]; base.b = g_Col[2]; }
    else           { base.r = ms_colourBottom->r; base.g = ms_colourBottom->g; base.b = ms_colourBottom->b; }
    base.a = 255;
    CRGBA mid = base; mid.a = 230;
    *ms_colourBkGrd = base;

    const float z = *ms_horizonZ;
    const float t = *ms_HorizonTilt;
    const float W = (float)RsGlobal[3];
    const float H = (float)RsGlobal[4];
    const float band = (H / 448.0f) * 32.0f;

    // 1) thin strip: sky top (alpha 80) -> haze (alpha 230)
    DrawAnyRect(0.0f, z + t, W, z - t,
                0.0f, z + t + 4.0f, W, z - t + 4.0f,
                *ms_colourTop, *ms_colourTop, mid, mid);

    // 2) gradient band: haze (230) -> haze (255)
    const float y1 = z + t + band + 4.0f;
    const float y2 = z - t + band + 4.0f;
    DrawAnyRect(0.0f, z + t + 4.0f, W, z - t + 4.0f,
                0.0f, y1, W, y2,
                mid, mid, base, base);

    // 3) solid fill down to the bottom of the screen
    DrawAnyRect(0.0f, y1, W, y2,
                0.0f, (y1 < H) ? H : y1, W, (y2 < H) ? H : y2,
                base, base, base, base);
}

extern "C" void OnModLoad()
{
    logger->SetTag("RenderHorizonFix");

    ConfigEntry* eCol = cfg->Bind("Colour", "auto", "Settings");
    char buf[64] = { 0 };
    eCol->GetString(buf, sizeof(buf));
    g_bCustom = ParseColour(buf, g_Col);
    cfg->Save();
    if (g_bCustom) logger->Info("Custom haze colour: %d %d %d", g_Col[0], g_Col[1], g_Col[2]);
    else           logger->Info("Haze colour: auto (sky bottom colour)");

    void* hGame = aml->GetLibHandle("libGTAVC.so");
    if (!hGame) { logger->Error("libGTAVC.so not found"); return; }

    DrawAnyRect     = (DrawAnyRect_t)aml->GetSym(hGame, "_ZN9CSprite2d11DrawAnyRectEffffffffRK5CRGBAS2_S2_S2_");
    ms_horizonZ     = (float*)aml->GetSym(hGame, "_ZN7CClouds11ms_horizonZE");
    ms_HorizonTilt  = (float*)aml->GetSym(hGame, "_ZN7CClouds14ms_HorizonTiltE");
    ms_colourTop    = (CRGBA*)aml->GetSym(hGame, "_ZN7CClouds12ms_colourTopE");
    ms_colourBottom = (CRGBA*)aml->GetSym(hGame, "_ZN7CClouds15ms_colourBottomE");
    ms_colourBkGrd  = (CRGBA*)aml->GetSym(hGame, "_ZN7CClouds14ms_colourBkGrdE");
    RsGlobal        = (int*)  aml->GetSym(hGame, "RsGlobal");
    TheCamera       =         aml->GetSym(hGame, "TheCamera");
    void* target    =         aml->GetSym(hGame, "_ZN7CClouds13RenderHorizonEv");

    if (!DrawAnyRect || !ms_horizonZ || !ms_HorizonTilt || !ms_colourTop || !ms_colourBottom ||
        !ms_colourBkGrd || !RsGlobal || !TheCamera || !target)
    {
        logger->Error("Missing game symbols, mod disabled (different game version?)");
        return;
    }

    static void* s_orig = nullptr;
    aml->Hook(target, (void*)RenderHorizon_Hook, &s_orig);
    logger->Info("CClouds::RenderHorizon hooked");
}
