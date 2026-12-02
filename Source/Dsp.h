#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace colors
{
constexpr size_t presetCount = 50;
constexpr float tau = 6.28318530718f;
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float soft(float x) { return x / std::sqrt(1.0f + x * x); }

class Line
{
public:
    void prepare(int capacity) { data.resize(static_cast<size_t>(capacity)); reset(); }
    void reset() { position = 0; available = 0; }
    float read(float delay) const
    {
        delay = std::clamp(delay, 1.0f, float(data.size() - 2));
        const auto whole = int(delay);
        return lerp(at(whole), at(whole + 1), delay - float(whole));
    }
    void push(float value)
    {
        data[static_cast<size_t>(position)] = value;
        if (++position == int(data.size())) position = 0;
        available = std::min(available + 1, int(data.size()));
    }
private:
    float at(int delay) const
    {
        if (delay > available) return 0.0f;
        const int index = position - delay;
        return data[static_cast<size_t>(index < 0 ? index + int(data.size()) : index)];
    }
    std::vector<float> data;
    int position = 0, available = 0;
};

struct Room
{
    std::array<Line, 4> lines;
    std::array<float, 4> damped {};
    void prepare(float rate)
    {
        for (auto& line : lines) line.prepare(int(rate * 0.13f) + 4);
    }
    void reset()
    {
        for (auto& line : lines) line.reset();
        damped.fill(0.0f);
    }
    float process(float x, float rate, float size, float damping, float feedback, int channel)
    {
        constexpr std::array<float, 4> times { 0.0297f, 0.0371f, 0.0437f, 0.0533f };
        float sum = 0.0f;
        for (size_t i = 0; i < lines.size(); ++i)
        {
            const float tap = lines[i].read(rate * (times[i] * size + channel * (0.0017f + 0.0006f * float(i))));
            damped[i] += damping * (tap - damped[i]);
            sum += damped[i];
        }
        // Householder feedback matrix with bounded injection and decay.
        for (size_t i = 0; i < lines.size(); ++i)
            lines[i].push(0.37f * x + feedback * (damped[i] - 0.5f * sum));
        return 0.52f * (damped[0] - damped[1] + damped[2] - damped[3]);
    }
};

class Voice
{
    struct Lane
    {
        Line main, echo;
        Room room;
        std::array<float, 4> allpass {};
        float tone = 0, body = 0, envelope = 0, feedback = 0, hold = 0, clock = 1;
    };
public:
    void prepare(double sampleRate)
    {
        rate = float(sampleRate);
        toneCoeff = coefficient(3500);
        bodyCoeff = coefficient(380);
        darkCoeff = coefficient(1600);
        airCoeff = coefficient(7100);
        attack = coefficient(80);
        release = coefficient(5);
        for (auto& lane : lanes)
        {
            lane.main.prepare(int(rate * 0.09f) + 4);
            lane.echo.prepare(int(rate * 0.42f) + 4);
            lane.room.prepare(rate);
        }
        reset(0);
    }
    void reset(int preset)
    {
        color = preset;
        phase = pitchPhase = 0;
        for (auto& lane : lanes)
        {
            lane.main.reset();
            lane.echo.reset();
            lane.room.reset();
            lane.allpass.fill(0);
            lane.tone = lane.body = lane.envelope = lane.feedback = lane.hold = 0;
            lane.clock = 1;
        }
    }
    void process(const float* input, float* output, int count, float a)
    {
        constexpr std::array<float, presetCount> modulation {
            .34f, .22f, 0, .29f, .76f, 0, 0, .23f, .31f, 0, 0, 37, .41f, .73f,
            2.7f, .38f, 0, 0, .84f, .27f,
            0, 2.1f, 0, .42f, 0, 0, .25f, 0, 0, 0,
            .63f, .67f, 0, 0, .38f, 0, 0, .36f, .62f, 0,
            0, .82f, 4.2f, 0, .85f, 0, .56f, 5.1f, 8.4f, 0
        };
        const float wave = std::sin(tau * phase);
        advance(phase, modulation[static_cast<size_t>(color)] / rate);
        float ratio = 1.0f;
        if (color == 4) ratio = lerp(1.12246f, 1.49831f, a);
        if (color == 7) ratio = .74915f;
        if (color == 8) ratio = 2.0f;
        if (color == 12) ratio = 1.019f;
        if (color == 14) ratio = 1.08f + .13f * wave * a;
        if (color == 26 || color == 40) ratio = .5f;
        if (color == 29 || color == 49) ratio = -1.0f;
        if (color == 34) ratio = .793701f;
        if (color == 38) ratio = 1.33484f;
        if (ratio != 1.0f) advance(pitchPhase, (1.0f - ratio) / (rate * .048f));

        const float curved = a * (0.7f + 0.3f * a);
        std::array<float, 2> indigoTaps {};
        if (color == 19)
            for (int ch = 0; ch < count; ++ch)
                indigoTaps[static_cast<size_t>(ch)] = lanes[static_cast<size_t>(ch)].echo.read(rate * (ch == 0 ? .163f : .192f));

        for (int ch = 0; ch < count; ++ch)
        {
            auto& lane = lanes[static_cast<size_t>(ch)];
            const float x = input[ch];
            const float side = count == 2 ? 0.5f * (x - input[1 - ch]) : 0.0f;
            const float lfo = ch == 0 ? wave : -wave;
            float y = x;
            switch (color)
            {
                case 0:
                {
                    const float chorus = tap(lane, x, .016f + .005f * lfo * a);
                    const float hall = lane.room.process(x + .27f * chorus, rate, 1.55f, .34f, .68f + .10f * a, ch);
                    y += curved * (.32f * (chorus - .44f * x) + .76f * hall + .19f * side);
                    break;
                }
                case 1:
                {
                    const float dark = low(lane.tone, x, darkCoeff);
                    const float repeat = echo(lane, dark, ch == 0 ? .183f : .233f, .27f);
                    const float room = lane.room.process(dark + .34f * repeat, rate, 1.36f, .15f, .72f, ch);
                    y += a * (.25f * (dark - x) + .28f * repeat + .65f * room);
                    break;
                }
                case 2:
                {
                    const float compressed = compress(lane, x, .21f, 1.45f * a);
                    const float drive = 1.0f + 4.2f * curved;
                    const float dirty = soft(compressed * drive) / (1.0f + .53f * (drive - 1.0f));
                    y = lerp(x, dirty, a * (1.23f - .23f * a));
                    break;
                }
                case 3:
                {
                    const float sweep = .24f + lfo * (.20f + .32f * a);
                    float phased = x;
                    for (auto& state : lane.allpass)
                    {
                        const float next = state - sweep * phased;
                        state = phased + sweep * next;
                        phased = next;
                    }
                    const float flange = tap(lane, x + .57f * a * lane.feedback, .0028f + .0022f * lfo);
                    lane.feedback = soft(flange);
                    y += curved * (.42f * phased + .42f * flange - .29f * x);
                    break;
                }
                case 4:
                {
                    const float layer = pitch(lane, x);
                    const float chorus = lane.main.read(rate * (.018f + .004f * lfo));
                    y += a * (.20f * (x - low(lane.tone, x, toneCoeff)) + .36f * curved * layer
                              + .19f * chorus - .08f * x);
                    break;
                }
                case 5:
                {
                    const float body = low(lane.body, x, bodyCoeff);
                    y = lerp(x, tape(x + .19f * body, 1.1f + 2.5f * a), a * (1.15f - .15f * a));
                    break;
                }
                case 6:
                    y = compress(lane, x, .33f, .47f * a) +
                        a * (1.15f - .15f * a) * .59f * (x - low(lane.tone, x, toneCoeff));
                    break;
                case 7:
                {
                    const float dark = low(lane.tone, x, darkCoeff);
                    const float layer = pitch(lane, dark);
                    const float room = lane.room.process(dark + .33f * layer, rate, 1.24f, .10f, .69f, ch);
                    y = lerp(x, tape(.38f * x + .62f * dark, 1.4f + a * 2.4f), a * .83f)
                        + curved * (.42f * layer + .51f * room);
                    break;
                }
                case 8:
                {
                    const float layer = pitch(lane, x);
                    const float shimmer = lane.room.process(.39f * x + .61f * layer, rate, 1.82f, .59f, .81f, ch);
                    y += a * .47f * (x - low(lane.tone, x, airCoeff)) +
                        curved * (1.22f * shimmer + .17f * side);
                    break;
                }
                case 9:
                {
                    const float loFi = x - side * .91f * a;
                    const float resolution = std::exp2(11.0f - 7.0f * a);
                    const float speed = lerp(44000.0f, 3300.0f, curved);
                    if (lane.clock >= 1.0f)
                    {
                        lane.clock -= 1.0f;
                        lane.hold = std::round(loFi * resolution) / resolution;
                    }
                    lane.clock += std::min(1.0f, speed / rate);
                    y = lerp(x, lane.hold, a * (1.35f - .35f * a));
                    break;
                }
                case 10:
                {
                    const float smooth = compress(lane, x, .24f, .78f * a);
                    const float sheen = x - low(lane.tone, x, airCoeff);
                    const float drive = 1.0f + .81f * a;
                    const float biased = (soft(drive * smooth + .13f) - soft(.13f)) / drive;
                    y = lerp(x, 1.17f * biased + .42f * sheen, a * (1.22f - .22f * a));
                    break;
                }
                case 11:
                {
                    constexpr std::array<float, 3> periods { .00273f, .00187f, .00129f };
                    float metal = 0;
                    for (size_t i = 0; i < periods.size(); ++i)
                        metal += lane.main.read(rate * periods[i]);
                    metal *= .333333f;
                    lane.main.push(x + (.38f + .38f * a) * soft(metal));
                    y += curved * (.82f * (metal - .26f * x) + .31f * wave * x);
                    break;
                }
                case 12:
                {
                    const float shifted = pitch(lane, x);
                    const float repeat = echo(lane, .66f * x + .34f * shifted, ch == 0 ? .113f : .171f, .32f);
                    const float glass = lane.room.process(.54f * x + .46f * shifted, rate, .83f, .76f, .73f, ch);
                    y += curved * (.34f * shifted + .35f * repeat + .81f * glass - .11f * x);
                    break;
                }
                case 13:
                {
                    const float flutter = std::sin(tau * phase * 7.0f);
                    const float delay = .0004f + a * (.0008f + .00072f * lfo + .00021f * flutter);
                    const float wobble = tap(lane, x, delay);
                    const float filtered = low(lane.tone, wobble, toneCoeff);
                    y = lerp(x, tape(lerp(wobble, filtered, .26f + .46f * a), 1.2f + 2.1f * a), curved);
                    break;
                }
                case 14: // Magenta
                {
                    const float flick = pitch(lane, x);
                    const float slice = phase * 10.0f;
                    const float cycle = slice - std::floor(slice);
                    const float gate = std::max(0.0f, std::sin(tau * cycle));
                    const float stutter = lane.main.read(rate * (.046f + .034f * cycle));
                    const float bright = x - low(lane.tone, x, toneCoeff);
                    const float slap = echo(lane, .68f * x + .32f * bright, ch == 0 ? .072f : .089f, .13f);
                    y += a * (.22f * flick + .28f * slap + curved * gate * (.63f * stutter - .62f * x));
                    break;
                }
                case 15: // Teal
                {
                    const float filtered = low(lane.tone, x, darkCoeff);
                    const float chorus = tap(lane, filtered, .027f + a * .009f * lfo);
                    const float delay = echo(lane, .75f * filtered + .25f * chorus,
                                             .145f + .023f * ch + a * .006f * lfo, .42f);
                    y += a * (.53f * (filtered - x) + .26f * chorus + .42f * curved * delay);
                    break;
                }
                case 16: // Maroon
                {
                    const float smooth = compress(lane, x, .24f, .65f * a);
                    const float lowMid = low(lane.tone, smooth, darkCoeff) - low(lane.body, smooth, bodyCoeff);
                    const float thick = tape(lowMid, 1.0f + 2.0f * a);
                    const float room = lane.room.process(.45f * smooth + .55f * thick, rate, .57f, .19f, .48f, ch);
                    y = lerp(x, smooth + .42f * thick, a) + .71f * curved * room;
                    break;
                }
                case 17: // Peach
                {
                    const float sibilance = x - low(lane.tone, x, toneCoeff);
                    low(lane.feedback, std::abs(sibilance), attack);
                    const float deEss = (0.10f + .65f * std::min(1.0f, lane.feedback * 7.0f)) * a;
                    const float smooth = compress(lane, x - deEss * sibilance, .17f, .88f * a);
                    const float plate = lane.room.process(smooth, rate, .72f, .60f, .64f, ch);
                    y = smooth + .9f * curved * plate;
                    break;
                }
                case 18: // Lime
                {
                    low(lane.envelope, std::abs(x), std::abs(x) > lane.envelope ? attack : release);
                    const float sweep = std::min(1.0f, lane.envelope * 3.6f);
                    const float formant1 = coefficient(440 + 520 * sweep);
                    const float formant2 = coefficient(1090 + 1570 * sweep);
                    const float lower = low(lane.body, x, formant1);
                    const float upper = low(lane.tone, x, formant2);
                    const float vowel = upper - lower;
                    const float animated = vowel + .42f * (vowel - low(lane.feedback, vowel, bodyCoeff));
                    const float repeat = echo(lane, animated, ch == 0 ? .058f : .082f, .26f);
                    y += a * (.77f * animated - .20f * x + .51f * curved * repeat);
                    break;
                }
                case 19: // Indigo
                {
                    const float diffuse = tap(lane, x, .034f + .003f * lfo);
                    const float delay = indigoTaps[static_cast<size_t>(ch)];
                    const float opposite = count == 2 ? indigoTaps[static_cast<size_t>(1 - ch)] : delay;
                    lane.echo.push(.76f * x + .24f * diffuse + .42f * soft(opposite));
                    const float swell = lane.room.process(delay + .28f * diffuse, rate, 1.65f, .3f, .79f, ch);
                    y += curved * (.53f * delay + 1.01f * swell + .16f * side);
                    break;
                }
                case 20: // Coral
                {
                    const float fast = low(lane.envelope, std::abs(x), attack);
                    const float slow = low(lane.body, std::abs(x), release);
                    const float transient = std::min(.26f, std::max(0.0f, fast - slow));
                    const float crisp = x + .38f * (x - low(lane.tone, x, toneCoeff));
                    const float room = lane.room.process(crisp, rate, .48f, .65f, .46f, ch);
                    y += a * (1.8f * transient * crisp + .13f * (crisp - x) + .79f * curved * room);
                    break;
                }
                case 21: // Lavender
                {
                    const float vibrato = tap(lane, x, .010f + .0017f * a * lfo);
                    const float room = lane.room.process(vibrato, rate, 1.14f, .41f, .65f, ch);
                    y += a * (.37f * (vibrato - .67f * x) + .75f * curved * room + .12f * side);
                    break;
                }
                case 22: // Mint
                {
                    const float cleaned = x - .45f * low(lane.body, x, bodyCoeff);
                    const float slap = echo(lane, cleaned, ch == 0 ? .062f : .083f, .10f);
                    y += a * (.56f * (cleaned - x) + .46f * slap + .20f * side);
                    break;
                }
                case 23: // Amber
                {
                    const float smooth = compress(lane, x, .18f, .95f * a);
                    const float warm = low(lane.tone, tape(smooth, 1.0f + 1.2f * a), darkCoeff);
                    const float repeat = echo(lane, warm, .126f + .004f * lfo, .31f);
                    y = lerp(x, smooth, a) + curved * (.58f * repeat + .14f * warm);
                    break;
                }
                case 24: // Crimson
                {
                    const float bass = low(lane.body, x, bodyCoeff);
                    const float upper = x - bass;
                    const float fuzz = soft(upper * (1.0f + 9.0f * a)) * .65f;
                    y = lerp(x, bass + fuzz, a) + .08f * curved * bass;
                    break;
                }
                case 25: // Olive
                {
                    const float middle = low(lane.tone, x, darkCoeff) - low(lane.body, x, bodyCoeff);
                    const float radio = tape(middle, 1.0f + 5.0f * a);
                    y = lerp(x, .45f * x + .88f * radio, a);
                    break;
                }
                case 26: // Navy
                {
                    const float dark = low(lane.tone, x, darkCoeff);
                    const float octave = pitch(lane, dark);
                    const float trail = echo(lane, dark + .49f * octave, .205f + .009f * lfo, .50f);
                    y = lerp(x, dark, .38f * a) + curved * (.41f * octave + .51f * trail);
                    break;
                }
                case 27: // Ivory
                {
                    const float smooth = compress(lane, x, .12f, 1.50f * a);
                    const float reflection = echo(lane, low(lane.tone, smooth, toneCoeff),
                                                  ch == 0 ? .019f : .027f, .18f);
                    y = lerp(x, smooth, a) + .39f * curved * reflection;
                    break;
                }
                case 28: // Copper
                {
                    const float mid = low(lane.tone, x, toneCoeff) - low(lane.body, x, bodyCoeff);
                    const float grit = tape(mid, 1.0f + 3.4f * a);
                    const float chamber = lane.room.process(grit, rate, .89f, .58f, .59f, ch);
                    y += a * (.45f * grit + .60f * curved * chamber);
                    break;
                }
                case 29: // Violet
                {
                    const float backward = pitch(lane, x);
                    const float dark = low(lane.tone, backward, darkCoeff);
                    const float tail = lane.room.process(dark, rate, 1.47f, .20f, .79f, ch);
                    y = lerp(x, .78f * x + .52f * dark + .89f * tail, curved);
                    break;
                }
                case 30: // Turquoise
                {
                    const float comb = tap(lane, x + .46f * a * lane.feedback, .0047f + .0024f * lfo);
                    lane.feedback = soft(comb);
                    const float repeat = echo(lane, x - .45f * comb, ch == 0 ? .092f : .121f, .33f);
                    y += a * (.38f * (comb - .44f * x) + .54f * curved * repeat);
                    break;
                }
                case 31: // Rose
                {
                    const float smooth = compress(lane, x, .25f, .47f * a);
                    const float doubleTrack = tap(lane, smooth, .013f + .0021f * lfo);
                    const float plate = lane.room.process(smooth, rate, 1.26f, .70f, .69f, ch);
                    y = smooth + a * (.17f * doubleTrack + .18f * side + .71f * curved * plate);
                    break;
                }
                case 32: // Mustard
                {
                    const float mid = low(lane.tone, x, darkCoeff);
                    const float drive = tape(x + .45f * mid, 1.0f + 3.0f * a);
                    const float room = lane.room.process(mid, rate, .41f, .18f, .54f, ch);
                    y = lerp(x, drive, .76f * a) + .74f * curved * room;
                    break;
                }
                case 33: // Slate
                {
                    const float crushed = compress(lane, x, .09f, 3.1f * a);
                    const float slap = echo(lane, low(lane.tone, crushed, darkCoeff), .047f, .06f);
                    y = lerp(x, crushed + .38f * slap, a);
                    break;
                }
                case 34: // Plum
                {
                    const float harmony = pitch(lane, x);
                    const float doubleTrack = lane.main.read(rate * (.019f + .003f * lfo));
                    y += a * (.60f * curved * harmony + .29f * doubleTrack - .17f * x);
                    break;
                }
                case 35: // Sage
                {
                    const float body = low(lane.tone, x, darkCoeff) - low(lane.body, x, bodyCoeff);
                    const float room = lane.room.process(x - .65f * body, rate, .81f, .29f, .55f, ch);
                    y += a * (-.52f * body + .79f * curved * room);
                    break;
                }
                case 36: // Ruby
                {
                    const float squared = x * x;
                    const float octave = squared - low(lane.body, squared, bodyCoeff);
                    const float edge = x - low(lane.tone, x, darkCoeff);
                    y = lerp(x, .73f * x + .40f * soft(5.5f * a * (edge + 2.8f * octave)), a);
                    break;
                }
                case 37: // Azure
                {
                    const float first = lane.echo.read(rate * (.084f + .003f * lfo));
                    const float second = echo(lane, x, ch == 0 ? .173f : .216f, .39f);
                    y += a * (.30f * first + .54f * curved * second);
                    break;
                }
                case 38: // Lilac
                {
                    const float harmony = pitch(lane, x);
                    const float chorus = lane.main.read(rate * (.026f + .005f * lfo));
                    const float chamber = lane.room.process(.62f * chorus + .38f * harmony, rate, .94f, .51f, .60f, ch);
                    y += curved * (.61f * harmony + .23f * chorus + .70f * chamber);
                    break;
                }
                case 39: // Sand
                {
                    const float worn = low(lane.tone, x, toneCoeff);
                    const float clip = tape(.43f * x + .57f * worn, 1.0f + 2.4f * a);
                    const float slap = echo(lane, worn, .032f, .11f);
                    y = lerp(x, clip + .28f * slap, a);
                    break;
                }
                case 40: // Charcoal
                {
                    const float bass = low(lane.body, x, bodyCoeff);
                    const float octave = pitch(lane, bass);
                    const float dark = low(lane.tone, x, darkCoeff);
                    y += a * (.35f * (tape(dark, 1.0f + 4.0f * a) - x) + .42f * curved * octave);
                    break;
                }
                case 41: // Jade
                {
                    const float upper = lerp(darkCoeff, toneCoeff, .5f + .45f * lfo);
                    const float lower = lerp(bodyCoeff, darkCoeff, .4f + .26f * lfo);
                    const float vowel = low(lane.tone, x, upper) - low(lane.body, x, lower);
                    const float resonant = echo(lane, vowel, .029f + .008f * lfo, .57f);
                    y += a * (.87f * vowel - .20f * x + .47f * curved * resonant);
                    break;
                }
                case 42: // Fuchsia
                {
                    const float bright = x - low(lane.tone, x, toneCoeff);
                    const float repeat = echo(lane, .63f * x + .37f * bright, .105f, .23f);
                    const float tremolo = .50f + .50f * lfo;
                    y = x * (1.0f - .62f * a * tremolo) + .68f * curved * repeat;
                    break;
                }
                case 43: // Ochre
                {
                    const float smoothed = compress(lane, x, .11f, 1.4f * a);
                    const float speaker = low(lane.tone, smoothed, darkCoeff);
                    y = lerp(x, tape(.46f * smoothed + .61f * speaker, 1.0f + 3.6f * a), a);
                    break;
                }
                case 44: // Periwinkle
                {
                    const float doubling = tap(lane, x, .021f + .0065f * lfo);
                    const float air = x - low(lane.tone, x, airCoeff);
                    const float room = lane.room.process(.58f * doubling + .42f * air, rate, 1.32f, .78f, .76f, ch);
                    y += a * (.43f * doubling - .18f * x + .91f * curved * room + .15f * air);
                    break;
                }
                case 45: // Burgundy
                {
                    const float dense = compress(lane, x, .13f, 2.5f * a);
                    const float soaked = low(lane.tone, dense, toneCoeff);
                    const float plate = lane.room.process(soaked, rate, 1.40f, .20f, .76f, ch);
                    y = lerp(x, dense + .22f * soaked, a) + 1.04f * curved * plate;
                    break;
                }
                case 46: // Aquamarine
                {
                    const float flange = tap(lane, x, .0022f + .0016f * lfo);
                    const float clear = x - low(lane.tone, x, airCoeff);
                    const float scatter = echo(lane, .64f * flange + .36f * clear,
                                               ch == 0 ? .141f : .187f, .34f);
                    y += a * (.24f * (flange - .44f * x) + .37f * clear + .62f * curved * scatter);
                    break;
                }
                case 47: // Sepia
                {
                    const float flutter = tap(lane, x, .00072f + .00052f * lfo * a);
                    const float radio = low(lane.tone, flutter, darkCoeff) - .45f * low(lane.body, flutter, bodyCoeff);
                    y = lerp(x, .35f * x + .83f * tape(radio, 1.0f + 2.6f * a), a);
                    break;
                }
                case 48: // Neon Yellow
                {
                    const float gate = .50f + .50f * wave;
                    const float fizz = x - low(lane.tone, x, toneCoeff);
                    const float reflection = echo(lane, fizz, ch == 0 ? .041f : .055f, .29f);
                    y = x * (1.0f - .78f * curved * gate * gate) + a * (.48f * fizz + .52f * reflection);
                    break;
                }
                case 49: // Obsidian
                {
                    const float dark = low(lane.tone, x, darkCoeff);
                    const float reverse = pitch(lane, dark);
                    const float hollow = echo(lane, reverse, .184f, .58f);
                    y = lerp(x, tape(.39f * x + .61f * dark, 1.0f + 2.8f * a), .77f * a)
                        + curved * (.36f * reverse + .62f * hollow);
                    break;
                }
            }
            // Leave dry signals untouched and limit only additional peaks created by processing.
            const float ceiling = std::max(1.0f, std::abs(x));
            const float level = std::abs(y);
            if (level > ceiling * .87f && level > std::abs(x))
            {
                const float knee = std::max(ceiling * .87f, std::abs(x));
                const float span = ceiling - knee;
                const float excess = level - knee;
                y = std::copysign(knee + span * excess / (span + excess), y);
            }
            output[ch] = y;
        }
    }
private:
    float coefficient(float frequency) const { return 1.0f - std::exp(-tau * frequency / rate); }
    static void advance(float& position, float step)
    {
        position += step;
        if (position >= 1) position -= 1;
        if (position < 0) position += 1;
    }
    static float low(float& state, float x, float coeff) { return state += coeff * (x - state); }
    static float tape(float x, float drive)
    {
        return soft(drive * x) / (1 + .62f * (drive - 1));
    }
    float compress(Lane& lane, float x, float threshold, float strength) const
    {
        const float peak = std::abs(x);
        low(lane.envelope, peak, peak > lane.envelope ? attack : release);
        const float over = std::max(0.0f, lane.envelope - threshold);
        return x * (1.0f + .14f * strength) / (1.0f + strength * over);
    }
    float tap(Lane& lane, float x, float delay)
    {
        const float value = lane.main.read(rate * delay);
        lane.main.push(x);
        return value;
    }
    float echo(Lane& lane, float x, float delay, float feedback)
    {
        const float value = lane.echo.read(rate * delay);
        lane.echo.push(x + feedback * soft(value));
        return value;
    }
    float pitch(Lane& lane, float x)
    {
        const float other = pitchPhase < .5f ? pitchPhase + .5f : pitchPhase - .5f;
        const float weight = 1.0f - std::abs(2.0f * pitchPhase - 1.0f);
        const float value = lerp(lane.main.read(rate * (.003f + .048f * other)),
                                 lane.main.read(rate * (.003f + .048f * pitchPhase)), weight);
        lane.main.push(x);
        return value;
    }

    std::array<Lane, 2> lanes;
    float rate = 44100, phase = 0, pitchPhase = 0;
    float toneCoeff = 0, bodyCoeff = 0, darkCoeff = 0, airCoeff = 0, attack = 0, release = 0;
    int color = 0;
};
}



