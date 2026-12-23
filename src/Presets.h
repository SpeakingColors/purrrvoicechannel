// Factory presets, the same list and values as the mockup (docs/mockup/index.html, P(...)).
#pragma once
#include <juce_core/juce_core.h>
#include <vector>
namespace pvc {
struct Preset { juce::String name; std::vector<std::pair<juce::String, float>> v; };
inline std::vector<Preset> factoryPresets()
{
    // ids as in the plugin: tube = index (0 Kit Cat .. 9 Alley Cat), eqpre 1 = pre comp, emode 1 = gate, lf 1 = 150 Hz, hf 1 = 15 kHz
    return {
        { "Init (clean start)", { { "tcol", 0 } } },
        { "Lead Vocal, polished", { { "tube", 2 }, { "tcol", 22 }, { "tvoice", 130 }, { "hpon", 1 }, { "hpf", 85 }, { "hps", 1 }, { "thr", -22 }, { "ratio", 2.5f }, { "att", 8 }, { "rel", 250 }, { "ds", 35 }, { "dsf", 7000 }, { "m1g", -2 }, { "m1f", 300 }, { "m2g", 2 }, { "m2f", 3500 }, { "hg", 2.5f }, { "hf", 1 }, { "makeup", 6 } } },
        { "Airy Vocal, wide and shiny", { { "tube", 6 }, { "tcol", 12 }, { "tvoice", 190 }, { "hpon", 1 }, { "hpf", 110 }, { "hps", 1 }, { "thr", -24 }, { "ratio", 3 }, { "att", 5 }, { "rel", 180 }, { "ds", 50 }, { "dsf", 8000 }, { "m1g", -2.5f }, { "m1f", 350 }, { "hg", 2 }, { "hf", 1 }, { "makeup", 8 } } },
        { "Rap / Spoken, tight", { { "tube", 4 }, { "tcol", 32 }, { "tvoice", 120 }, { "hpon", 1 }, { "hpf", 90 }, { "hps", 2 }, { "thr", -26 }, { "ratio", 4 }, { "att", 3 }, { "rel", 150 }, { "ds", 50 }, { "dsf", 6500 }, { "m1g", -2 }, { "m1f", 250 }, { "m2g", 2.5f }, { "m2f", 4000 }, { "hg", 1.5f }, { "hf", 0 }, { "makeup", 10 } } },
        { "Warm Tube Vocal", { { "tube", 3 }, { "tcol", 42 }, { "tvoice", 110 }, { "gpos", 12 }, { "hpon", 1 }, { "hpf", 70 }, { "hps", 1 }, { "thr", -20 }, { "ratio", 2 }, { "att", 15 }, { "rel", 500 }, { "lg", 1.5f }, { "lf", 1 }, { "m2g", 2 }, { "m2f", 3000 }, { "hg", 2.5f }, { "hf", 1 } } },
        { "Hardstyle Vocal Chop", { { "tube", 4 }, { "tcol", 62 }, { "tvoice", 190 }, { "hpon", 1 }, { "hpf", 150 }, { "hps", 2 }, { "thr", -28 }, { "ratio", 6 }, { "att", 2 }, { "rel", 120 }, { "ds", 35 }, { "dsf", 8000 }, { "m1g", -3 }, { "m1f", 400 }, { "m2g", 2.5f }, { "m2f", 3000 }, { "hg", 2 }, { "hf", 1 }, { "makeup", 14 } } },
        { "Podcast / Voice-over, clean", { { "tube", 0 }, { "tcol", 8 }, { "hpon", 1 }, { "hpf", 75 }, { "hps", 2 }, { "thr", -24 }, { "ratio", 3 }, { "att", 6 }, { "rel", 250 }, { "ds", 35 }, { "dsf", 6500 }, { "ethr", -46 }, { "emode", 0 }, { "erel", 250 }, { "m1g", -1.5f }, { "m1f", 200 }, { "m2g", 2 }, { "m2f", 4500 }, { "hg", 1.5f }, { "hf", 1 }, { "makeup", 7.5f } } },
        { "Noisy Room Clean-up", { { "tube", 0 }, { "tcol", 5 }, { "hpon", 1 }, { "hpf", 100 }, { "hps", 2 }, { "ethr", -44 }, { "emode", 1 }, { "erange", 30 }, { "erel", 180 }, { "thr", -22 }, { "ratio", 2 }, { "att", 10 }, { "rel", 300 }, { "m1g", -3 }, { "m1f", 250 }, { "makeup", 5.5f } } },
        { "Phone Call Effect", { { "tube", 7 }, { "tcol", 70 }, { "hpon", 1 }, { "hpf", 400 }, { "hps", 3 }, { "lpon", 1 }, { "lpf", 3200 }, { "lps", 3 }, { "thr", -30 }, { "ratio", 8 }, { "att", 1 }, { "rel", 80 }, { "m2g", 4 }, { "m2f", 1800 }, { "makeup", 16 } } },
        { "Acid 303, dirty tube", { { "tube", 5 }, { "tcol", 65 }, { "tvoice", 170 }, { "gpos", 10 }, { "hpon", 1 }, { "hpf", 60 }, { "hps", 1 }, { "thr", -20 }, { "ratio", 3 }, { "att", 12 }, { "rel", 90 }, { "m2g", 2 }, { "m2f", 2200 }, { "makeup", 1 } } },
        { "Acid 303, OTT lift", { { "tube", 5 }, { "tcol", 45 }, { "tvoice", 150 }, { "gpos", 10 }, { "hpon", 1 }, { "hpf", 60 }, { "hps", 1 }, { "thr", -20 }, { "ratio", 3 }, { "att", 12 }, { "rel", 90 }, { "lift", 60 }, { "makeup", 2 } } },
        { "Supersaw Lead, wide", { { "tube", 6 }, { "tcol", 20 }, { "tvoice", 210 }, { "hpon", 1 }, { "hpf", 140 }, { "hps", 1 }, { "thr", -18 }, { "ratio", 2 }, { "att", 20 }, { "rel", 150 }, { "m1g", -1.5f }, { "m1f", 350 }, { "makeup", 3 } } },
        { "Supersaw, OTT lift", { { "tube", 6 }, { "tcol", 15 }, { "tvoice", 170 }, { "hpon", 1 }, { "hpf", 140 }, { "hps", 1 }, { "thr", -18 }, { "ratio", 2 }, { "att", 20 }, { "rel", 150 }, { "m1g", -1.5f }, { "m1f", 350 }, { "lift", 45 }, { "makeup", 2 } } },
        { "Bass DI, tube warmth", { { "gpos", 10 }, { "tube", 2 }, { "tcol", 40 }, { "thr", -22 }, { "ratio", 4 }, { "att", 20 }, { "rel", 200 }, { "lg", 2 }, { "lf", 0 }, { "m1g", 1.5f }, { "m1f", 800 }, { "hpon", 1 }, { "hpf", 30 }, { "hps", 2 }, { "makeup", 2.5f } } },
        { "Drum Bus, smack", { { "tube", 4 }, { "tcol", 35 }, { "tvoice", 140 }, { "thr", -18 }, { "ratio", 4 }, { "att", 25 }, { "rel", 90 }, { "mix", 60 }, { "lg", 1.5f }, { "lf", 0 }, { "hg", 1.5f }, { "hf", 1 }, { "makeup", 1 } } },
        { "Limiter (catch peaks)", { { "tcol", 0 }, { "thr", -6 }, { "ratio", 20 }, { "att", 0.5f }, { "rel", 150 } } },
        { "Heavy Colour (12AX7 Aged)", { { "tube", 9 }, { "tcol", 100 }, { "gpos", 20 }, { "thr", -20 }, { "ratio", 3 }, { "att", 10 }, { "rel", 300 }, { "hpon", 1 }, { "hpf", 60 }, { "hps", 1 } } },
    };
}
}
