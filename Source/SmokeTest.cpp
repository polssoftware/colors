#include "Plugin.cpp"
#include <iostream>
#include <stdexcept>

namespace
{
void check(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

void set(Processor& p, const char* name, float value)
{
    auto& parameter = *p.state.getParameter(name);
    parameter.setValueNotifyingHost(parameter.convertTo0to1(value));
}

void testAudio(double rate, int channelCount)
{
    Processor p;
    const auto layout = channelCount == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo();
    check(p.setBusesLayout({ { layout }, { layout } }), "Bus layout rejected");
    p.prepareToPlay(rate, 1024);
    check(p.getLatencySamples() == 0, "Expected zero reported latency");
    juce::MidiBuffer midi;
    const auto source = [rate](int sample, int ch, float gain)
    {
        const float phase = float(sample / rate) * colors::tau;
        return gain * (.64f * std::sin(163.0f * phase + .31f * ch) +
                       .23f * std::sin(1471.0f * phase) + .13f * std::sin(7123.0f * phase));
    };
    std::vector<std::vector<float>> rendered(names.size());
    for (int preset = 0; preset < int(names.size()); ++preset)
    {
        set(p, "color", float(preset));
        for (float amount : {0.0f, 25.0f, 50.0f, 100.0f})
        {
            set(p, "intensity", amount);
            p.prepareToPlay(rate, 1024);
            double delta = 0, reference = 0, energy = 0;
            int frame = 0, block = 0;
            while (frame < int(rate * .52))
            {
                constexpr std::array<int, 5> sizes { 1024, 61, 511, 1, 293 };
                const int size = sizes[static_cast<size_t>(block++) % sizes.size()];
                juce::AudioBuffer<float> audio(channelCount, size);
                for (int ch = 0; ch < channelCount; ++ch)
                    for (int i = 0; i < size; ++i)
                        audio.setSample(ch, i, source(frame + i, ch, .45f));
                p.processBlock(audio, midi);
                for (int ch = 0; ch < channelCount; ++ch)
                    for (int i = 0; i < size; ++i)
                    {
                        const float x = source(frame + i, ch, .45f), y = audio.getSample(ch, i);
                        check(std::isfinite(y) && std::abs(y) <= 1.0f, "Unbounded output");
                        if (amount == 0) check(x == y, "0% must pass audio through exactly");
                        if (frame + i < rate * .28) continue;
                        delta += (x - y) * (x - y);
                        reference += x * x;
                        energy += y * y;
                        if (amount == 50 && ch == 0 && frame + i < int(rate * .48))
                            rendered[static_cast<size_t>(preset)].push_back(y);
                    }
                frame += size;
            }
            if (amount > 0)
            {
                check(delta / reference > 0.0001, "Preset output too close to dry");
                if (amount <= 50 && (energy / reference <= .46 || energy / reference >= 2.20))
                {
                    std::cerr << names[static_cast<size_t>(preset)] << " at " << amount << "%, " << rate << " Hz: RMS ratio " << std::sqrt(energy / reference) << std::endl;
                    check(false, "Moderate intensity gain jump");
                }
            }
        }
    }
    for (size_t i = 0; i < rendered.size(); ++i)
        for (size_t j = i + 1; j < rendered.size(); ++j)
        {
            double difference = 0;
            for (size_t sample = 0; sample < rendered[i].size(); ++sample)
            {
                const float d = rendered[i][sample] - rendered[j][sample];
                difference += d * d;
            }
            check(difference / rendered[i].size() > 1e-6, "Presets produced nearly identical output");
        }

    set(p, "color", 0);
    p.prepareToPlay(rate, 256);
    float last = .23f;
    const int bypassBlock = 5 * int(names.size());
    for (int block = 0; block < bypassBlock + 30; ++block)
    {
        constexpr int size = 256;
        if (block % 5 == 0) set(p, "color", float((block / 5) % int(names.size())));
        if (block == bypassBlock) set(p, "bypass", 1);
        juce::AudioBuffer<float> audio(channelCount, size);
        for (int ch = 0; ch < channelCount; ++ch)
            for (int i = 0; i < size; ++i) audio.setSample(ch, i, .23f);
        p.processBlock(audio, midi);
        for (int i = 0; i < size; ++i)
        {
            const float value = audio.getSample(0, i);
            check(std::isfinite(value) && std::abs(value - last) < .12f, "Discontinuity during preset or bypass transition");
            if (block >= bypassBlock + 15) check(value == .23f, "Bypass did not reach exact dry");
            last = value;
        }
    }
}

void testPresetDescriptions()
{
    juce::ComboBox menu;
    for (size_t i = 0; i < names.size(); ++i)
    {
        PresetRow row(menu, i);
        check(&row.menu == &menu && row.preset == i && descriptions[i][0] != 0, "Missing preset description");
        int width = 0, height = 0;
        row.getIdealSize(width, height);
        check(width <= 156 && height >= 20, "Unexpected preset row size");
    }
}

void testStateAndEditor()
{
    Processor p;
    check(p.getParameters().size() == 3, "Unexpected parameter count");
    check(p.state.getRawParameterValue("color")->load() == 0, "Default color must be Purple");
    check(p.state.getRawParameterValue("intensity")->load() == 0, "Default amount must be zero");
    set(p, "color", 12);
    set(p, "intensity", 53.5f);
    set(p, "bypass", 1);
    juce::MemoryBlock state;
    p.getStateInformation(state);
    Processor restored;
    restored.setStateInformation(state.getData(), int(state.getSize()));
    check(restored.state.getRawParameterValue("color")->load() == 12, "Color was not restored");
    check(std::abs(restored.state.getRawParameterValue("intensity")->load() - 53.5f) < .01f, "Intensity was not restored");
    check(restored.state.getRawParameterValue("bypass")->load() == 1, "Bypass was not restored");
    std::unique_ptr<juce::AudioProcessorEditor> editor(restored.createEditor());
    check(editor->getWidth() == 320 && editor->getHeight() == 360, "Unexpected default size");
    check(editor->isResizable(), "Editor is not resizable");
    const auto findArrow = [&](const juce::String& name)
    {
        for (auto* child : editor->getChildren())
            for (auto* control : child->getChildren())
                if (control->getName() == name)
                    return dynamic_cast<PresetArrow*>(control);
        return static_cast<PresetArrow*>(nullptr);
    };
    auto* previous = findArrow("Previous preset");
    auto* next = findArrow("Next preset");
    check(previous && next, "Preset navigation arrows are missing");
    set(restored, "color", 0);
    previous->onClick();
    check(restored.state.getRawParameterValue("color")->load() == float(names.size() - 1),
          "Previous preset did not wrap");
    next->onClick();
    check(restored.state.getRawParameterValue("color")->load() == 0, "Next preset did not wrap");
    check(std::abs(restored.state.getRawParameterValue("intensity")->load() - 53.5f) < .01f,
          "Preset navigation changed intensity");
    const auto& children = editor->getChildren();
    check(std::any_of(children.begin(), children.end(), [](auto* child)
    {
        return dynamic_cast<juce::ResizableCornerComponent*>(child) != nullptr;
    }), "Editor has no corner resize handle");
    editor->getConstrainer()->setBoundsForComponent(editor.get(), {0, 0, 480, 540}, false, false, true, true);
    check(editor->getWidth() == 480 && editor->getHeight() == 540, "Editor resize failed");
    editor->setSize(320, 360);
    const auto image = editor->createComponentSnapshot(editor->getLocalBounds(), true, 2);
    check(image.isValid() && image.getWidth() == 640, "High-DPI editor snapshot failed");
}
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    try
    {
        testStateAndEditor();
        testPresetDescriptions();
        for (double rate : {44100.0, 48000.0, 96000.0, 192000.0})
            for (int channels : {1, 2})
                testAudio(rate, channels);
        std::cout << "Colors smoke tests passed.\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}



