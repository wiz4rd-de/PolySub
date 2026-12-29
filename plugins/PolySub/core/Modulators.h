#pragma once

// Envelopes, LFOs, ramps, tracking generators and the lag processor (R-E11 to R-E13), advanced once per
// control step.

#include "MathUtil.h"
#include "Styles.h"

namespace polysub
{

enum class EnvMode : std::uint8_t
{
    Normal,
    Freerun,
    Dadr
};

/** Segment times of one envelope in seconds, after all factors. */
struct EnvTimes
{
    double delay = 0, attack = 0.001, decay = 0.001, release = 0.001;
};

struct Envelope
{
    enum class Segment : std::uint8_t
    {
        Idle, ///< never started since prepare
        Delay,
        Attack,
        Decay, ///< includes the sustain
        Release
    };

    Segment segment = Segment::Idle;
    double level = 0;
    double elapsed = 0; ///< seconds of the delay, or the completed fraction of the decay
    bool keyUp = false;

    void start(bool fromZero)
    {
        segment = Segment::Delay;
        elapsed = 0;
        if (fromZero)
            level = 0;
    }

    void release(EnvMode mode)
    {
        keyUp = true;
        if (segment == Segment::Idle)
            return;
        const bool busy =
            segment == Segment::Delay || segment == Segment::Attack || (segment == Segment::Decay && elapsed < 1.0);
        if (mode == EnvMode::Freerun && busy)
            return;
        segment = Segment::Release;
    }

    /** Key-up that no mode can delay (damping, stolen voices, voice count lowered). */
    void forceRelease()
    {
        keyUp = true;
        if (segment != Segment::Idle)
            segment = Segment::Release;
    }

    void advance(double dt, const EnvTimes& t, double sustain, double target, EnvMode mode)
    {
        double rest = dt;
        for (int guard = 0; guard < 5 && rest > 0; ++guard)
        {
            switch (segment)
            {
                case Segment::Idle: return;
                case Segment::Delay:
                    elapsed += rest;
                    if (elapsed < t.delay)
                        return;
                    rest = std::min(rest, elapsed - t.delay);
                    segment = Segment::Attack;
                    elapsed = 0;
                    break;
                case Segment::Attack: rest = attack(rest, t.attack, target); break;
                case Segment::Decay:
                {
                    const bool finite = mode != EnvMode::Normal && elapsed < 1.0;
                    const double left = (1.0 - elapsed) * t.decay;
                    const double run = finite && left < rest ? left : rest;
                    level = sustain + (level - sustain) * fastExp(-5.0 * run / t.decay);
                    elapsed = finite && left <= rest ? 1.0 : elapsed + run / t.decay;
                    rest -= run;
                    if (elapsed >= 1.0 && (mode == EnvMode::Dadr || (mode == EnvMode::Freerun && keyUp)))
                        segment = Segment::Release;
                    else if (!finite)
                        return;
                    break;
                }
                case Segment::Release:
                    level *= fastExp(-5.0 * rest / t.release);
                    if (level < 1.0e-9)
                        level = 0;
                    return;
            }
        }
    }

private:
    /** Returns the time that is left after the attack has ended. */
    double attack(double rest, double time, double target)
    {
        if (target <= 0) // linear
        {
            const double need = (1.0 - level) * time;
            if (need > rest)
            {
                level += rest / time;
                return 0;
            }
            rest -= std::max(0.0, need);
        }
        else
        {
            const double tau = time / std::log(target / (target - 1.0));
            const double next = target - (target - level) * fastExp(-rest / tau);
            if (next < 1.0)
            {
                level = next;
                return 0;
            }
            const double need = level >= 1.0 ? 0.0 : tau * std::log((target - level) / (target - 1.0));
            rest -= std::min(rest, need);
        }
        level = 1.0;
        segment = Segment::Decay;
        elapsed = 0;
        return rest;
    }
};

struct LfoSettings
{
    int style = 0;
    int wave = 0;
    double peak = 0; ///< of a waveform that only pushes upwards (lfoPeak)
    bool lag = false;
    double delaySeconds = 0;
};

struct Lfo
{
    double phase = 0;
    double held = 0;     ///< value of Random, Noise and Sample
    double smooth = 0;   ///< state of the lag
    double delayTime = -1; ///< seconds since the last delay start, -1 before the first
    double wave = 0;     ///< waveform after the lag, before delay and level
    double gain = 1;     ///< delay gain
    double peak = 0;     ///< lfoPeak of the waveform
    bool wrapped = false;
    Random random;

    static constexpr int waveRandom = 5, waveNoise = 6, waveSample = 7;

    void prepare(double startPhase, std::uint32_t stream, std::uint32_t layer, std::uint32_t voice)
    {
        *this = {};
        phase = startPhase;
        random.seed(stream, layer, voice);
        held = random.u();
    }

    void retrigger(double startPhase) { phase = startPhase - std::floor(startPhase); }
    void startDelay() { delayTime = 0; }

    double output(double level) const { return wave * gain * level; }
    /** The same shape between -1 and +1 in every style, for the tremolo. */
    double centred(double level) const { return shape() * gain * level; }
    /** The same shape between 0 and `level`, in front of the delay, for the pulse width of some styles (R-E4). */
    double raised(double level) const { return 0.5 * (shape() + 1.0) * level; }

    /** `lockedPhase` >= 0 sets the phase (host position); `sampled` is the source of the Sample wave. */
    void advance(double dt, double hz, double lockedPhase, const LfoSettings& s, double sampled)
    {
        wrapped = false;
        if (lockedPhase >= 0)
        {
            wrapped = lockedPhase < phase;
            phase = lockedPhase;
        }
        else
        {
            phase += hz * dt;
            if (phase >= 1.0)
            {
                phase -= std::floor(phase);
                wrapped = true;
            }
        }
        refresh(dt, hz, s, sampled);
        if (delayTime >= 0)
            delayTime += dt;
        updateGain(s);
    }

    void updateGain(const LfoSettings& s) { gain = lfoDelayGain(s.style, s.delaySeconds, delayTime); }

private:
    /** The waveform between -1 and +1, also where it only pushes upwards. */
    double shape() const { return peak > 0 ? 2.0 * wave / peak - 1.0 : wave; }

    void refresh(double dt, double hz, const LfoSettings& s, double sampled)
    {
        double w = 0;
        switch (s.wave)
        {
            case waveRandom:
                if (wrapped)
                    held = random.u();
                w = held;
                break;
            case waveNoise: w = held = random.u(); break;
            case waveSample:
                if (wrapped)
                    held = std::clamp(sampled, -1.0, 1.0);
                w = held;
                break;
            default: w = lfoShapeSmoothed(s.wave, phase, hz * dt, s.peak); break;
        }
        if (s.lag)
        {
            smooth += (w - smooth) * (1.0 - fastExp(-dt * hz * 10.0));
            w = smooth;
        }
        else
            smooth = w;
        wave = w;
        peak = s.peak;
    }
};

struct Ramp
{
    double value = 0;
    bool running = false;

    void start()
    {
        value = 0;
        running = true;
    }
    void advance(double dt, double seconds)
    {
        if (running)
        {
            value += dt / seconds;
            if (value >= 1.0)
            {
                value = 1.0;
                running = false;
            }
        }
    }
};

/** Linear, exponential and equal-time slewing, used by the lag processor and by the glide. */
struct Slew
{
    enum Mode
    {
        Linear,
        Exponential,
        EqualTime
    };

    double value = 0;
    double target = 0;
    double from = 0, progress = 1;

    void jump(double v)
    {
        value = target = from = v;
        progress = 1;
    }
    void setTarget(double t)
    {
        target = t;
        from = value;
        progress = 0;
    }
    /** `linearRate` is the speed of Linear per second. */
    void advance(double dt, int mode, double seconds, double linearRate)
    {
        if (value == target)
            return;
        switch (mode)
        {
            case Linear:
            {
                const double move = linearRate * dt;
                value = std::abs(target - value) <= move ? target : value + (target > value ? move : -move);
                break;
            }
            case Exponential:
                value = target + (value - target) * fastExp(-3.0 * dt / seconds);
                if (std::abs(target - value) < 1.0e-7)
                    value = target;
                break;
            default:
                progress += dt / seconds;
                value = progress >= 1.0 ? target : from + (target - from) * progress;
                break;
        }
    }
};

/** Straight-line interpolation through five points at 0, 0.25, 0.5, 0.75 and 1. */
inline double trackingValue(const double* points, double u)
{
    const double x = std::clamp(u, 0.0, 1.0) * 4.0;
    const int i = std::min(3, static_cast<int>(x));
    return points[i] + (points[i + 1] - points[i]) * (x - i);
}

} // namespace polysub
