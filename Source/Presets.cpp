#include "Presets.h"

namespace rmp
{
const std::vector<Preset>& factoryPresets()
{
    // nombre, categoría, tipo, escala, compás, tono, complejidad, octava, bpm, instrumento, ataque, release, brillo, efectos
    static const std::vector<Preset> p {
        { "Perreo 2005",        0, 3, 1,0, 9,3,5, 92,  0, 0,.2f,.8f,  { { Fx::saturation,0,.3f }, { Fx::delay,0,.2f } } },
        { "Marquesina",         0, 2, 1,0, 2,3,5, 95,  2, 0,.2f,.85f, { { Fx::groove,0,.5f }, { Fx::reverb,0,.2f } } },
        { "Carta de Amor",      1,14, 1,0, 4,2,5, 88,  4, 0,.5f,.7f,  { { Fx::reverb,1,.35f }, { Fx::delay,0,.2f } } },
        { "Luna Morada",        1, 3, 0,0, 5,3,5, 90,  9, 0,.6f,.75f, { { Fx::chorus,0,.4f }, { Fx::reverb,1,.35f } } },
        { "Dembow Capital",     2,12, 4,0, 0,4,5, 118, 6, 0,.15f,.9f, { { Fx::distortion,0,.2f }, { Fx::gate,1,.6f } } },
        { "Bulto Dominicano",   2, 4, 1,0, 7,4,5, 120, 1, 0,.15f,.9f, { { Fx::groove,1,.6f }, { Fx::stutter,0,.3f } } },
        { "Radio Hit",          3,13, 5,0, 9,3,5, 96,  1, 0,.3f,.8f,  { { Fx::pump,0,.5f }, { Fx::width,0,.8f }, { Fx::delay,0,.2f } } },
        { "Verano Pop Urbano",  3,13, 0,0, 7,3,5, 100, 0, 0,.3f,.8f,  { { Fx::chorus,0,.35f }, { Fx::compressor,0,.35f } } },
        { "Sombra",             4,15, 4,0, 1,3,4, 90,  6, 0,.4f,.45f, { { Fx::halfTime,1,.5f }, { Fx::reverb,2,.3f } } },
        { "Callejón",           4,15, 2,0, 6,4,4, 94,  0, 0,.3f,.5f,  { { Fx::distortion,0,.25f }, { Fx::filter,0,.2f } } },
        { "Intro Neón",         5, 0, 1,0, 6,3,5, 94,  0, 0,.5f,.85f, { { Fx::delay,1,.35f }, { Fx::reverb,1,.35f }, { Fx::width,0,1 } } },
        { "Intro Láser",        5, 0, 5,0, 11,4,5, 96, 2, 0,.4f,1,    { { Fx::phaser,0,.4f }, { Fx::delay,1,.3f } } },
        { "Kanki Original",     6, 2, 1,0, 10,3,5, 93, 2, 0,.2f,.9f,  { { Fx::pump,0,.5f }, { Fx::reverb,0,.2f } } },
        { "Kanki Flow Doble",   6, 2, 4,0, 8,4,5, 98,  2, 0,.2f,.85f, { { Fx::saturation,0,.35f }, { Fx::delay,0,.25f } } },
        { "Cuerdas del Barrio", 7, 1, 1,0, 2,3,4, 92,  3,.1f,.6f,.6f, { { Fx::reverb,2,.35f }, { Fx::width,0,.8f } } },
        { "Strings Cortados",   7, 1, 2,0, 9,3,5, 95,  3, 0,.3f,.75f, { { Fx::gate,1,.85f }, { Fx::reverb,1,.3f } } },
        { "Piano de Medianoche",8, 5, 1,0, 0,2,4, 86,  4, 0,.6f,.65f, { { Fx::reverb,1,.3f } } },
        { "Piano Sincero",      8, 5, 0,0, 3,3,4, 90,  4, 0,.5f,.75f, { { Fx::chorus,2,.25f }, { Fx::reverb,0,.25f } } },
        { "808 Profundo",       9,10, 1,0, 5,2,5, 94,  8, 0,.3f,.5f,  { { Fx::saturation,2,.4f }, { Fx::compressor,1,.5f } } },
        { "Bajo Rebote",        9, 9, 1,0, 7,3,5, 96,  7, 0,.15f,.5f, { { Fx::pump,0,.6f }, { Fx::distortion,1,.2f } } },
        { "Kingston Ecuador",  10, 4, 3,0, 9,3,5, 102, 1, 0,.2f,.8f,  { { Fx::delay,2,.3f }, { Fx::groove,2,.4f } } },
        { "Riddim Tropical",   10,12, 0,0, 5,3,5, 104,10, 0,.2f,.85f, { { Fx::reverb,0,.25f } } },
        { "Marimba de Esmeraldas", 11, 3, 1,2, 4,4,5, 112, 10, 0,.3f,.85f, { { Fx::reverb,0,.3f } } },
        { "Marimba Urbana",        11,13, 1,0, 2,3,5, 96,  10, 0,.3f,.8f,  { { Fx::groove,0,.4f }, { Fx::delay,0,.2f } } } };
    return p;
}
}
