#pragma once
#include <cstdint>

// =====================================================================================
//  VALPODELICA · CYMATICS — motores de estilo, escalas y presets de fábrica
//  Todo el "diseño sonoro duro" vive aquí: edita estas tablas para crear motores nuevos.
// =====================================================================================

namespace cymatics
{

enum FilterMode { LP12 = 0, LP24 = 1, BP = 2 };
enum LfoShape   { LfoSine = 0, LfoTri = 1, LfoSampleHold = 2, LfoDrift = 3 };

struct Style
{
    const char* name;
    const char* tagline;
    uint32_t    colour;        // acento de la interfaz (ARGB)
    int         symmetry;      // simetría radial de la figura cimática

    // ---- osciladores
    float sawLevel;            // capa supersaw
    int   sawVoices;           // 1..7 sierras desafinadas por voz
    float detune;              // centésimas de apertura con DRIFT = 0.5
    float morphLevel;          // oscilador morph (seno → tri → sierra → pulso)
    float morphShape;          // 0..3
    float pwm;                 // profundidad de PWM cuando el morph es pulso
    float subLevel;            // sub-oscilador seno, -1 octava
    float noiseLevel;          // aire base
    float stackA, stackB;      // intervalos extra en semitonos (0 = apagado)
    float stackLevel;

    // ---- filtro
    int   filterMode;
    float cutoff;              // Hz con TONE = 0.5
    float res;                 // 0..1
    float envAmt;              // octavas de envolvente de filtro
    float fAttack, fDecay;     // segundos (escalados por BLOOM)
    int   lfoShape;
    float lfoRate;             // Hz con SWIRL = 0.5
    float lfoDepth;            // octavas con SWIRL = 0.5

    // ---- amplitud (segundos, escalados por BLOOM)
    float attack, decay, sustain, release;
    float vibrato;             // centésimas

    // ---- FX
    float phaserRate;          // Hz
    float delayBeats;          // tiempo del eco en negras
    float delayFb;
    float delayDark;           // corte del lowpass dentro del eco (Hz)
    float revSize;             // 0..1
    float revDamp;             // 0..1
};

inline constexpr int kNumStyles = 8;

inline const Style kStyles[kNumStyles] =
{
    // name      tagline                                        colour       pet
    { "NEBULA",  "Supersaw nebuloso, barrido lento y brillo shimmer", 0xffff3df2, 8,
      0.80f, 7, 28.0f,  0.30f, 1.0f, 0.0f,  0.25f, 0.03f,  12.0f, 0.0f, 0.22f,
      LP24, 1700.0f, 0.25f, 1.2f, 2.0f, 4.0f,  LfoSine, 0.12f, 1.1f,
      1.8f, 3.0f, 0.85f, 4.0f, 3.0f,
      0.15f, 0.75f, 0.45f, 3500.0f, 0.85f, 0.40f },

    { "SWIRL",   "El remolino resonante: filtro que gira y burbujea",  0xff2de2e6, 6,
      0.90f, 5, 14.0f,  0.50f, 3.0f, 0.35f, 0.30f, 0.00f,  0.0f, 0.0f, 0.0f,
      LP24, 650.0f, 0.72f, 2.6f, 0.01f, 1.5f,  LfoTri, 0.35f, 2.4f,
      0.25f, 2.0f, 0.80f, 2.5f, 0.0f,
      0.40f, 0.75f, 0.55f, 4000.0f, 0.70f, 0.35f },

    { "ETHER",   "Campanas de vidrio, armónicos altos y cola infinita", 0xff8fd3ff, 12,
      0.15f, 3, 8.0f,   0.80f, 0.0f, 0.0f,  0.10f, 0.00f,  19.0f, 24.0f, 0.35f,
      LP12, 5200.0f, 0.10f, 0.6f, 0.005f, 2.5f,  LfoSine, 0.07f, 0.4f,
      1.2f, 5.0f, 0.60f, 5.0f, 2.0f,
      0.10f, 1.0f, 0.40f, 6000.0f, 0.95f, 0.30f },

    { "DRONE",   "Tanpura cósmica: quintas, octavas y zumbido de banda", 0xffffb13d, 7,
      0.60f, 3, 6.0f,   0.60f, 2.2f, 0.0f,  0.50f, 0.02f,  7.0f, 12.0f, 0.45f,
      BP,   1200.0f, 0.55f, 0.5f, 3.0f, 6.0f,  LfoDrift, 0.20f, 1.5f,
      2.5f, 4.0f, 1.00f, 6.0f, 4.0f,
      0.08f, 1.0f, 0.35f, 3000.0f, 0.80f, 0.50f },

    { "DUB",     "Acordes dub con ecos oscuros que se pierden en la niebla", 0xffb8ff3d, 5,
      0.50f, 5, 12.0f,  0.50f, 3.0f, 0.40f, 0.40f, 0.02f,  0.0f, 0.0f, 0.0f,
      LP24, 900.0f, 0.35f, 1.6f, 0.03f, 0.8f,  LfoSine, 0.25f, 0.6f,
      0.02f, 1.2f, 0.30f, 1.5f, 0.0f,
      0.10f, 0.75f, 0.70f, 1800.0f, 0.60f, 0.55f },

    { "COSMIC",  "Burbujas sci-fi: sample & hold sobre filtro resonante", 0xffa77bff, 9,
      0.70f, 4, 18.0f,  0.40f, 2.0f, 0.0f,  0.20f, 0.00f,  0.0f, 0.0f, 0.0f,
      LP12, 1100.0f, 0.80f, 0.8f, 0.01f, 1.0f,  LfoSampleHold, 6.0f, 2.0f,
      0.6f, 2.0f, 0.90f, 3.0f, 0.0f,
      0.20f, 0.50f, 0.60f, 5000.0f, 0.80f, 0.35f },

    { "TIDE",    "Máquina de cuerdas con phaser: olas que van y vuelven", 0xff3dffb5, 10,
      1.00f, 7, 20.0f,  0.00f, 0.0f, 0.0f,  0.15f, 0.00f,  0.0f, 0.0f, 0.0f,
      LP12, 3000.0f, 0.10f, 0.3f, 1.0f, 3.0f,  LfoSine, 0.10f, 0.3f,
      1.0f, 2.0f, 1.00f, 3.0f, 2.0f,
      0.08f, 1.0f, 0.30f, 4500.0f, 0.75f, 0.45f },

    { "VORTEX",  "Viento solar: ruido esculpido por un pasabanda errante", 0xffff6b5a, 11,
      0.20f, 3, 30.0f,  0.20f, 1.0f, 0.0f,  0.00f, 0.60f,  0.0f, 0.0f, 0.0f,
      BP,   1500.0f, 0.70f, 0.8f, 3.0f, 5.0f,  LfoDrift, 0.15f, 2.5f,
      3.0f, 4.0f, 1.00f, 6.0f, 0.0f,
      0.12f, 1.0f, 0.40f, 3500.0f, 0.95f, 0.30f },
};

// ganancia de salida por estilo para que todos suenen a volumen parejo
inline const float kStyleGain[kNumStyles] = { 1.0f, 0.95f, 0.6f, 1.45f, 2.2f, 0.6f, 1.0f, 2.0f };

// ---------------------------------------------------------------- escalas del arpegiador
struct Scale { const char* name; int n; int deg[8]; };

inline constexpr int kNumScales = 8;
inline const Scale kScales[kNumScales] =
{
    { "Hijaz",         7, { 0, 1, 4, 5, 7, 8, 10 } },
    { "Dorico",        7, { 0, 2, 3, 5, 7, 9, 10 } },
    { "Lidio",         7, { 0, 2, 4, 6, 7, 9, 11 } },
    { "Mixolidio",     7, { 0, 2, 4, 5, 7, 9, 10 } },
    { "Penta menor",   5, { 0, 3, 5, 7, 10 } },
    { "Bhairav",       7, { 0, 1, 4, 5, 7, 8, 11 } },
    { "Hirajoshi",     5, { 0, 2, 3, 7, 8 } },
    { "Tonos enteros", 6, { 0, 2, 4, 6, 8, 10 } },
};

enum ArpMode { ArpOff = 0, ArpUp, ArpDown, ArpUpDown, ArpRandom, ArpScaleRun, kNumArpModes };
inline const char* kArpModeNames[kNumArpModes] = { "OFF", "UP", "DOWN", "UP/DOWN", "RANDOM", "SCALE RUN" };

inline constexpr int kNumArpRates = 6;
inline const char*  kArpRateNames[kNumArpRates] = { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
inline const double kArpRateBeats[kNumArpRates] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };

// ---------------------------------------------------------------- presets de fábrica
struct Preset
{
    const char* name;
    int   style;
    float tone, swirl, drift, bloom, shimmer, air;
    float res, phase, ensemble, width;
    float echo, space;
    int   arpMode, arpRate, arpOct, scale;
    float glide;
    bool  hold;
};

inline constexpr int kNumPresets = 24;
inline const Preset kPresets[kNumPresets] =
{
//    name                      st  tone  swirl drift bloom shim  air    res  phase ens  width  echo space  arp rate oct scl glide hold
    { "Mother Nebula",           0, 0.50f,0.50f,0.55f,0.55f,0.45f,0.15f, 0.45f,0.25f,0.50f,0.85f, 0.30f,0.65f, 0, 3, 2, 0, 0.00f, false },
    { "Stardust",                0, 0.62f,0.40f,0.70f,0.70f,0.75f,0.30f, 0.40f,0.10f,0.60f,1.00f, 0.25f,0.85f, 0, 3, 2, 0, 0.00f, false },
    { "Slow Orbit",              0, 0.38f,0.70f,0.50f,0.80f,0.30f,0.10f, 0.55f,0.45f,0.40f,0.80f, 0.40f,0.70f, 0, 3, 2, 0, 0.15f, false },

    { "Acid Spiral",             1, 0.45f,0.60f,0.45f,0.40f,0.15f,0.05f, 0.60f,0.40f,0.30f,0.75f, 0.45f,0.55f, 0, 3, 2, 0, 0.00f, false },
    { "Snake Filter",            1, 0.35f,0.85f,0.50f,0.55f,0.20f,0.05f, 0.75f,0.55f,0.35f,0.80f, 0.40f,0.55f, 0, 3, 2, 0, 0.20f, false },
    { "Valpo Madness",           1, 0.55f,0.55f,0.45f,0.25f,0.25f,0.05f, 0.62f,0.35f,0.30f,0.85f, 0.55f,0.50f, 5, 3, 2, 0, 0.05f, true  },

    { "Crystal Bells",           2, 0.55f,0.35f,0.40f,0.40f,0.60f,0.05f, 0.40f,0.10f,0.30f,0.90f, 0.35f,0.80f, 0, 3, 2, 0, 0.00f, false },
    { "Liquid Glass",            2, 0.65f,0.55f,0.55f,0.60f,0.80f,0.10f, 0.50f,0.30f,0.45f,1.00f, 0.30f,0.90f, 3, 4, 3, 2, 0.00f, true  },
    { "Aurora Australis",          2, 0.45f,0.45f,0.60f,0.85f,0.90f,0.20f, 0.45f,0.20f,0.60f,1.00f, 0.25f,0.95f, 0, 3, 2, 0, 0.00f, false },

    { "Cosmic Tanpura",          3, 0.50f,0.45f,0.40f,0.70f,0.20f,0.15f, 0.55f,0.15f,0.30f,0.70f, 0.20f,0.60f, 0, 3, 2, 0, 0.00f, true  },
    { "Meskaline Nights",         3, 0.55f,0.50f,0.45f,0.30f,0.35f,0.10f, 0.55f,0.25f,0.30f,0.80f, 0.50f,0.55f, 5, 4, 2, 5, 0.10f, true  },
    { "Sacred Hum",              3, 0.40f,0.65f,0.55f,0.85f,0.40f,0.30f, 0.65f,0.20f,0.40f,0.75f, 0.25f,0.75f, 0, 3, 2, 0, 0.00f, true  },

    { "Sacred Aura",             4, 0.50f,0.40f,0.45f,0.45f,0.10f,0.10f, 0.45f,0.20f,0.35f,0.80f, 0.60f,0.50f, 0, 3, 2, 0, 0.00f, false },
    { "Submarine Dub",           4, 0.35f,0.55f,0.50f,0.50f,0.15f,0.20f, 0.55f,0.35f,0.40f,0.85f, 0.70f,0.55f, 1, 1, 1, 0, 0.00f, true  },
    { "Harbor Fog",              4, 0.42f,0.35f,0.60f,0.70f,0.35f,0.35f, 0.40f,0.25f,0.55f,0.90f, 0.55f,0.70f, 0, 3, 2, 0, 0.00f, false },

    { "Alien Trip",              5, 0.50f,0.55f,0.45f,0.45f,0.25f,0.05f, 0.65f,0.20f,0.30f,0.85f, 0.45f,0.60f, 0, 3, 2, 0, 0.00f, false },
    { "Lost Probe",              5, 0.40f,0.75f,0.60f,0.70f,0.45f,0.15f, 0.75f,0.30f,0.40f,0.90f, 0.50f,0.75f, 0, 3, 2, 0, 0.30f, false },
    { "Telemetry",               5, 0.55f,0.45f,0.40f,0.25f,0.30f,0.05f, 0.60f,0.15f,0.25f,0.85f, 0.55f,0.55f, 4, 3, 3, 4, 0.00f, true  },

    { "Ensemble Tide",           6, 0.50f,0.45f,0.55f,0.60f,0.25f,0.05f, 0.40f,0.55f,0.85f,0.90f, 0.20f,0.65f, 0, 3, 2, 0, 0.00f, false },
    { "Neon Strings",            6, 0.62f,0.40f,0.50f,0.45f,0.40f,0.05f, 0.40f,0.35f,1.00f,1.00f, 0.25f,0.70f, 0, 3, 2, 0, 0.00f, false },
    { "Phase Wave",              6, 0.45f,0.60f,0.60f,0.75f,0.30f,0.10f, 0.50f,0.90f,0.70f,0.95f, 0.30f,0.75f, 0, 3, 2, 0, 0.00f, false },

    { "Solar Wind",              7, 0.50f,0.50f,0.50f,0.70f,0.40f,0.40f, 0.60f,0.15f,0.30f,1.00f, 0.25f,0.85f, 0, 3, 2, 0, 0.00f, true  },
    { "Andean Vortex",           7, 0.45f,0.80f,0.65f,0.60f,0.50f,0.55f, 0.70f,0.30f,0.35f,1.00f, 0.35f,0.80f, 0, 3, 2, 0, 0.00f, true  },
    { "Forest Breath",           7, 0.40f,0.40f,0.55f,0.90f,0.30f,0.70f, 0.55f,0.10f,0.40f,0.90f, 0.20f,0.90f, 0, 3, 2, 0, 0.00f, true  },
};

} // namespace cymatics
