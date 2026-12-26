#pragma once

// The three benchmark set-ups of SPEC.md §9.1. The tests use them as well.

#include "Engine.h"

#include <vector>

namespace polysub::bench
{

struct Scenario
{
    EnginePatch patch = EnginePatch::init();
    std::vector<Event> notes;
};

inline void set(EnginePatch& p, int index, double value)
{
    p.positions[static_cast<size_t>(index)] = paramInfo(index).positionOf(value);
}

inline Scenario fullLoad(Style style)
{
    Scenario s;
    auto& p = s.patch;
    set(p, patchParam(pp::keyMode), 1);
    const auto st = static_cast<double>(style);
    for (int l = 0; l < numLayers; ++l)
    {
        const auto put = [&](int local, double value) { set(p, layerParam(l, local), value); };
        for (int o = 0; o < 3; ++o)
        {
            put(lp::osc(o, lp::OscStyle), st);
            put(lp::osc(o, lp::OscSaw), 1);
            put(lp::osc(o, lp::OscPulse), 1);
            put(lp::osc(o, lp::OscLevel), 1);
            put(lp::osc(o, lp::OscPwmSrc), 2);
            put(lp::osc(o, lp::OscPwmDepth), 0.5);
        }
        put(lp::osc(1, lp::OscFine), 7);
        put(lp::osc(2, lp::OscFine), -7);
        put(lp::oscSync, 1);
        put(lp::subLevel, 1);
        put(lp::noiseLevel, 1);
        put(lp::xmodSrc, 1);
        put(lp::xmodOscAmt, 0.3);
        put(lp::xmodToOsc1, 1);
        put(lp::xmodToFlt, 1);
        put(lp::hpfMode, 1);
        put(lp::hpfLink, 1);
        put(lp::fltStyle, st);
        put(lp::fltMode, ModeLP4);
        put(lp::fltReso, 0.5);
        put(lp::fltCutoff, 2000);
        for (int n = 0; n < numEnvs; ++n)
            put(lp::env(n, lp::EnvStyle), st);
        for (int n = 0; n < numLfos; ++n)
        {
            put(lp::lfo(n, lp::LfoStyle), st);
            put(lp::lfo(n, lp::LfoScope), 0);
        }
        // Twenty slots; every envelope and every LFO has two of them.
        static constexpr int targets[10] = { DstCutoff,    DstOsc1Pw,    DstOsc2Pw, DstPan,       DstResonance,
                                             DstOsc3Level, DstAmp,       DstHpf,    DstNoiseLevel, DstOsc3Pitch };
        for (int n = 0; n < numSlots; ++n)
        {
            put(lp::mx(n, lp::SlotSrc), SrcEnv1 + n % 10);
            put(lp::mx(n, lp::SlotDst), targets[(n + n / 10) % 10]);
            put(lp::mx(n, lp::SlotAmt), n % 2 == 0 ? 0.1 : -0.1);
            put(lp::mx(n, lp::SlotCurve), n % 4);
        }
        put(lp::voiceCount, 16);
        put(lp::ringOn, 1);
        put(lp::resOn, 1);
        put(lp::fx(0, lp::FxType), FxP6Ensemble);
        put(lp::fx(1, lp::FxType), FxJ6Chorus1);
        put(lp::dlyOn, 1);
    }
    for (int i = 0; i < 16; ++i)
        s.notes.push_back({ .kind = Event::Kind::NoteOn, .a = 36 + 3 * i, .b = 100 });
    return s;
}

inline Scenario eightVoices()
{
    Scenario s;
    set(s.patch, layerParam(0, lp::osc(1, lp::OscLevel)), 1);
    set(s.patch, layerParam(0, lp::osc(1, lp::OscFine)), 7);
    set(s.patch, layerParam(0, lp::fltReso), 0.3);
    set(s.patch, layerParam(0, lp::fx(0, lp::FxType)), FxJ6Chorus1);
    for (int i = 0; i < 8; ++i)
        s.notes.push_back({ .kind = Event::Kind::NoteOn, .a = 40 + 5 * i, .b = 100 });
    return s;
}

inline Scenario idle() { return {}; }

} // namespace polysub::bench
