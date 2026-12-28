#include "SoundView.h"

#include "Overlays.h"
#include "Patch.h"
#include "Styles.h"

using namespace polysub;

namespace
{
juce::String curvePrefix(bool isLfo) { return isLfo ? "LFO curve: " : "Curve: "; }

// ================================================================================================
// Oscillators
// ================================================================================================

class OscillatorColumn final : public Group
{
public:
    OscillatorColumn(Ui& u, int number) : Group(u, false), n(number)
    {
        const auto osc = [this](lp::OscField f) { return lp::osc(n, f); };
        const auto name = "Osc " + juce::String(n + 1);
        heading(name, { 9, 10, 60, 28 });
        keep(std::make_unique<CharacterSelector>(ui, osc(lp::OscStyle), name), { 103, 10, 60, 28 });
        picture = &keep(std::make_unique<OscillatorView>(ui, n), { 9, 45, 154, 78 });
        const auto route = [&](lp::OscField f, const juce::String& text, int column, int row)
        { switches.push_back(&toggle(osc(f), text, { 9 + 52 * column, 53 + 32 * row, 50, 26 })); };
        route(lp::OscLfoSw, "LFO", 0, 0);
        route(lp::OscEnvSw, "Env", 1, 0);
        route(lp::OscBendSw, "Bend", 2, 0);
        if (n > 0)
        {
            route(lp::OscKbd, "Keys", 0, 1);
            route(lp::OscLow, "Low", 1, 1);
        }
        constexpr struct
        {
            lp::OscField field;
            const char* label;
            Wave icon;
        } waves[] = { { lp::OscSaw, "Sawtooth", Wave::SawUp }, { lp::OscPulse, "Pulse", Wave::Pulse }, { lp::OscTri, "Triangle", Wave::Triangle }, { lp::OscSine, "Sine", Wave::Sine } };
        int x = 9;
        for (const auto& w : waves)
        {
            keep(std::make_unique<WaveToggle>(ui, osc(w.field), w.label, waveIcon(w.icon)), { x, 130, 34, 26 });
            x += 40;
        }
        caption("Range", { 9, 164, 50, 15 }, false, juce::Justification::centred);
        selector(osc(lp::OscFeet), "Range", { 9, 187, 50, 26 });
        knob(osc(lp::OscSemi), "Semi", 60, 163);
        knob(osc(lp::OscFine), "Fine", 112, 163);
        const auto pulseIsOn = [this] { return isOn(lp::osc(n, lp::OscPulse)); };
        knob(osc(lp::OscPw), "Width", 8, 240).isEffective = pulseIsOn;
        knob(osc(lp::OscPwmDepth), "PWM", 60, 240).isEffective = [this, pulseIsOn] { return pulseIsOn() && isOn(lp::osc(n, lp::OscPwmSrc)); };
        knob(osc(lp::OscLevel), "Level", 112, 240);
        selector(osc(lp::OscPwmSrc), "PWM from", { 9, 317, 154, 26 }, 62).isEffective = pulseIsOn;
    }
    void paint(juce::Graphics& g) override
    {
        g.setColour(ui.theme.line);
        g.fillRect(getWidth() - 1, 10, 1, getHeight() - 20);
    }
    void showRouting(bool isShown)
    {
        picture->setVisible(!isShown);
        for (auto* s : switches)
            s->setVisible(isShown);
    }

private:
    int n;
    OscillatorView* picture;
    std::vector<Toggle*> switches;
};

class OscillatorPanel final : public Group
{
public:
    explicit OscillatorPanel(Ui& u) : Group(u)
    {
        for (int n = 0; n < 3; ++n)
            columns[static_cast<size_t>(n)] = &keep(std::make_unique<OscillatorColumn>(ui, n), { 172 * n, 0, 172, 348 });
        constexpr int x = 526;
        routing = &button("Routing", { x + 60, 10, 68, 26 },
                          [this]
                          {
                              ui.session.display.routing = !ui.session.display.routing;
                              ui.session.touch();
                          });
        routing->setTooltip("Which modulation each oscillator follows");
        toggle(added(lp::oscConstantSum), "Constant sum", { x, 40, 128, 26 });
        toggle(lp::oscSync, "Sync 2 to 1", { x, 71, 128, 26 });
        selector(lp::subOct, "Sub octave", { x, 130, 62, 26 });
        selector(lp::noiseColor, "Noise colour", { x + 66, 130, 62, 26 });
        knob(lp::subLevel, "Sub", x + 5, 163);
        knob(lp::noiseLevel, "Noise", x + 71, 163);
        knob(lp::oscLfoDepth, "LFO pitch", x + 5, 240);
        knob(lp::oscEnvDepth, "Env pitch", x + 71, 240);
        keep(std::make_unique<CurveButton>(ui, lp::oscLfoCurve, lp::oscLfoDepth, curvePrefix(false)), { x, 317, 128, 24 });
    }
    void refresh() override
    {
        for (auto* c : columns)
            c->showRouting(ui.session.display.routing);
        routing->setLit(ui.session.display.routing);
        Group::refresh();
    }

private:
    std::array<OscillatorColumn*, 3> columns {};
    ActionButton* routing;
};

// ================================================================================================
// Filter, amplifier
// ================================================================================================

/** The high-pass in front of the main filter, a filter of its own with every style (R-E8), and the four steps of the
    Juno behind the sum of the voices (R-E18). */
class HighPassBlock final : public Group
{
public:
    explicit HighPassBlock(Ui& u) : Group(u, false)
    {
        heading("High-pass", { 10, 4, 120, 20 });
        knob(lp::hpfCutoff, "Cutoff", 4, 25);
        knob(lp::hpfReso, "Resonance", 62, 25).isEffective = [this] { return isOn(lp::hpfMode); };
        multiSwitch(lp::hpfMode, "High-pass slope", { 126, 8, 124, 26 });
        toggle(lp::hpfLink, "Moves with filter", { 126, 38, 124, 26 });
        caption("Juno", { 126, 68, 34, 26 });
        multiSwitch(added(lp::hpfJ6Step), "Juno high-pass, all voices together", { 160, 68, 90, 26 });
    }
    void paint(juce::Graphics& g) override { ui.look->block(g, getLocalBounds().toFloat()); }
};

class FilterPanel final : public Group
{
public:
    explicit FilterPanel(Ui& u) : Group(u)
    {
        heading("Filter", { 10, 10, 44, 28 });
        keep(std::make_unique<CharacterSelector>(ui, lp::fltStyle, "Filter"), { 58, 10, 62, 28 });
        keep(std::make_unique<FilterModeSelector>(ui, lp::fltMode, "Filter mode"), { 158, 11, 240, 26 }).setTooltip("Filter mode");
        keep(std::make_unique<FilterView>(ui), { 10, 45, 388, 110 });
        const std::pair<int, const char*> knobs[] = { { lp::fltCutoff, "Cutoff" }, { lp::fltReso, "Resonance" }, { lp::fltEnvAmt, "Envelope" },
                                                      { lp::fltLfoDepth, "LFO 1" }, { lp::fltKeyTrack, "Keys" }, { lp::fltVelAmt, "Velocity" } };
        int x = 10;
        for (const auto& [parameter, label] : knobs)
        {
            knob(parameter, label, x, 161);
            x += 67;
        }
        keep(std::make_unique<HighPassBlock>(ui), { 10, 238, 258, 102 });
        caption("Envelope from", { 278, 246, 120, 16 });
        multiSwitch(lp::fltEnvSrc, "Filter envelope", { 278, 266, 120, 28 });
        keep(std::make_unique<CurveButton>(ui, lp::fltLfoCurve, lp::fltLfoDepth, curvePrefix(true)), { 278, 301, 120, 24 });
    }
};

class AmpPanel final : public Group
{
public:
    explicit AmpPanel(Ui& u) : Group(u)
    {
        heading("Amp", { 10, 10, 60, 26 });
        caption("Amplifier follows", { 10, 38, 140, 14 });
        multiSwitch(lp::ampEnvMode, "Amplifier follows", { 10, 54, 140, 28 });
        const std::pair<int, const char*> knobs[] = { { lp::ampLevel, "Level" }, { lp::ampVelAmt, "Velocity" }, { lp::ampPan, "Pan" },
                                                      { lp::ampSpread, "Spread" }, { lp::ampLfoDepth, "LFO 1" }, { lp::ampSine, "Sine" } };
        for (int i = 0; i < 6; ++i)
            knob(knobs[i].first, knobs[i].second, i % 2 == 0 ? 19 : 89, 88 + 74 * (i / 2));
        keep(std::make_unique<CurveButton>(ui, lp::ampLfoCurve, lp::ampLfoDepth, curvePrefix(true)), { 10, 314, 140, 24 });
    }
};

// ================================================================================================
// Envelopes, LFOs
// ================================================================================================

/** Title, use, character and info line of an envelope or LFO box. */
class StageBox : public Group
{
public:
    void refresh() override
    {
        const auto text = useText();
        use->setText(text);
        const auto font = ui.theme.font(Weight::Regular, ui.theme.valueSize);
        const int width = static_cast<int>(juce::GlyphArrangement::getStringWidth(font, text)) + 10;
        use->setSize(width, 28);
        info->setText(infoText());
        Group::refresh();
    }

protected:
    StageBox(Ui& u, const juce::String& title, const juce::String& stage, int styleParameter) : Group(u)
    {
        heading(title, { 16, 6, 78, 28 });
        keep(std::make_unique<CharacterSelector>(ui, styleParameter, stage), { 96, 6, 62, 28 });
        use = &keep(std::make_unique<Caption>(ui, juce::String(), Weight::Regular, ui.theme.valueSize, false), { 168, 6, 160, 28 });
        info = &keep(std::make_unique<Caption>(ui, juce::String(), Weight::Regular, ui.theme.noteSize, true, juce::Justification::centredRight), { 360, 6, 244, 28 });
    }
    virtual juce::String useText() const = 0;
    virtual juce::String infoText() const = 0;

private:
    Caption *use, *info;
};

class EnvelopeBox final : public StageBox
{
public:
    EnvelopeBox(Ui& u, int number)
        : StageBox(u, "Envelope " + juce::String(number + 1), "Env " + juce::String(number + 1), lp::env(number, lp::EnvStyle)), n(number)
    {
        const auto env = [this](lp::EnvField f) { return lp::env(n, f); };
        keep(std::make_unique<EnvelopeView>(ui, n), { 16, 38, 588, 112 });
        const std::pair<lp::EnvField, const char*> knobs[] = { { lp::EnvDelay, "Delay" }, { lp::EnvAttack, "Attack" }, { lp::EnvDecay, "Decay" },
                                                               { lp::EnvSustain, "Sustain" }, { lp::EnvRelease, "Release" }, { lp::EnvAmp, "Peak" },
                                                               { lp::EnvInit, "Start" }, { lp::EnvKeyFollow, "Key follow" } };
        int x = 16;
        for (const auto& [field, label] : knobs)
        {
            knob(env(field), label, x, 155);
            x += 54;
        }
        selector(env(lp::EnvMode), "Mode", { 452, 160, 78, 26 });
        toggle(env(lp::EnvReset), "From zero", { 534, 160, 70, 26 });
        selector(env(lp::EnvTrig), "Trigger", { 452, 192, 78, 26 });
        toggle(env(lp::EnvGated), "Held only", { 534, 192, 70, 26 }).isEffective = [this] { return choice(lp::env(n, lp::EnvTrig)) > 1; };
    }

protected:
    juce::String useText() const override
    {
        const bool isFilter = choice(lp::fltEnvSrc) == n && n < 2, isAmp = n == 1 && choice(lp::ampEnvMode) == 0;
        return isFilter && isAmp ? "Filter and amp" : (isFilter ? "Filter" : (isAmp ? "Amp" : "Free source"));
    }
    juce::String infoText() const override
    {
        const int style = choice(lp::env(n, lp::EnvStyle));
        return "Attack up to " + toJuce(timeText(envAttackTime(style, 1))) + ", decay and release up to " + toJuce(timeText(envDecayTime(style, 1)));
    }

private:
    int n;
};

class LfoBox final : public StageBox
{
public:
    LfoBox(Ui& u, int number) : StageBox(u, "LFO " + juce::String(number + 1), "LFO " + juce::String(number + 1), lp::lfo(number, lp::LfoStyle)), n(number)
    {
        const auto lfo = [this](lp::LfoField f) { return lp::lfo(n, f); };
        keep(std::make_unique<LfoView>(ui, n), { 16, 44, 250, 112 });
        std::vector<juce::Path> icons;
        for (const auto w : { Wave::Triangle, Wave::Sine, Wave::SawUp, Wave::SawDown, Wave::Square, Wave::Random, Wave::Noise, Wave::Sample })
            icons.push_back(waveIcon(w));
        multiSwitch(lfo(lp::LfoWave), "Waveform", { 282, 44, 322, 26 }).setIcons(std::move(icons));
        const auto isSynced = [this] { return isOn(lp::lfo(n, lp::LfoSync)); };
        wideKnob(lfo(lp::LfoRate), "Rate", 282, 80).isEffective = [isSynced] { return !isSynced(); };
        wideKnob(lfo(lp::LfoDelay), "Delay", 365, 80);
        wideKnob(lfo(lp::LfoAmp), "Level", 448, 80);
        wideKnob(lfo(lp::LfoPhase), "Start phase", 531, 80).isEffective = [this] { return isOn(lp::lfo(n, lp::LfoRetrig)); };
        toggle(lfo(lp::LfoSync), "Sync to tempo", { 16, 180, 88, 26 });
        selector(lfo(lp::LfoDiv), "Note value", { 108, 180, 66, 26 }).isEffective = isSynced;
        selector(lfo(lp::LfoRetrig), "Retrigger", { 184, 180, 114, 26 }, 50);
        selector(lfo(lp::LfoScope), "Scope", { 306, 180, 96, 26 }, 34);
        toggle(lfo(lp::LfoLag), "Smooth", { 408, 180, 56, 26 });
        selector(lfo(lp::LfoSampleSrc), "Sample", { 472, 180, 132, 26 }, 42).isEffective = [this] { return choice(lp::lfo(n, lp::LfoWave)) == 7; };
    }

protected:
    juce::String useText() const override { return n == 0 ? "Wired to pitch, cutoff and level" : "Free source"; }
    juce::String infoText() const override
    {
        const int style = choice(lp::lfo(n, lp::LfoStyle));
        return toJuce(frequencyText(lfoRateHz(style, 0))) + " to " + toJuce(frequencyText(lfoRateHz(style, 1)));
    }

private:
    int n;
};

// ================================================================================================
// Effects
// ================================================================================================

using KnobList = std::initializer_list<std::pair<int, const char*>>;

/** A box with a switch at the top and up to six knobs. */
class SwitchedBox final : public Group
{
public:
    SwitchedBox(Ui& u, int onSwitch, const juce::String& title, KnobList knobs) : Group(u)
    {
        toggle(onSwitch, title, { 10, 10, 110, 26 });
        int i = 0;
        for (const auto& [parameter, label] : knobs)
        {
            knob(parameter, label, 12 + 58 * (i % 3), 50 + 84 * (i / 3)).isEffective = [this, onSwitch] { return isOn(onSwitch); };
            ++i;
        }
    }
};

class EffectBox final : public Group
{
public:
    EffectBox(Ui& u, int number) : Group(u), k(number)
    {
        const auto fx = [this](lp::FxField f) { return lp::fx(k, f); };
        heading("Effect " + juce::String(k + 1), { 10, 10, 100, 26 });
        selector(fx(lp::FxType), "Type", { 10, 40, 176, 26 });
        text = &keep(std::make_unique<Caption>(ui, juce::String(), Weight::Regular, ui.theme.valueSize), { 10, 69, 176, 20 });
        // Switches that belong to some of the types, one row each
        const auto option = [this](int row, int parameter, const juce::String& label, const juce::String& name) -> MultiSwitch&
        {
            const int y = 93 + 30 * row;
            caption(label, { 10, y, 54, 26 });
            return multiSwitch(parameter, name, { 66, y, 120, 26 });
        };
        option(0, added(lp::fxJ6Motion(k)), "I+II sides", "Chorus I+II motion").isEffective = [this] { return choice(lp::fx(k, lp::FxType)) == FxJ6Chorus12; };
        option(1, added(lp::fxP6Output(k)), "P6 output", "Polysix effect output").isEffective = [this]
        {
            const int type = choice(lp::fx(k, lp::FxType));
            return type == FxP6Chorus || type == FxP6Phase || type == FxP6Ensemble;
        };
        int x = 12;
        for (const auto& [field, label] : { std::pair { lp::FxSpeed, "Speed" }, { lp::FxDepth, "Depth" }, { lp::FxMix, "Mix" } })
        {
            knob(fx(field), label, x, 154).isEffective = [this] { return isOn(lp::fx(k, lp::FxType)); };
            x += 60;
        }
    }
    void refresh() override
    {
        constexpr const char* sentences[] = { "Nothing in this slot", "Juno chorus, slow", "Juno chorus, faster", "Both buttons: a quick shimmer", "Polysix chorus",
                                              "Polysix phaser", "Polysix ensemble, three voices", "CS-80 chorus", "CS-80 tremolo, left and right" };
        text->setText(sentences[choice(lp::fx(k, lp::FxType))]);
        Group::refresh();
    }

private:
    int k;
    Caption* text;
};

class DelayBox final : public Group
{
public:
    explicit DelayBox(Ui& u) : Group(u)
    {
        const auto isActive = [this] { return isOn(lp::dlyOn); };
        const auto isSynced = [this] { return isOn(lp::dlySync); };
        toggle(lp::dlyOn, "Delay", { 16, 10, 80, 26 });
        multiSwitch(lp::dlySync, "Delay time", { 110, 9, 140, 28 }, { "Free", "Synced" }).isEffective = isActive;
        time = &keep(std::make_unique<Caption>(ui, juce::String(), Weight::Medium, ui.theme.valueSize, false, juce::Justification::centredRight), { 262, 10, 162, 26 });
        keep(std::make_unique<DelayView>(ui), { 16, 46, 408, 60 });
        caption("Note, when synced", { 16, 114, 96, 28 });
        const auto isUsed = [isActive, isSynced] { return isActive() && isSynced(); };
        multiSwitch(lp::dlyNote, "Note value", { 116, 114, 122, 28 }).isEffective = isUsed;
        multiSwitch(lp::dlyFeel, "Note feel", { 244, 114, 180, 28 }).isEffective = isUsed;
        knob(lp::dlyTime, "Time", 34, 152).isEffective = [isActive, isSynced] { return isActive() && !isSynced(); };
        knob(lp::dlyFeedback, "Feedback", 140, 152).isEffective = isActive;
        knob(lp::dlyDecay, "Decay", 246, 152).isEffective = isActive;
        knob(lp::dlyMix, "Mix", 352, 152).isEffective = isActive;
    }
    void refresh() override
    {
        auto& s = ui.session;
        const bool isSynced = isOn(lp::dlySync);
        const double tempo = currentTempo(ui);
        const double seconds = delaySeconds(isSynced, s.value(ui.at(lp::dlyTime)), choice(lp::dlyNote), choice(lp::dlyFeel), tempo);
        auto text = toJuce(number3(1000 * seconds)) + " ms";
        if (seconds >= 1)
            text = juce::String(juce::roundToInt(1000 * seconds)) + " ms";
        time->setText(isSynced ? text + " at " + toJuce(number3(tempo)) + " BPM" : text);
        Group::refresh();
    }

private:
    Caption* time;
};

class EffectsTab final : public Group
{
public:
    explicit EffectsTab(Ui& u) : Group(u, false)
    {
        keep(std::make_unique<SwitchedBox>(ui, lp::ringOn, "Ring modulator",
                                           KnobList { { lp::ringSpeed, "Speed" }, { lp::ringDepth, "Depth" }, { lp::ringEnvDepth, "Envelope" }, { lp::ringAttack, "Attack" }, { lp::ringDecay, "Decay" } }),
             { 0, 0, 192, 230 });
        keep(std::make_unique<SwitchedBox>(ui, lp::resOn, "Resonators",
                                           KnobList { { lp::resF1, "Peak 1" }, { lp::resF2, "Peak 2" }, { lp::resF3, "Peak 3" }, { lp::resMix, "Intensity" }, { lp::resRate, "Rate" }, { lp::resDepth, "Depth" } }),
             { 200, 0, 192, 230 });
        keep(std::make_unique<EffectBox>(ui, 0), { 400, 0, 196, 230 });
        keep(std::make_unique<EffectBox>(ui, 1), { 604, 0, 196, 230 });
        keep(std::make_unique<DelayBox>(ui), { 808, 0, 440, 230 });
    }
};

// ================================================================================================
// Cross-mod
// ================================================================================================

class CrossModTab final : public Group
{
public:
    explicit CrossModTab(Ui& u) : Group(u)
    {
        heading("From", { 20, 14, 100, 20 });
        multiSwitch(lp::xmodSrc, "From", { 20, 42, 140, 28 });
        wideKnob(lp::xmodOscAmt, "Oscillator", 184, 16);
        wideKnob(lp::xmodEnvAmt, "Env 1", 264, 16);
        heading("Behaviour", { 372, 14, 120, 20 });
        toggle(lp::xmodContour, "Shaped by Env 1", { 372, 43, 112, 26 });
        toggle(lp::xmodInvert, "Invert", { 490, 43, 62, 26 });
        toggle(lp::xmodLin, "Linear FM", { 558, 43, 82, 26 });
        heading("To", { 20, 110, 100, 20 });
        int x = 20;
        for (const auto& [parameter, label] : targets)
        {
            toggle(parameter, label, { x, 138, 122, 26 });
            x += 128;
        }
        sentence = &keep(std::make_unique<Caption>(ui, juce::String(), Weight::Regular, ui.theme.valueSize), { 20, 172, 640, 40 });
        caption("Osc 1 with this setting", { 700, 14, 300, 20 });
        keep(std::make_unique<CrossModView>(ui), { 700, 42, 528, 172 });
    }
    void refresh() override
    {
        juce::StringArray moved;
        for (const auto& [parameter, label] : targets)
            if (isOn(parameter))
                moved.add(label);
        sentence->setText(moved.isEmpty() ? juce::String("Nothing connected yet. Switch on at least one target.")
                                          : juce::String(isOn(lp::xmodSrc) ? "Osc 3" : "Osc 2") + " and Env 1 move: " + moved.joinIntoString(", ") + ".");
        Group::refresh();
    }

private:
    static constexpr std::pair<int, const char*> targets[] = { { lp::xmodToOsc1, "Osc 1 pitch" }, { lp::xmodToOsc2, "Osc 2 pitch" }, { lp::xmodToPw1, "Osc 1 pulse width" }, { lp::xmodToPw2, "Osc 2 pulse width" }, { lp::xmodToFlt, "Filter cutoff" } };
    Caption* sentence;
};

// ================================================================================================
// Perform, Voice, Modifiers
// ================================================================================================

/** A titled box with a row of wide knobs. */
class KnobBox : public Group
{
public:
    KnobBox(Ui& u, const juce::String& title, KnobList knobs, int width) : Group(u)
    {
        name = &heading(title, { 16, 12, width - 32, 22 });
        const int count = static_cast<int>(knobs.size());
        const int step = count > 1 ? (width - 32 - 72) / (count - 1) : 0;
        int x = 16;
        for (const auto& [parameter, label] : knobs)
        {
            wideKnob(parameter, label, x, 46);
            x += step;
        }
    }
    using Group::caption;
    using Group::selector;

protected:
    Caption* name;
};

class PerformTab final : public Group
{
public:
    explicit PerformTab(Ui& u) : Group(u, false)
    {
        auto& vibrato = keep(std::make_unique<KnobBox>(ui, "Vibrato", KnobList { { lp::vibRate, "Rate" }, { lp::vibDepth, "Always on" }, { lp::vibWheel, "From wheel" }, { lp::vibPress, "From pressure" }, { lp::vibRise, "Rise time" } }, 446),
                             { 0, 0, 446, 230 });
        vibrato.selector(lp::vibWave, "Waveform", { 16, 136, 180, 26 }, 60);
        vibrato.caption("The three depths share one fader curve. Right-click a depth to change it.", { 16, 180, 414, 30 });
        keep(std::make_unique<KnobBox>(ui, "Pitch bend", KnobList { { lp::bendUp, "Up" }, { lp::bendDown, "Down" }, { lp::bendFlt, "To cutoff" } }, 240), { 454, 0, 240, 230 });
        keep(std::make_unique<KnobBox>(ui, "Pressure", KnobList { { lp::pressCutoff, "To cutoff" }, { lp::pressLevel, "To level" } }, 190), { 702, 0, 190, 230 });
        keep(std::make_unique<KnobBox>(ui, "Across the keyboard", KnobList { { lp::kbdBrillLow, "Cutoff low" }, { lp::kbdBrillHigh, "Cutoff high" }, { lp::kbdLevelLow, "Level low" }, { lp::kbdLevelHigh, "Level high" } }, 348),
             { 900, 0, 348, 230 })
            .caption("Tilts cutoff and level toward the low and the high keys.", { 16, 136, 316, 30 });
    }
};

class VoicesBox final : public Group
{
public:
    explicit VoicesBox(Ui& u) : Group(u)
    {
        const auto mode = [this] { return choice(lp::voiceMono); };
        heading("Voices", { 16, 12, 200, 22 });
        multiSwitch(lp::voiceMono, "Voice mode", { 16, 42, 204, 28 });
        selector(lp::voiceAssign, "Assignment", { 230, 43, 146, 26 }, 64).isEffective = [mode] { return mode() == 0; };
        selector(lp::voicePriority, "Note priority", { 386, 43, 146, 26 }, 72).isEffective = [mode] { return mode() == 1 || mode() == 2; };
        wideKnob(lp::voiceCount, "Voices", 16, 86);
        wideKnob(lp::voiceVariation, "Variation", 94, 86);
        wideKnob(lp::voiceUniVoices, "Unison voices", 172, 86).isEffective = [mode] { return mode() == 2; };
        wideKnob(lp::voiceUniDetune, "Unison detune", 250, 86).isEffective = [mode] { return mode() >= 2; };
        toggle(lp::voiceLegato, "Legato", { 16, 182, 70, 26 }).isEffective = [mode] { return mode() == 1 || mode() == 2; };
        toggle(lp::voiceDamp, "Damp old notes", { 92, 182, 112, 26 }).isEffective = [mode] { return mode() != 3; };
        toggle(lp::voiceChord, "Chord memory", { 210, 182, 112, 26 }).isEffective = [mode] { return mode() != 3; };
        caption("Chord", { 348, 94, 60, 20 });
        chord = &keep(std::make_unique<Caption>(ui, juce::String(), Weight::Medium, ui.theme.headingSize, false), { 348, 116, 184, 40 });
        learn = &button("Learn chord", { 348, 182, 110, 26 }, [this] { ui.session.toggleChordLearning(ui.layer()); });
    }
    void refresh() override
    {
        const auto& c = ui.session.chords()[static_cast<size_t>(ui.layer())];
        juce::StringArray notes;
        for (int i = 0; i < c.size; ++i)
            notes.add(juce::String(static_cast<int>(c.offsets[static_cast<size_t>(i)])));
        chord->setText(notes.joinIntoString(", "));
        learn->setLit(ui.session.isLearningChord());
        Group::refresh();
    }

private:
    Caption* chord;
    ActionButton* learn;
};

class GlideBox final : public Group
{
public:
    explicit GlideBox(Ui& u) : Group(u)
    {
        const auto isGliding = [this] { return isOn(lp::glideMode); };
        heading("Glide", { 16, 12, 200, 22 });
        multiSwitch(lp::glideMode, "Glide", { 16, 42, 268, 28 });
        wideKnob(lp::glideTime, "Time", 16, 86).isEffective = isGliding;
        selector(lp::glideCurve, "Glide curve", { 112, 92, 150, 26 }).isEffective = isGliding;
        toggle(lp::glideGliss, "Semitone steps", { 112, 126, 150, 26 }).isEffective = isGliding;
    }
};

class LayerBox final : public KnobBox
{
public:
    explicit LayerBox(Ui& u)
        : KnobBox(u, "Layer A", { { lp::layerLevel, "Level" }, { lp::layerPan, "Pan" }, { lp::layerTranspose, "Transpose" }, { lp::layerDetune, "Detune" } }, 384)
    {
        selector(lp::layerChannel, "MIDI channel", { 16, 136, 170, 26 }, 80);
    }
    void refresh() override
    {
        name->setText(ui.layer() == 0 ? "Layer A" : "Layer B");
        KnobBox::refresh();
    }
};

class VoiceTabGroup final : public Group
{
public:
    explicit VoiceTabGroup(Ui& u) : Group(u, false)
    {
        keep(std::make_unique<VoicesBox>(ui), { 0, 0, 548, 230 });
        keep(std::make_unique<GlideBox>(ui), { 556, 0, 300, 230 });
        keep(std::make_unique<LayerBox>(ui), { 864, 0, 384, 230 });
    }
};

class RampsBox final : public Group
{
public:
    explicit RampsBox(Ui& u) : Group(u)
    {
        heading("Ramps", { 16, 10, 200, 22 });
        for (int n = 0; n < numRamps; ++n)
        {
            auto& column = keep(std::make_unique<Column>(ui, n), { 14 + 84 * n, 36, 80, 154 });
            column.setTitle("Ramp " + juce::String(n + 1));
        }
        caption("Each rises from 0 to full once per note.", { 16, 196, 328, 20 });
    }

private:
    struct Column final : Group
    {
        Column(Ui& u, int n) : Group(u, false)
        {
            wideKnob(lp::ramp(n, lp::RampTime), "Ramp " + juce::String(n + 1), 4, 0);
            selector(lp::ramp(n, lp::RampTrig), "Trigger", { 2, 86, 76, 26 });
            toggle(lp::ramp(n, lp::RampGated), "Held only", { 2, 120, 76, 26 }).isEffective = [this, n] { return choice(lp::ramp(n, lp::RampTrig)) > 1; };
        }
    };
};

class TracksBox final : public Group
{
public:
    explicit TracksBox(Ui& u) : Group(u)
    {
        for (int n = 0; n < numTracks; ++n)
        {
            const int x = 16 + 224 * n;
            heading("Track " + juce::String(n + 1), { x, 10, 60, 26 });
            selector(lp::trkSrc(n), "Input", { x + 64, 10, 136, 26 }, 36);
            keep(std::make_unique<TrackView>(ui, n), { x, 46, 200, 170 });
        }
    }
};

class LagBox final : public Group
{
public:
    explicit LagBox(Ui& u) : Group(u)
    {
        heading("Lag", { 16, 10, 100, 22 });
        wideKnob(lp::lagRate, "Time", 60, 32);
        selector(lp::lagSrc, "Input", { 16, 116, 160, 26 }, 40);
        selector(lp::lagMode, "Mode", { 16, 150, 160, 26 }, 40);
        toggle(lp::lagLegato, "Tied notes only", { 16, 184, 160, 26 });
    }
};

class ModifiersTab final : public Group
{
public:
    explicit ModifiersTab(Ui& u) : Group(u, false)
    {
        keep(std::make_unique<RampsBox>(ui), { 0, 0, 360, 230 });
        keep(std::make_unique<TracksBox>(ui), { 368, 0, 680, 230 });
        keep(std::make_unique<LagBox>(ui), { 1056, 0, 192, 230 });
    }
};
} // namespace

// ================================================================================================
// Modulation strip
// ================================================================================================

SourceChip::SourceChip(Ui& u, int modulationSource) : Control(u), shown(modulationSource) { setSource(modulationSource); }

void SourceChip::setSource(int newSource)
{
    shown = newSource;
    setAccessibleName("Modulate with " + toJuce(sourceLabels()[static_cast<size_t>(shown)]));
    refresh();
}

void SourceChip::refresh()
{
    used = ui.countSlots(shown);
    repaint();
}

void SourceChip::draw(juce::Graphics& g)
{
    look().chip(g, area(), toJuce(sourceLabels()[static_cast<size_t>(shown)]), used > 0 ? juce::String(used) : juce::String(),
                ui.theme.source[static_cast<size_t>(shown)], state(ui.assignSource() == shown));
}

void SourceChip::pick()
{
    ui.setAssignSource(ui.assignSource() == shown ? SrcNone : shown);
    if (onPicked)
        onPicked();
}

void SourceChip::showSlots()
{
    std::vector<MenuItem> items { { toJuce(sourceLabels()[static_cast<size_t>(shown)]), nullptr, false, true, ui.theme.source[static_cast<size_t>(shown)] } };
    auto& s = ui.session;
    for (int n = 0; n < numSlots; ++n)
    {
        if (s.choice(ui.at(lp::mx(n, lp::SlotSrc))) != shown)
            continue;
        const int amount = ui.at(lp::mx(n, lp::SlotAmt));
        items.push_back({ "Remove " + toJuce(arrow) + " " + toJuce(destinationLabels()[static_cast<size_t>(s.choice(ui.at(lp::mx(n, lp::SlotDst))))]) + ", "
                              + toJuce(valueText(amount, s.position(amount), s.values())),
                          [this, first = ui.at(lp::mx(n, lp::SlotSrc))]
                          {
                              ui.session.beginGesture();
                              for (int i = first; i < first + 4; ++i)
                                  ui.session.change(i, paramInfo(i).defaultPosition);
                              ui.session.endGesture();
                          } });
    }
    if (items.size() == 1)
        items.push_back({ "No slots use this source", nullptr, false, true });
    ui.showMenu(ui.canvas.getLocalArea(this, getLocalBounds()), std::move(items), getTitle());
}

void SourceChip::mouseDown(const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        showSlots();
    else
        pick();
}

bool SourceChip::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::returnKey || key == juce::KeyPress::spaceKey)
        pick();
    else if (key == juce::KeyPress(juce::KeyPress::F10Key, juce::ModifierKeys::shiftModifier, 0))
        showSlots();
    else
        return false;
    return true;
}

std::unique_ptr<juce::AccessibilityHandler> SourceChip::createAccessibilityHandler()
{
    return std::make_unique<juce::AccessibilityHandler>(
        *this, juce::AccessibilityRole::button,
        juce::AccessibilityActions()
            .addAction(juce::AccessibilityActionType::press, [this] { pick(); })
            .addAction(juce::AccessibilityActionType::showMenu, [this] { showSlots(); }));
}

namespace
{
/** The remaining sources as chips. */
class MoreSources final : public Overlay
{
public:
    MoreSources(Ui& u, const std::vector<int>& sources, juce::Rectangle<int> next) : Overlay(u, "More sources", false)
    {
        constexpr int columns = 5, width = 112, height = 36, gap = 5, border = 10;
        const int rows = (static_cast<int>(sources.size()) + columns - 1) / columns;
        const int boxWidth = columns * (width + gap) - gap + 2 * border, boxHeight = rows * (height + gap) - gap + 2 * border;
        setBox({ next.getRight() - boxWidth, next.getY() - boxHeight - 6, boxWidth, boxHeight });
        int i = 0;
        for (const int source : sources)
        {
            auto& chip = keep(std::make_unique<SourceChip>(ui, source));
            chip.setBounds(boxArea.getX() + border + (i % columns) * (width + gap), boxArea.getY() + border + (i / columns) * (height + gap), width, height);
            chip.onPicked = [this] { close(); };
            ++i;
        }
    }
    juce::Component* firstFocus() override { return parts.front().get(); }
};
} // namespace

ModulationStrip::ModulationStrip(Ui& u) : Group(u, false)
{
    caption("Modulate with", { 0, 0, 80, 36 });
    for (int i = 0; i < maxChips; ++i)
        chips.push_back(&keep(std::make_unique<SourceChip>(ui, SrcEnv1), {}));
    more = &button("more", {}, [this] { showMore(); });
}

std::vector<int> ModulationStrip::visibleSources() const
{
    std::vector<int> list { SrcEnv1, SrcEnv2, SrcLfo1, SrcLfo2, SrcVelocity, SrcPressure, SrcWheel, SrcKey };
    const auto isIn = [](const std::vector<int>& sources, int source) { return std::find(sources.begin(), sources.end(), source) != sources.end(); };
    const size_t room = static_cast<size_t>(maxChips) - list.size();
    std::vector<int> others;
    for (int source = 1; source < numSources && others.size() < room; ++source)
        if (!isIn(list, source) && ui.countSlots(source) > 0)
            others.push_back(source);
    const int active = ui.assignSource();
    if (active != SrcNone && !isIn(list, active) && !isIn(others, active))
    {
        if (others.size() == room)
            others.pop_back();
        others.push_back(active);
        std::sort(others.begin(), others.end());
    }
    list.insert(list.end(), others.begin(), others.end());
    return list;
}

std::vector<int> ModulationStrip::remainingSources() const
{
    const auto visible = visibleSources();
    std::vector<int> list;
    for (int source = 1; source < numSources; ++source)
        if (std::find(visible.begin(), visible.end(), source) == visible.end())
            list.push_back(source);
    return list;
}

void ModulationStrip::showMore()
{
    ui.open(std::make_unique<MoreSources>(ui, remainingSources(), ui.canvas.getLocalArea(more, more->getLocalBounds())));
}

void ModulationStrip::refresh()
{
    const auto sources = visibleSources();
    const int count = static_cast<int>(sources.size());
    for (int i = 0; i < maxChips; ++i)
        chips[static_cast<size_t>(i)]->setVisible(i < count);
    for (int i = 0; i < count; ++i)
        if (chips[static_cast<size_t>(i)]->source() != sources[static_cast<size_t>(i)])
            chips[static_cast<size_t>(i)]->setSource(sources[static_cast<size_t>(i)]);
    if (count != columns)
    {
        columns = count;
        constexpr int left = 84, moreWidth = 76, gap = 4;
        const int width = getWidth() - left - moreWidth;
        for (int i = 0; i < count; ++i)
        {
            const int x = left + width * i / count;
            chips[static_cast<size_t>(i)]->setBounds(x, 0, left + width * (i + 1) / count - gap - x, getHeight());
        }
        more->setBounds(getWidth() - moreWidth, 0, moreWidth, getHeight());
    }
    more->setText(juce::String(numSources - 1 - count) + " more");
    Group::refresh();
}

// ================================================================================================
// SoundView
// ================================================================================================

SoundView::SoundView(Ui& u) : Group(u, false)
{
    constexpr int left = 16;
    characters = &keep(std::make_unique<Caption>(ui, juce::String(), Weight::Medium, ui.theme.headingSize, false), { left, 8, 210, 32 });
    caption("Set all to", { left + 214, 8, 56, 32 });
    for (int i = 0; i < numStyles; ++i)
    {
        const auto& t = styleTexts(i);
        const int x = left + 274 + 978 * i / 9, right = left + 274 + 978 * (i + 1) / 9 - 4;
        auto& b = button(t.label, { x, 8, right - x, 32 }, [this, i] { ui.session.setAllStyles(i); }, ActionButton::Kind::Synth);
        b.setTooltip("Set every stage to " + juce::String(t.reference));
        b.setAccessibleName(b.getTooltip());
        b.hint = "Sets every stage and the effects to the " + juce::String(t.reference) + ". Knob positions stay.";
        setAll[static_cast<size_t>(i)] = &b;
    }

    oscillators = &keep(std::make_unique<OscillatorPanel>(ui), { left, 48, 664, 348 });
    keep(std::make_unique<FilterPanel>(ui), { left + 672, 48, 408, 348 });
    keep(std::make_unique<AmpPanel>(ui), { left + 1088, 48, 160, 348 });

    constexpr const char* names[] = { "Envelopes", "LFOs", "Effects", "Cross-mod", "Perform", "Voice", "Modifiers" };
    int x = left;
    for (int t = 0; t < numTabs; ++t)
    {
        constexpr int width = 92;
        tabs[static_cast<size_t>(t)] = &button(names[t], { x, 404, width, 26 }, [this, t] { showTab(t); }, ActionButton::Kind::Synth);
        x += width + 4;
    }
    constexpr const char* pageNames[] = { "1 + 2", "3 + 4", "5" };
    for (int p = 0; p < 3; ++p)
        pages[static_cast<size_t>(p)] = &button(pageNames[p], { left + 1248 - (3 - p) * 58 + 4, 404, 54, 26 }, [this, p] { showPage(p); });

    constexpr int top = 434;
    for (int n = 0; n < numEnvs; ++n)
    {
        const juce::Rectangle<int> area(left + 628 * (n % 2), top, 620, 230);
        envelopes[static_cast<size_t>(n)] = &keep(std::make_unique<EnvelopeBox>(ui, n), area);
        lfos[static_cast<size_t>(n)] = &keep(std::make_unique<LfoBox>(ui, n), area);
    }
    const juce::Rectangle<int> whole(left, top, 1248, 230);
    tabGroups[Effects] = &keep(std::make_unique<EffectsTab>(ui), whole);
    tabGroups[CrossMod] = &keep(std::make_unique<CrossModTab>(ui), whole);
    tabGroups[Perform] = &keep(std::make_unique<PerformTab>(ui), whole);
    tabGroups[VoiceTab] = &keep(std::make_unique<VoiceTabGroup>(ui), whole);
    tabGroups[Modifiers] = &keep(std::make_unique<ModifiersTab>(ui), whole);
    keep(std::make_unique<ModulationStrip>(ui), { left, 672, 1248, 36 });
    applyDisplay();
}

void SoundView::showTab(int tab)
{
    ui.session.display.tab = tab;
    ui.session.touch();
    refresh();
}

void SoundView::showPage(int page)
{
    auto& d = ui.session.display;
    (d.tab == Envelopes ? d.envelopePage : d.lfoPage) = page;
    ui.session.touch();
    refresh();
}

void SoundView::applyDisplay()
{
    const auto& d = ui.session.display;
    for (int t = 0; t < numTabs; ++t)
    {
        tabs[static_cast<size_t>(t)]->setLit(t == d.tab);
        if (auto* group = tabGroups[static_cast<size_t>(t)])
            group->setVisible(t == d.tab);
    }
    const int page = d.tab == Envelopes ? d.envelopePage : d.lfoPage;
    for (int p = 0; p < 3; ++p)
    {
        pages[static_cast<size_t>(p)]->setVisible(d.tab <= Lfos);
        pages[static_cast<size_t>(p)]->setLit(p == page);
    }
    for (int n = 0; n < numEnvs; ++n)
    {
        envelopes[static_cast<size_t>(n)]->setVisible(d.tab == Envelopes && n / 2 == page);
        lfos[static_cast<size_t>(n)]->setVisible(d.tab == Lfos && n / 2 == page);
    }
}

juce::String SoundView::characterText() const
{
    const int style = commonStyle(ui.session.values(), ui.layer());
    return "Characters: " + (style < 0 ? juce::String("Mixed") : "All " + juce::String(styleTexts(style).shortName));
}

void SoundView::refresh()
{
    applyDisplay();
    characters->setText(characterText());
    const int style = commonStyle(ui.session.values(), ui.layer());
    for (int i = 0; i < numStyles; ++i)
        setAll[static_cast<size_t>(i)]->setLit(i == style);
    Group::refresh();
}

ParamControl* SoundView::reveal(int local)
{
    const auto id = toJuce(paramInfo(ui.at(local)).id);
    auto& d = ui.session.display;
    const auto holds = [&](juce::Component* part)
    {
        bool found = false;
        forEachControl(*part, [&](Control& c) { found = found || c.getComponentID() == id; });
        return found;
    };
    refresh(); // all controls of the layer have its IDs now
    for (int n = 0; n < numEnvs; ++n)
    {
        if (local >= lp::env(n, lp::EnvStyle) && local <= lp::env(n, lp::EnvKeyFollow))
        {
            d.tab = Envelopes;
            d.envelopePage = n / 2;
        }
        if (local >= lp::lfo(n, lp::LfoStyle) && local <= lp::lfo(n, lp::LfoLag))
        {
            d.tab = Lfos;
            d.lfoPage = n / 2;
        }
    }
    for (int t = Effects; t < numTabs; ++t)
    {
        tabGroups[static_cast<size_t>(t)]->refresh();
        if (holds(tabGroups[static_cast<size_t>(t)]))
            d.tab = t;
    }
    ui.session.touch();
    refresh();
    ParamControl* control = nullptr;
    forEachControl(*this,
                   [&](Control& c)
                   {
                       if (c.getComponentID() == id && c.isShowing())
                           control = dynamic_cast<ParamControl*>(&c);
                   });
    return control;
}
