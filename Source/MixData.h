#pragma once

// Dados da tabela de mix: cada elemento tem um offset (dB) relativo ao pico do kick.
// Alvo do elemento = pico do kick + offset.
namespace gz
{
    enum class Band { grave, medio, agudo };

    struct Element
    {
        const char* name;   // nome completo (UTF-8)
        const char* shortName;
        Band band;
        float offsetDb;
    };

    inline constexpr Element elements[] =
    {
        { "Kick",                  "Kick",   Band::grave,   0.0f },
        { "808 / Sub",             "808",    Band::grave,  -1.0f },
        { "Voz principal",         "Voz",    Band::medio,  -2.0f },
        { "Baixo / Guitarra",      "Baixo",  Band::grave,  -3.0f },
        { "Snare / Clap",          "Snare",  Band::medio,  -4.0f },
        { "Backing vocals",        "Backs",  Band::medio,  -9.0f },
        { "Ad-libs / Dobras",      "Ad-libs",Band::medio,  -8.0f },
        { "Melodia / Keys",        "Keys",   Band::medio, -10.0f },
        { "Vocal chops",          "Chops",  Band::medio, -11.0f },
        { "Congas",                "Congas", Band::medio, -12.0f },
        { "Hi-hat",                "Hat",    Band::agudo, -12.0f },
        { "Open hat",              "Open",   Band::agudo, -13.0f },
        { "Perc / Shaker",        "Perc",   Band::agudo, -14.0f },
        { "Dikanza",               "Dikanza",Band::agudo, -15.0f },
        { "Pads / FX",             "Pads",   Band::agudo, -16.0f },
        { "Riser / Impact",      "Riser",  Band::agudo, -17.0f },
    };

    inline constexpr int numElements = (int) (sizeof (elements) / sizeof (elements[0]));

    inline constexpr float kickMin = -18.0f, kickMax = -4.0f, kickDefault = -10.0f;
    inline constexpr float offsetMin = -30.0f, offsetMax = 6.0f;
    inline constexpr float toleranceDb = 1.5f;      // faixa +- em volta do alvo
    inline constexpr float masterHigh = -3.0f, masterLow = -6.0f;
}
