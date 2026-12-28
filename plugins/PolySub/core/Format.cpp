#include "Format.h"

#include "Styles.h"

#include <algorithm>
#include <cctype>
#include <cstdio>

namespace polysub
{

namespace
{
std::string fixed(double v, int decimals)
{
    char text[64];
    std::snprintf(text, sizeof(text), "%.*f", decimals, v);
    std::string s = text;
    std::replace(s.begin(), s.end(), ',', '.'); // decimal comma of the C locale
    return s;
}

double curveValue(const ParamInfo& info, double position, const PositionSource& all)
{
    return info.b * curvePow(position, all.choice(info.curveParam));
}

bool isLfoDelay(int index) { return paramInfo(index).unit == Unit::StyleTime && localOf(index) >= lp::lfo(0, lp::LfoStyle); }

/** Kind of the time or rate behind a Position parameter. */
double positionValue(int index, double x, const PositionSource& all)
{
    const auto& info = paramInfo(index);
    const int style = all.choice(info.styleParam);
    const int local = localOf(index);
    if (local < lp::lfo(0, lp::LfoStyle))
        return (local - lp::env(0, lp::EnvStyle)) % lp::numEnvFields == lp::EnvAttack ? envAttackTime(style, x)
                                                                                      : envDecayTime(style, x);
    return info.unit == Unit::StyleRate ? lfoRateHz(style, x) : lfoDelaySeconds(style, x);
}

double positionFromValue(int index, double v, const PositionSource& all)
{
    const auto& info = paramInfo(index);
    const int style = all.choice(info.styleParam);
    const int local = localOf(index);
    if (local < lp::lfo(0, lp::LfoStyle))
        return (local - lp::env(0, lp::EnvStyle)) % lp::numEnvFields == lp::EnvAttack ? envAttackPosition(style, v)
                                                                                      : envDecayPosition(style, v);
    return info.unit == Unit::StyleRate ? lfoRatePosition(style, v) : lfoDelayPosition(style, v);
}

int effectType(int index, const PositionSource& all)
{
    const int local = localOf(index);
    const int k = local >= lp::fx(1, lp::FxType) ? 1 : 0;
    return all.choice(layerParam(layerOf(index), lp::fx(k, lp::FxType)));
}

/** The delay of an LFO with what its time means: the silence before the fade-in, or the way to full depth. */
std::string lfoDelayText(int style, double seconds)
{
    const auto text = timeText(seconds);
    if (text.find_first_of("123456789") == std::string::npos)
        return text;
    return text + (lfoDelayIsSilence(style) ? " silent" : " to full");
}

std::string percent(double fraction, bool isSigned)
{
    const auto text = number3(std::abs(100.0 * fraction)) + " %";
    return isSigned ? signedText(100.0 * fraction, text) : text;
}
} // namespace

std::string number3(double v)
{
    const double size = std::abs(v);
    int decimals = 2;
    if (size >= 99.95)
        decimals = 0;
    else if (size >= 9.995)
        decimals = 1;
    auto text = fixed(size, decimals);
    return v < 0 && text.find_first_not_of("0.") != std::string::npos ? minusSign + text : text;
}

std::string signedText(double v, const std::string& text)
{
    if (text.find_first_of("123456789") == std::string::npos)
        return text;
    return (v < 0 ? minusSign : "+") + text;
}

std::string timeText(double s)
{
    return s < 0.9995 ? number3(1000.0 * s) + " ms" : number3(s) + " s";
}

std::string frequencyText(double hz)
{
    return hz < 999.5 ? number3(hz) + " Hz" : number3(hz / 1000.0) + " kHz";
}

std::string centsText(double c)
{
    return std::abs(c) < 99.95 ? number3(c) + " cents" : number3(c / 100.0) + " st";
}

std::string noteText(int note)
{
    static const char* const names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int octave = note / 12 - 1;
    return names[note % 12] + (octave < 0 ? std::string(minusSign) + "1" : std::to_string(octave));
}

std::string slotAmountText(int destination, double amount, int curve)
{
    const double c = (amount < 0 ? -1.0 : 1.0) * curvePow(std::abs(amount), curve);
    const bool isEnvTime = destination >= DstEnv1Delay && destination < DstLfo1Rate && (destination - DstEnv1Delay) % 5 < 4;
    const bool isRate = destination >= DstLfo1Rate && (destination - DstLfo1Rate) % 2 == 0;
    if (destination >= DstPitch && destination <= DstOsc3Pitch)
        return signedText(c, number3(std::abs(60.0 * c)) + " st");
    if (destination == DstHpf || destination == DstCutoff)
        return signedText(c, number3(std::abs(5.0 * c)) + " oct");
    if (isEnvTime || isRate)
        return "\xc3\x97" + number3(std::exp2(4.0 * c));
    if (destination == DstAmp)
        return "\xc3\x97" + number3(std::clamp(1.0 + c, 0.0, 2.0));
    return percent(c, true);
}

std::string depthText(int index, double x, const PositionSource& all, double factor)
{
    const auto& info = paramInfo(index);
    const double d = factor * curveValue(info, x, all);
    return info.unit == Unit::Cents ? centsText(d)
                                    : (info.unit == Unit::Octaves ? number3(d) + " oct" : percent(d, false));
}

std::string valueText(int index, double x, const PositionSource& all)
{
    const auto& info = paramInfo(index);
    const double v = info.valueAt(x);
    if (info.law == Law::Choice)
        return (*info.names)[static_cast<size_t>(info.indexAt(x))];
    if (info.law == Law::Switch)
        return v != 0 ? "On" : "Off";
    if (info.law == Law::Depth)
        return depthText(index, x, all);
    const bool bipolar = info.law == Law::Bip;
    switch (info.unit)
    {
        case Unit::Percent: return percent(v, false);
        case Unit::PercentPlain: return number3(v) + " %";
        case Unit::Hertz: return frequencyText(v);
        case Unit::Seconds: return timeText(v);
        case Unit::Milliseconds: return timeText(v / 1000.0);
        case Unit::Cents: return bipolar ? signedText(v, number3(std::abs(v)) + " cents") : number3(v) + " cents";
        case Unit::Semitones:
            if (info.law == Law::Int)
            {
                const auto text = std::to_string(std::abs(static_cast<int>(v))) + " st";
                return info.a < 0 ? signedText(v, text) : text;
            }
            return signedText(v, number3(std::abs(v)) + " st");
        case Unit::Octaves: return bipolar ? signedText(v, number3(std::abs(v)) + " oct") : number3(v) + " oct";
        case Unit::Decibels: return signedText(v, number3(std::abs(v)) + " dB");
        case Unit::Bpm: return number3(v) + " BPM";
        case Unit::StepsPerSecond: return number3(v) + " steps/s";
        case Unit::NoteName: return noteText(static_cast<int>(v));
        case Unit::Volt: return percent(v, true);
        case Unit::StyleTime:
        {
            const double s = positionValue(index, x, all);
            return isLfoDelay(index) ? lfoDelayText(all.choice(info.styleParam), s) : timeText(s);
        }
        case Unit::StyleRate: return frequencyText(positionValue(index, x, all));
        case Unit::FxSpeed:
        {
            const int type = effectType(index, all);
            return type == FxOff ? percent(v, false) : frequencyText(fxRateHz(type, v));
        }
        case Unit::StartLevel: return v > 0 ? std::string(minusSign) + percent(v, false) : percent(v, false);
        case Unit::SlotAmount:
        {
            const int slot = index - (localOf(index) - lp::mx(0, lp::SlotSrc)) % 4;
            const int destination = all.choice(slot + lp::SlotDst);
            return destination == DstNone ? percent(v, true) : slotAmountText(destination, v, all.choice(slot + lp::SlotCurve));
        }
        case Unit::None: break;
    }
    return info.law == Law::Int ? std::to_string(static_cast<int>(v)) : number3(v);
}

namespace
{
struct Typed
{
    double number = 0;
    std::string unit; ///< lower case, without spaces
};

std::optional<Typed> read(std::string_view text)
{
    std::string s(text);
    for (const char* sign : { minusSign, "\xe2\x80\x93" })
        for (size_t at; (at = s.find(sign)) != std::string::npos;)
            s.replace(at, 3, "-");
    std::string plain;
    for (const char c : s)
        if (std::isspace(static_cast<unsigned char>(c)) == 0)
            plain += c == ',' ? '.' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (plain.starts_with("\xc3\x97")) // multiplication sign
        plain.erase(0, 2);
    size_t end = plain.starts_with("+") || plain.starts_with("-") ? 1 : 0;
    bool digits = false;
    int dots = 0;
    double value = 0, place = 1;
    for (; end < plain.size(); ++end)
    {
        const char c = plain[end];
        if (c == '.' && dots == 0)
            ++dots;
        else if (c >= '0' && c <= '9')
        {
            digits = true;
            if (dots > 0)
                value += (c - '0') * (place *= 0.1);
            else
                value = 10 * value + (c - '0');
        }
        else
            break;
    }
    if (!digits)
        return {};
    return Typed { plain.starts_with("-") ? -value : value, plain.substr(end) };
}

bool isOneOf(const std::string& unit, std::initializer_list<const char*> names)
{
    return std::any_of(names.begin(), names.end(), [&](const char* n) { return unit == n; });
}

std::optional<double> seconds(const Typed& t, bool showsMs)
{
    if (t.unit == "ms" || (t.unit.empty() && showsMs))
        return t.number / 1000.0;
    if (t.unit.empty() || isOneOf(t.unit, { "s", "sec" }))
        return t.number;
    return {};
}
/** Without the words of lfoDelayText. */
Typed withoutMeaning(Typed t)
{
    for (const std::string_view words : { "silent", "tofull" })
        if (t.unit.ends_with(words))
            t.unit.erase(t.unit.size() - words.size());
    return t;
}
std::optional<double> hertz(const Typed& t, bool showsKilo)
{
    if (isOneOf(t.unit, { "khz", "k" }) || (t.unit.empty() && showsKilo))
        return t.number * 1000.0;
    if (t.unit.empty() || t.unit == "hz")
        return t.number;
    return {};
}
std::optional<double> centsOf(const Typed& t, bool showsSemitones)
{
    if (isOneOf(t.unit, { "st", "semitone", "semitones" }) || (t.unit.empty() && showsSemitones))
        return t.number * 100.0;
    if (t.unit.empty() || isOneOf(t.unit, { "cents", "cent", "ct", "c" }))
        return t.number;
    return {};
}
std::optional<double> fraction(const Typed& t)
{
    if (t.unit.empty() || t.unit == "%")
        return t.number / 100.0;
    return {};
}
std::optional<double> plainNumber(const Typed& t, std::initializer_list<const char*> units)
{
    if (t.unit.empty() || isOneOf(t.unit, units))
        return t.number;
    return {};
}

std::string lower(std::string_view text)
{
    std::string s;
    for (const char c : text)
        if (std::isspace(static_cast<unsigned char>(c)) == 0)
            s += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::optional<double> parseNote(std::string_view text)
{
    const auto s = lower(text);
    static constexpr int semitones[7] = { 9, 11, 0, 2, 4, 5, 7 }; // a to g
    if (s.empty() || s[0] < 'a' || s[0] > 'g')
        return {};
    int note = semitones[s[0] - 'a'];
    size_t at = 1;
    if (at < s.size() && (s[at] == '#' || s[at] == 'b'))
        note += s[at++] == '#' ? 1 : -1;
    const auto octave = read(std::string_view(s).substr(at));
    if (!octave || !octave->unit.empty())
        return {};
    return note + 12.0 * (octave->number + 1.0);
}
} // namespace

std::optional<double> parseValue(int index, std::string_view text, const PositionSource& all)
{
    const auto& info = paramInfo(index);
    if (info.law == Law::Choice)
    {
        const auto wanted = lower(text);
        for (size_t i = 0; i < info.labels->size(); ++i)
            if (lower((*info.names)[i]) == wanted || lower((*info.labels)[i]) == wanted)
                return info.positionOfIndex(static_cast<int>(i));
        return {};
    }
    if (info.law == Law::Switch)
    {
        const auto wanted = lower(text);
        if (isOneOf(wanted, { "on", "1", "true", "yes" }))
            return 1.0;
        if (isOneOf(wanted, { "off", "0", "false", "no" }))
            return 0.0;
        return {};
    }
    if (info.unit == Unit::NoteName)
        if (const auto note = parseNote(text))
            return info.positionOf(*note);

    const auto typed = read(text);
    if (!typed)
        return {};
    const auto shown = valueText(index, all.position(index), all);
    const auto shows = [&shown](const char* unit) { return shown.ends_with(unit); };

    std::optional<double> v;
    if (info.law == Law::Depth)
    {
        if (info.unit == Unit::Cents)
            v = centsOf(*typed, shows(" st"));
        else if (info.unit == Unit::Octaves)
            v = plainNumber(*typed, { "oct", "octave", "octaves" });
        else
            v = fraction(*typed);
        if (!v)
            return {};
        return std::pow(std::clamp(*v / info.b, 0.0, 1.0), 1.0 / curveExponent[all.choice(info.curveParam)]);
    }
    switch (info.unit)
    {
        case Unit::Percent:
        case Unit::Volt: v = fraction(*typed); break;
        case Unit::StartLevel:
            v = fraction(*typed);
            if (v)
                v = std::abs(*v);
            break;
        case Unit::PercentPlain: v = plainNumber(*typed, { "%" }); break;
        case Unit::Hertz: v = hertz(*typed, shows("kHz")); break;
        case Unit::Seconds: v = seconds(*typed, shows(" ms")); break;
        case Unit::Milliseconds:
            v = seconds(*typed, shows(" ms"));
            if (v)
                v = *v * 1000.0;
            break;
        case Unit::Cents: v = centsOf(*typed, false); break;
        case Unit::Semitones: v = plainNumber(*typed, { "st", "semitone", "semitones" }); break;
        case Unit::Octaves: v = plainNumber(*typed, { "oct", "octave", "octaves" }); break;
        case Unit::Decibels: v = plainNumber(*typed, { "db" }); break;
        case Unit::Bpm: v = plainNumber(*typed, { "bpm" }); break;
        case Unit::StepsPerSecond: v = plainNumber(*typed, { "steps/s", "hz" }); break;
        case Unit::StyleTime:
            if (const auto s = seconds(isLfoDelay(index) ? withoutMeaning(*typed) : *typed, shown.find(" ms") != std::string::npos))
                return positionFromValue(index, *s, all);
            return {};
        case Unit::StyleRate:
            if (const auto hz = hertz(*typed, shows("kHz")))
                return positionFromValue(index, *hz, all);
            return {};
        case Unit::FxSpeed:
            if (const int type = effectType(index, all); type != FxOff)
            {
                if (const auto hz = hertz(*typed, false))
                    return fxRatePosition(type, *hz);
                return {};
            }
            v = fraction(*typed);
            break;
        case Unit::SlotAmount:
        {
            const int slot = index - (localOf(index) - lp::mx(0, lp::SlotSrc)) % 4;
            const int destination = all.choice(slot + lp::SlotDst);
            const double p = curveExponent[all.choice(slot + lp::SlotCurve)];
            double c = 0;
            if (destination >= DstPitch && destination <= DstOsc3Pitch && typed->unit != "%")
                c = typed->number / 60.0;
            else if ((destination == DstHpf || destination == DstCutoff) && typed->unit != "%")
                c = typed->number / 5.0;
            else if (shown.starts_with("\xc3\x97") && typed->unit != "%")
                c = destination == DstAmp ? typed->number - 1.0
                                          : (typed->number > 0 ? std::log2(typed->number) / 4.0 : -1.0);
            else
                c = typed->number / 100.0;
            c = std::clamp(c, -1.0, 1.0);
            v = (c < 0 ? -1.0 : 1.0) * std::pow(std::abs(c), 1.0 / p);
            break;
        }
        case Unit::NoteName:
        case Unit::None: v = plainNumber(*typed, {}); break;
    }
    if (!v)
        return {};
    return info.positionOf(*v);
}

} // namespace polysub
