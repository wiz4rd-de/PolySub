#include "Upgrade.h"

#include "Styles.h"

#include <algorithm>

namespace polysub
{

namespace
{
double expLaw(double a, double b, double x) { return a * std::pow(b / a, x); }

enum class Law1 : std::uint8_t
{
    Attack,
    Decay, ///< also the release
    LfoRate,
    FxSpeed
};

/** Ranges a*(b/a)^x of version 1 that were changed later. */
struct OldRange
{
    Law1 law;
    int choice; ///< style or effect type
    double a, b;
};
constexpr int M12 = static_cast<int>(Style::M12), OB = static_cast<int>(Style::OB), CS = static_cast<int>(Style::CS),
              PS = static_cast<int>(Style::PS);
constexpr OldRange oldRanges[] = {
    { Law1::Attack, M12, 0.001, 20 },
    { Law1::Decay, M12, 0.001, 20 },
    { Law1::Attack, OB, 0.001, 10 },
    { Law1::Decay, OB, 0.002, 15 },
    { Law1::LfoRate, M12, 0.05, 40 },
    { Law1::LfoRate, CS, 0.7, 60 },
    { Law1::LfoRate, PS, 0.1, 100 },
    { Law1::FxSpeed, FxP6Ensemble, 0.3, 1.2 },
};

/** The same for parameters with a range of their own. Preset files hold their value and need no
    conversion, the plugin state holds the position. */
struct OldParam
{
    const char* id; ///< without the scope
    double a, b;
};
constexpr OldParam oldParams[] = {
    { "ring.speed", 0.5, 3000 },
    { "arp.rate", 1, 50 },
};

double valueNow(Law1 law, int choice, double x)
{
    switch (law)
    {
        case Law1::Attack: return envAttackTime(choice, x);
        case Law1::Decay: return envDecayTime(choice, x);
        case Law1::LfoRate: return lfoRateHz(choice, x);
        case Law1::FxSpeed: return fxRateHz(choice, x);
    }
    return 0;
}
double positionNow(Law1 law, int choice, double value)
{
    switch (law)
    {
        case Law1::Attack: return envAttackPosition(choice, value);
        case Law1::Decay: return envDecayPosition(choice, value);
        case Law1::LfoRate: return lfoRatePosition(choice, value);
        case Law1::FxSpeed: return fxRatePosition(choice, value);
    }
    return 0;
}
bool isSame(double a, double b) { return std::abs(a - b) <= 1.0e-9 * std::abs(a); }
} // namespace

int lawParam(int index)
{
    const auto& info = paramInfo(index);
    return info.unit == Unit::FxSpeed ? index - (lp::FxSpeed - lp::FxType) : info.styleParam;
}

double positionFromVersion1(int index, double x, int lawChoice)
{
    x = std::clamp(x, 0.0, 1.0);
    const auto& info = paramInfo(index);
    if (info.law == Law::Exp)
    {
        const auto id = std::string_view(info.id).substr(2);
        for (const auto& old : oldParams)
            if (id == old.id && !(isSame(info.a, old.a) && isSame(info.b, old.b)))
                return info.positionOf(expLaw(old.a, old.b, x));
        return x;
    }

    Law1 law {};
    if (info.unit == Unit::FxSpeed)
        law = Law1::FxSpeed;
    else if (info.unit == Unit::StyleRate)
        law = Law1::LfoRate;
    else if (info.unit == Unit::StyleTime && info.panel == "Envelopes")
        law = info.id.ends_with(".attack") ? Law1::Attack : Law1::Decay;
    else
        return x;
    for (const auto& old : oldRanges)
        if (old.law == law && old.choice == lawChoice)
        {
            const double value = expLaw(old.a, old.b, x);
            return isSame(value, valueNow(law, lawChoice, x)) ? x : positionNow(law, lawChoice, value);
        }
    return x;
}

void upgradePulseWidths(const PositionSource& all, const std::function<void(int, double)>& set)
{
    for (int l = 0; l < numLayers; ++l)
    {
        const auto at = [l](int local) { return layerParam(l, local); };
        const auto isLevelModulated = [&](int lfo)
        {
            for (int n = 0; n < numSlots; ++n)
                if (all.choice(at(lp::mx(n, lp::SlotDst))) == DstLfo1Rate + 2 * lfo + 1
                    && all.choice(at(lp::mx(n, lp::SlotSrc))) != SrcNone && all.value(at(lp::mx(n, lp::SlotAmt))) != 0)
                    return true;
            return false;
        };
        for (int o = 0; o < 3; ++o)
        {
            const int source = all.choice(at(lp::osc(o, lp::OscPwmSrc)));
            if ((source != 1 && source != 2) || !oscStyle(all.choice(at(lp::osc(o, lp::OscStyle)))).lfoWidens)
                continue;
            const int lfo = source - 1;
            const double width = all.value(at(lp::osc(o, lp::OscPw))), depth = all.value(at(lp::osc(o, lp::OscPwmDepth)));
            const double peak = lfoPeak(all.choice(at(lp::lfo(lfo, lp::LfoStyle))), all.choice(at(lp::lfo(lfo, lp::LfoWave))));
            // A waveform that only pushes upwards started at the set width already.
            const double below = peak > 0 ? 0.0 : depth * all.value(at(lp::lfo(lfo, lp::LfoAmp)));
            const double sweep = depth * (peak > 0 ? peak : 2.0);
            if (depth == 0 || width < below || sweep > 1 || isLevelModulated(lfo))
                continue;
            set(at(lp::osc(o, lp::OscPw)), paramInfo(at(lp::osc(o, lp::OscPw))).positionOf(width - below));
            set(at(lp::osc(o, lp::OscPwmDepth)), paramInfo(at(lp::osc(o, lp::OscPwmDepth))).positionOf(sweep));
        }
    }
}

} // namespace polysub
