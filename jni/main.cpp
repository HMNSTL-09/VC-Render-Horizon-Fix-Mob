// Horizon Patch - Android / AML port
// Original PC plugin (HorizonPatch.asi): luk234 (memory addresses), Bryxanov1337 (plugin assembly)
// PC patch = 3 operand re-pointings inside CClouds::RenderHorizon (VC 1.0: 0x53F452, 0x53F458, 0x53F45D)
// Android port: hooks CClouds::RenderHorizon in libGTAVC.so (ARM32) and draws the horizon haze
// with the sky-bottom colour (III style) instead of the dark ambient-based colour.

#include <mod/amlmod.h>
#include <mod/logger.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

MYMOD(net.gtavc.horizonpatch, Horizon Patch, 1.0.0, luk234 and Bryxanov1337)

struct CRGBA { uint8_t r, g, b, a; };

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

// tiny status file (AML configs folder) to see what happened without logcat
static void Status(const char* fmt, ...)
{
    const char* base = aml->GetConfigPath();
    if (!base) return;
    char path[512];
    snprintf(path, sizeof(path), "%s/HorizonPatch_status.txt", base);
    FILE* f = fopen(path, "a");
    if (!f) return;
    va_list ap; va_start(ap, fmt);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fputc('\n', f);
    fclose(f);
}

static void RenderHorizon_Hook()
{
    static bool s_first = true;
    if (s_first)
    {
        s_first = false;
        Status("hook CALLED: z=%f tilt=%f W=%d H=%d camFwdZ=%f bottom=%d,%d,%d",
               *ms_horizonZ, *ms_HorizonTilt, RsGlobal[3], RsGlobal[4],
               *(float*)((char*)TheCamera + 24),
               ms_colourBottom->r, ms_colourBottom->g, ms_colourBottom->b);
    }

    // Same early-out as the original: camera looking almost straight down.
    if (*(float*)((char*)TheCamera + 24) < -0.9f) return;

    ms_colourTop->a    = 80;
    ms_colourBottom->a = 230;

    CRGBA base = { ms_colourBottom->r, ms_colourBottom->g, ms_colourBottom->b, 255 };
    CRGBA mid  = base; mid.a = 230;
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
    logger->SetTag("HorizonPatch");
    Status("---- OnModLoad reached ----");

    void* hGame = aml->GetLibHandle("libGTAVC.so");
    Status("libGTAVC handle=%p", hGame);
    if (!hGame) { logger->Error("libGTAVC.so not found"); return; }

    DrawAnyRect     = (DrawAnyRect_t)aml->GetSym(hGame, "_ZN9CSprite2d11DrawAnyRectEffffffffRK5CRGBAS2_S2_S2_");
    ms_horizonZ     = (float*)aml->GetSym(hGame, "_ZN7CClouds11ms_horizonZE");
    ms_HorizonTilt  = (float*)aml->GetSym(hGame, "_ZN7CClouds14ms_HorizonTiltE");
    ms_colourTop    = (CRGBA*)aml->GetSym(hGame, "_ZN7CClouds12ms_colourTopE");
    ms_colourBottom = (CRGBA*)aml->GetSym(hGame, "_ZN7CClouds15ms_colourBottomE");
    ms_colourBkGrd  = (CRGBA*)aml->GetSym(hGame, "_ZN7CClouds14ms_colourBkGrdE");
    RsGlobal        = (int*)  aml->GetSym(hGame, "RsGlobal");
    TheCamera       = (void*) aml->GetSym(hGame, "TheCamera");
    void* target    = (void*) aml->GetSym(hGame, "_ZN7CClouds13RenderHorizonEv");

    Status("syms: draw=%p z=%p tilt=%p top=%p bottom=%p bk=%p rs=%p cam=%p target=%p",
           (void*)DrawAnyRect, (void*)ms_horizonZ, (void*)ms_HorizonTilt, (void*)ms_colourTop,
           (void*)ms_colourBottom, (void*)ms_colourBkGrd, (void*)RsGlobal, TheCamera, target);
    if (!DrawAnyRect || !ms_horizonZ || !ms_HorizonTilt || !ms_colourTop || !ms_colourBottom ||
        !ms_colourBkGrd || !RsGlobal || !TheCamera || !target)
    {
        logger->Error("Missing game symbols, mod disabled (different game version?)");
        return;
    }

    static void* s_orig = nullptr;
    aml->Hook(target, (void*)RenderHorizon_Hook, &s_orig);
    Status("hook installed");
    logger->Info("CClouds::RenderHorizon hooked");
}
