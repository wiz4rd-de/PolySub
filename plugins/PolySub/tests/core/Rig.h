#pragma once

// Test bench around the engine library: sets parameters by ID, renders control step by control step and
// captures the taps of the kernel. The helpers below measure frequencies, levels and spectra.

#include "Engine.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators_all.hpp>

#include <algorithm>
#include <complex>
#include <functional>
#include <memory>
#include <numbers>
#include <string>
#include <vector>

namespace polysub::test
{
using Catch::Approx;

#if defined(__SANITIZE_ADDRESS__)
inline constexpr bool sanitized = true;
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
inline constexpr bool sanitized = true;
#else
inline constexpr bool sanitized = false;
#endif
#else
inline constexpr bool sanitized = false;
#endif

inline int idOf(const std::string& id)
{
    const int i = findParam(id);
    if (i < 0)
        FAIL("unknown parameter " << id);
    return i;
}

/** Oversampled signals of one voice. */
struct Tap
{
    KernelProbe probe;
    std::vector<float> osc[3], mixer, highpass, filter, voice;
    std::array<float, maxStepSamples> buffers[7] {};
    std::array<float, maxStepSamples> injection {};
    std::function<double()> inject; ///< next oversampled sample of the filter input
};

struct Rig
{
    explicit Rig(double sampleRate = 48000, int oversampling = 2) : fs(sampleRate)
    {
        settings.oversampling = oversampling;
        set("a.voice.variation", 0).set("b.voice.variation", 0);
    }
    ~Rig()
    {
        for (auto& l : taps)
            for (auto& t : l)
                t.reset();
    }

    // ---- Set-up ----
    Rig& setPosition(int index, double x)
    {
        patch.positions[static_cast<size_t>(index)] = x;
        if (started)
            engine->setParameter(index, x);
        return *this;
    }
    Rig& set(const std::string& id, double value)
    {
        const int i = idOf(id);
        return setPosition(i, paramInfo(i).positionOf(value));
    }
    Rig& pos(const std::string& id, double x) { return setPosition(idOf(id), x); }
    Rig& start()
    {
        engine->loadPatch(patch);
        engine->prepare(fs, settings);
        for (int l = 0; l < numLayers; ++l)
            layer(l).groupSize = groupSize;
        started = true;
        return *this;
    }

    // ---- Playing ----
    void send(Event e) { events.push_back(e); }
    void on(int key, int velocity = 127, int channel = 1)
    {
        send({ .kind = Event::Kind::NoteOn, .channel = static_cast<std::uint8_t>(channel), .a = key, .b = velocity });
    }
    void off(int key, int velocity = 64, int channel = 1)
    {
        send({ .kind = Event::Kind::NoteOff, .channel = static_cast<std::uint8_t>(channel), .a = key, .b = velocity });
    }
    void cc(int number, int value, int channel = 1)
    {
        send({ .kind = Event::Kind::Controller, .channel = static_cast<std::uint8_t>(channel), .a = number, .b = value });
    }
    void bend(int value) { send({ .kind = Event::Kind::PitchBend, .a = value }); }

    /** One control step. */
    void step()
    {
        if (!started)
            start();
        const int n = Engine::stepSize(fs);
        std::array<float, 64> l, r;
        for (int layer = 0; layer < numLayers; ++layer)
            for (size_t v = 0; v < numVoices; ++v)
                if (auto& t = taps[static_cast<size_t>(layer)][v]; t && t->inject)
                    for (int i = 0; i < n * settings.oversampling; ++i)
                        t->injection[static_cast<size_t>(i)] = static_cast<float>(t->inject());
        engine->process(events.data(), static_cast<int>(events.size()), transport, l.data(), r.data(), n);
        events.clear();
        if (transport.playing)
            transport.ppq += n * transport.bpm / (60.0 * fs);
        left.insert(left.end(), l.begin(), l.begin() + n);
        right.insert(right.end(), r.begin(), r.begin() + n);
        const auto count = static_cast<std::ptrdiff_t>(n * settings.oversampling);
        for (int layer = 0; layer < numLayers; ++layer)
            for (size_t v = 0; v < numVoices; ++v)
                if (auto& t = taps[static_cast<size_t>(layer)][v]; t && voice(static_cast<int>(v), layer).active)
                {
                    std::vector<float>* sinks[7] = { &t->osc[0], &t->osc[1], &t->osc[2],
                                                     &t->mixer,  &t->highpass, &t->filter, &t->voice };
                    for (int s = 0; s < 7; ++s)
                        sinks[s]->insert(sinks[s]->end(), t->buffers[s].begin(), t->buffers[s].begin() + count);
                }
        time += n / fs;
    }
    void run(double seconds, const std::function<void()>& each = {})
    {
        const auto steps = static_cast<int>(std::lround(seconds * fs / Engine::stepSize(fs)));
        for (int i = 0; i < steps; ++i)
        {
            step();
            if (each)
                each();
        }
    }
    void clearAudio()
    {
        left.clear();
        right.clear();
        for (auto& l : taps)
            for (auto& t : l)
                if (t)
                {
                    for (auto& o : t->osc)
                        o.clear();
                    t->mixer.clear();
                    t->highpass.clear();
                    t->filter.clear();
                    t->voice.clear();
                }
    }

    // ---- Looking inside ----
    Layer& layer(int l = 0) { return engine->layerForTests(l); }
    Voice& voice(int v = 0, int l = 0) { return layer(l).voices[static_cast<size_t>(v)]; }
    double source(int s, int v = 0) { return voice(v).sources[static_cast<size_t>(s)]; }
    Tap& tap(int v = 0, int l = 0)
    {
        auto& t = taps[static_cast<size_t>(l)][static_cast<size_t>(v)];
        if (!t)
        {
            t = std::make_unique<Tap>();
            auto& p = t->probe;
            for (size_t o = 0; o < 3; ++o)
                p.oscillator[o] = t->buffers[o].data();
            p.mixer = t->buffers[3].data();
            p.highpass = t->buffers[4].data();
            p.filter = t->buffers[5].data();
            p.voice = t->buffers[6].data();
            layer(l).probes[static_cast<size_t>(v)] = &p;
        }
        return *t;
    }
    Tap& injectInto(std::function<double()> f, int v = 0)
    {
        auto& t = tap(v);
        t.inject = std::move(f);
        t.probe.inject = t.injection.data();
        return t;
    }
    void force(int source, double value, int l = 0)
    {
        auto& target = layer(l);
        if (!target.forceSources)
            target.forced.fill(std::numeric_limits<double>::quiet_NaN());
        target.forceSources = true;
        target.forced[static_cast<size_t>(source)] = value;
    }
    double fo() const { return fs * settings.oversampling; }
    double dt() const { return Engine::stepSize(fs) / fs; }

    /** Frequency of an oscillator from its phase over `seconds`. */
    double measureFrequency(int osc, double seconds = 1.0, int v = 0, int l = 0)
    {
        const auto phase = [&] { return voice(v, l).dsp.u[VoiceDsp::UsPhase1 + osc] / 4294967296.0; };
        const double from = phase();
        const double begin = time;
        run(seconds);
        const double span = time - begin;
        const double rough = voice(v, l).frequency[osc] * span;
        const double part = phase() - from;
        return (part + std::round(rough - part)) / span;
    }

    double fs;
    int groupSize = 0; ///< see Layer::groupSize
    EngineSettings settings;
    EnginePatch patch = EnginePatch::init();
    std::unique_ptr<Engine> engine = std::make_unique<Engine>();
    Transport transport;
    std::vector<Event> events;
    std::vector<float> left, right;
    std::array<std::array<std::unique_ptr<Tap>, numVoices>, numLayers> taps;
    double time = 0;
    bool started = false;
};

// ---- Measuring ------------------------------------------------------------------------------------

inline double decibels(double x) { return 20.0 * std::log10(std::max(1.0e-15, x)); }
inline double cents(double a, double b) { return 1200.0 * std::log2(a / b); }

inline double peak(const std::vector<float>& x, size_t from = 0, size_t to = SIZE_MAX)
{
    double p = 0;
    for (size_t i = from; i < std::min(to, x.size()); ++i)
        p = std::max(p, static_cast<double>(std::abs(x[i])));
    return p;
}
inline double rms(const std::vector<float>& x, size_t from = 0, size_t to = SIZE_MAX)
{
    double sum = 0;
    const size_t end = std::min(to, x.size());
    for (size_t i = from; i < end; ++i)
        sum += static_cast<double>(x[i]) * static_cast<double>(x[i]);
    return end > from ? std::sqrt(sum / static_cast<double>(end - from)) : 0;
}
inline double largestStep(const std::vector<float>& x, size_t from = 1, size_t to = SIZE_MAX)
{
    double p = 0;
    for (size_t i = std::max<size_t>(1, from); i < std::min(to, x.size()); ++i)
        p = std::max(p, static_cast<double>(std::abs(x[i] - x[i - 1])));
    return p;
}
inline bool allFinite(const std::vector<float>& x)
{
    return std::all_of(x.begin(), x.end(), [](float v) { return std::isfinite(v); });
}

/** Amplitude of one frequency, Hann window. */
inline double toneLevel(const std::vector<float>& x, double frequency, double rate, size_t from = 0,
                        size_t to = SIZE_MAX)
{
    const size_t end = std::min(to, x.size());
    const auto n = static_cast<double>(end - from);
    std::complex<double> sum = 0;
    double weight = 0;
    const double w = 2.0 * std::numbers::pi * frequency / rate;
    for (size_t i = from; i < end; ++i)
    {
        const auto t = static_cast<double>(i - from);
        const double hann = 0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * (t + 0.5) / n);
        sum += static_cast<double>(x[i]) * hann * std::polar(1.0, -w * t);
        weight += hann;
    }
    return 2.0 * std::abs(sum) / weight;
}

/** Magnitude spectrum with a four-term Blackman-Harris window, scaled so that a sine reads its amplitude. */
inline std::vector<double> spectrum(const std::vector<float>& x, size_t from, size_t size)
{
    std::vector<std::complex<double>> a(size);
    double weight = 0;
    for (size_t i = 0; i < size; ++i)
    {
        const double t = 2.0 * std::numbers::pi * static_cast<double>(i) / static_cast<double>(size);
        const double w = 0.35875 - 0.48829 * std::cos(t) + 0.14128 * std::cos(2 * t) - 0.01168 * std::cos(3 * t);
        weight += w;
        a[i] = w * static_cast<double>(from + i < x.size() ? x[from + i] : 0.0f);
    }
    for (size_t i = 1, j = 0; i < size; ++i)
    {
        size_t bit = size >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j)
            std::swap(a[i], a[j]);
    }
    for (size_t len = 2; len <= size; len <<= 1)
    {
        std::vector<std::complex<double>> roots(len / 2);
        for (size_t k = 0; k < len / 2; ++k)
            roots[k] = std::polar(1.0, -2.0 * std::numbers::pi * static_cast<double>(k) / static_cast<double>(len));
        for (size_t i = 0; i < size; i += len)
            for (size_t k = 0; k < len / 2; ++k)
            {
                const auto u = a[i + k], v = a[i + k + len / 2] * roots[k];
                a[i + k] = u + v;
                a[i + k + len / 2] = u - v;
            }
    }
    std::vector<double> m(size / 2);
    for (size_t i = 0; i < m.size(); ++i)
        m[i] = 2.0 * std::abs(a[i]) / weight;
    return m;
}

/** Frequency of the strongest component, by parabolic interpolation of the log spectrum. */
inline double strongest(const std::vector<float>& x, double rate, size_t from, size_t size)
{
    const auto m = spectrum(x, from, size);
    size_t best = 2;
    for (size_t i = 2; i + 1 < m.size(); ++i)
        if (m[i] > m[best])
            best = i;
    const double a = std::log(m[best - 1] + 1e-30), b = std::log(m[best] + 1e-30), c = std::log(m[best + 1] + 1e-30);
    const double shift = 0.5 * (a - c) / (a - 2 * b + c);
    return (static_cast<double>(best) + shift) * rate / static_cast<double>(size);
}

inline double correlation(const std::vector<float>& a, const std::vector<float>& b, size_t from = 0)
{
    double ab = 0, aa = 0, bb = 0;
    for (size_t i = from; i < a.size(); ++i)
    {
        const double x = static_cast<double>(a[i]), y = static_cast<double>(b[i]);
        ab += x * y;
        aa += x * x;
        bb += y * y;
    }
    return ab / std::sqrt(aa * bb + 1e-30);
}

/** Brings an oversampled mono signal to the host rate with the engine's own decimator. */
inline std::vector<float> decimate(const std::vector<float>& x, int oversampling)
{
    Decimator d;
    std::vector<float> out;
    const size_t frames = 16;
    const size_t chunk = frames * static_cast<size_t>(oversampling);
    std::vector<float> in(2 * chunk), stereo(2 * frames);
    for (size_t i = 0; i + chunk <= x.size(); i += chunk)
    {
        for (size_t k = 0; k < chunk; ++k)
            in[2 * k] = in[2 * k + 1] = x[i + k];
        d.process(in.data(), stereo.data(), static_cast<int>(frames), oversampling);
        for (size_t k = 0; k < frames; ++k)
            out.push_back(stereo[2 * k]);
    }
    return out;
}

/** Largest component below `limit` that is no harmonic of f0, relative to the fundamental, in dB. */
inline double aliasLevel(const std::vector<float>& x, double f0, double rate, double limit, size_t from,
                         double* where = nullptr)
{
    const size_t size = 65536;
    const auto m = spectrum(x, from, size);
    const double bin = rate / static_cast<double>(size);
    const auto at = [&](double f) { return m[static_cast<size_t>(std::lround(f / bin))]; };
    double worst = 0;
    for (size_t i = 8; static_cast<double>(i) * bin < limit; ++i)
    {
        const double f = static_cast<double>(i) * bin;
        const double distance = std::abs(f / f0 - std::round(f / f0)) * f0 / bin;
        if (distance > 7 && m[i] > worst)
        {
            worst = m[i];
            if (where != nullptr)
                *where = f;
        }
    }
    double fundamental = 0;
    for (int d = -2; d <= 2; ++d)
        fundamental = std::max(fundamental, at(f0 + d * bin));
    return decibels(worst / fundamental);
}

} // namespace polysub::test
