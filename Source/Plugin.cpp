#include <juce_audio_processors/juce_audio_processors.h>
#include "Dsp.h"

namespace
{
constexpr std::array<const char*, colors::presetCount> names {
    "Purple", "Blue", "Red", "Green", "Pink", "Orange", "Yellow", "Black", "White",
    "Grey", "Gold", "Silver", "Cyan", "Brown",
    "Magenta", "Teal", "Maroon", "Peach", "Lime", "Indigo",
    "Coral", "Lavender", "Mint", "Amber", "Crimson",
    "Olive", "Navy", "Ivory", "Copper", "Violet",
    "Turquoise", "Rose", "Mustard", "Slate", "Plum",
    "Sage", "Ruby", "Azure", "Lilac", "Sand",
    "Charcoal", "Jade", "Fuchsia", "Ochre", "Periwinkle",
    "Burgundy", "Aquamarine", "Sepia", "Neon Yellow", "Obsidian"
};
constexpr std::array<const char*, names.size()> descriptions {
    "Detuned chorus, lush reverb and wider stereo",
    "Dark reverb, soft delay and softened highs",
    "Saturation, distortion, compression and clipping",
    "Sweeping phaser and resonant flanger",
    "Higher-pitched layers, bright EQ and chorus",
    "Tape saturation with added low-mid warmth",
    "Brighter highs and gentle compression",
    "Dark saturation, lower-pitched layers and reverb",
    "Air enhancement, octave-up reverb and wider stereo",
    "Bitcrushing, sample-rate reduction and narrower stereo",
    "Smooth compression, tube-style saturation and silky highs",
    "Metallic resonators with subtle ring modulation",
    "Crystalline reverb, micro-pitch shift and digital delay",
    "Warm tape saturation, wow, flutter and filtering",
    "Short stutters, pitch flicks and bright slapback",
    "Low-pass filtering, slow chorus and modulated delay",
    "Low-mid harmonics, soft compression and dark room reverb",
    "Gentle de-essing, smooth leveling and short plate reverb",
    "Envelope filter, vowel resonances and short stereo delay",
    "Diffused ping-pong delay and a slow reverb swell",
    "Transient lift and a bright studio room",
    "Soft vibrato and diffused stereo reflections",
    "Clean high-pass, bright slap delay and gentle width",
    "Vintage compression and rounded tape echo",
    "Parallel fuzz with clean low-end support",
    "Narrow radio band-pass and worn-speaker saturation",
    "Octave-down undertone and deep filtered trails",
    "Soft transient taming and warm early reflections",
    "Harmonic grit, presence boost and a short chamber",
    "Reverse grains with a dark reverb tail",
    "Moving comb filters and a bright stereo echo",
    "Soft widening, gentle leveling and a bright plate",
    "Midrange drive and a compact boxy room",
    "Dry parallel compression and a tight filtered slap",
    "Lower harmony with detuned reflections",
    "Gentle low-mid cut and a subdued room",
    "Octave fuzz and focused upper-mid bite",
    "A crisp dual-tap delay with moving reflections",
    "Upward harmony, soft chorus and a light chamber",
    "Soft clipping, worn tape filtering and short reflections",
    "Subtle octave-down weight and dark parallel drive",
    "A moving vowel band with a short resonant echo",
    "Stereo tremolo and a bright digital repeat",
    "Transient softening and warm speaker breakup",
    "Detuned doubling and an airy modulated room",
    "Dense parallel leveling and a dark plate",
    "Light flanging, clear highs and a scattered echo",
    "Worn radio filtering, flutter and soft clipping",
    "Fast rhythmic gating and fizzy bright reflections",
    "Reverse grains, dark drive and a hollow echo"
};

constexpr std::array<juce::uint32, names.size()> swatches {
    0xff8038c7, 0xff2563eb, 0xffdc2626, 0xff16a34a, 0xffec4899, 0xffea580c, 0xffeab308,
    0xff121212, 0xfff5f5f5, 0xff737373, 0xffc9a227, 0xffb8bec7, 0xff06b6d4, 0xff795548,
    0xffd500a8, 0xff0f766e, 0xff800020, 0xffffb997, 0xffa3e635, 0xff4338ca,
    0xffff6f61, 0xffb89cdc, 0xff8de5bd, 0xffe89c24, 0xffaf123e, 0xff7a812c,
    0xff182a55, 0xffece2c6, 0xffad5f43, 0xff7422a9, 0xff20cbbd, 0xffd86484,
    0xffb89124, 0xff536573, 0xff61345f, 0xff9fad91, 0xffa01034, 0xff2681d6,
    0xffd4b9ec, 0xffd6b886, 0xff35373e, 0xff258668, 0xfff036ac, 0xffb67b2b,
    0xff8b91df, 0xff641c37, 0xff63e6d2, 0xff825b3e, 0xffdcfa36, 0xff211c30
};

juce::AudioProcessorValueTreeState::ParameterLayout parameters()
{
    juce::StringArray choices;
    for (auto name : names) choices.add(name);
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"color", 1}, "Color", choices, 0));
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"intensity", 1}, "Intensity",
        juce::NormalisableRange<float>(0, 100, .1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("%").withStringFromValueFunction(
            [](float value, int) { return juce::String(value, 1); })));
    layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"bypass", 1}, "Bypass", false));
    return layout;
}

class Processor final : public juce::AudioProcessor
{
public:
    Processor() : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                                   .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
                  state(*this, nullptr, "Colors", parameters())
    {
    }

    const juce::String getName() const override { return "Colors"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter("bypass"); }

    bool isBusesLayoutSupported(const BusesLayout& bus) const override
    {
        const auto out = bus.getMainOutputChannelSet();
        return bus.getMainInputChannelSet() == out &&
               (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }

    void prepareToPlay(double rate, int) override
    {
        setLatencySamples(0);
        for (auto& voice : voices) voice.prepare(rate);
        intensity.reset(rate, .022);
        intensity.setCurrentAndTargetValue(intensityParam->load() * .01f);
        engaged.reset(rate, .014);
        engaged.setCurrentAndTargetValue(bypassParam->load() < .5f ? 1.0f : 0.0f);
        fadeLength = std::max(1, int(rate * .032));
        reset();
    }

    void reset() override
    {
        active = 0;
        currentColor = int(colorParam->load());
        incomingColor = currentColor;
        remaining = 0;
        sleeping = true;
    }

    void releaseResources() override {}

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override { process(buffer, false); }
    void processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override { process(buffer, true); }

    void getStateInformation(juce::MemoryBlock& target) override
    {
        if (auto xml = state.copyState().createXml()) copyXmlToBinary(*xml, target);
    }

    void setStateInformation(const void* bytes, int size) override
    {
        if (auto xml = getXmlFromBinary(bytes, size))
            if (xml->hasTagName(state.state.getType())) state.replaceState(juce::ValueTree::fromXml(*xml));
    }

    juce::AudioProcessorValueTreeState state;

private:
    void process(juce::AudioBuffer<float>& buffer, bool hostBypassed)
    {
        juce::ScopedNoDenormals noDenormals;
        const auto desiredColor = int(colorParam->load());
        intensity.setTargetValue(intensityParam->load() * .01f);
        engaged.setTargetValue(hostBypassed || bypassParam->load() >= .5f ? 0.0f : 1.0f);
        const int count = std::min(2, buffer.getNumChannels());
        auto* const* channels = buffer.getArrayOfWritePointers();

        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float amount = intensity.getNextValue();
            const float enabled = engaged.getNextValue();
            if (amount <= 0 || enabled <= 0)
            {
                sleeping = true;
                remaining = 0;
                continue;
            }

            if (sleeping)
            {
                currentColor = desiredColor;
                voices[active].reset(currentColor);
                sleeping = false;
            }
            if (remaining == 0 && desiredColor != currentColor)
            {
                incomingColor = desiredColor;
                voices[1 - active].reset(incomingColor);
                remaining = fadeLength;
            }

            float dry[2] {}, output[2] {}, next[2] {};
            for (int ch = 0; ch < count; ++ch) dry[ch] = channels[ch][i];
            voices[active].process(dry, output, count, amount);

            if (remaining > 0)
            {
                voices[1 - active].process(dry, next, count, amount);
                const float t = 1.0f - float(remaining) / float(fadeLength);
                const float crossfade = t * t * (3.0f - 2.0f * t);
                for (int ch = 0; ch < count; ++ch) output[ch] = colors::lerp(output[ch], next[ch], crossfade);
                if (--remaining == 0)
                {
                    active = 1 - active;
                    currentColor = incomingColor;
                }
            }
            for (int ch = 0; ch < count; ++ch)
                channels[ch][i] = colors::lerp(dry[ch], output[ch], enabled);
        }
    }

    std::atomic<float>* const colorParam = state.getRawParameterValue("color");
    std::atomic<float>* const intensityParam = state.getRawParameterValue("intensity");
    std::atomic<float>* const bypassParam = state.getRawParameterValue("bypass");
    juce::SmoothedValue<float> intensity, engaged;
    std::array<colors::Voice, 2> voices;
    int active = 0, currentColor = 0, incomingColor = 0, remaining = 0, fadeLength = 1;
    bool sleeping = true;
};

class Appearance final : public juce::LookAndFeel_V4
{
public:
    juce::Colour ink = juce::Colours::white;
    bool subdued = false;
    float sweepPhase = 0.0f;

    void drawComboBox(juce::Graphics& g, int width, int height, bool down, int, int, int, int,
                      juce::ComboBox& box) override
    {
        const auto area = juce::Rectangle<float>(0, 0, float(width), float(height)).reduced(1);
        g.setColour(ink.withAlpha(down ? .18f : .08f));
        g.fillRoundedRectangle(area, 8);
        g.setColour(ink.withAlpha(box.hasKeyboardFocus(true) ? .94f : .52f));
        g.drawRoundedRectangle(area, 8, 1.3f);
        const int selected = box.getSelectedId() - 1;
        if (juce::isPositiveAndBelow(selected, int(swatches.size())))
        {
            auto swatch = juce::Colour(swatches[static_cast<size_t>(selected)]);
            if (subdued) swatch = swatch.withSaturation(0);
            const juce::Rectangle<float> dot(12, float(height) * .5f - 5, 10, 10);
            g.setColour(swatch);
            g.fillEllipse(dot);
            g.setColour(ink.withAlpha(.65f));
            g.drawEllipse(dot, 1);
        }
        const float x = float(width) - 15, y = float(height) * .5f;
        juce::Path arrow;
        arrow.startNewSubPath(x - 4, y - 2);
        arrow.lineTo(x, y + 2);
        arrow.lineTo(x + 4, y - 2);
        g.setColour(ink);
        g.strokePath(arrow, juce::PathStrokeType(1.5f));
    }

    juce::Font getComboBoxFont(juce::ComboBox&) override { return juce::Font(juce::FontOptions(15.0f)); }

    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds(25, 0, box.getWidth() - 50, box.getHeight());
        label.setFont(getComboBoxFont(box));
        label.setJustificationType(juce::Justification::centred);
    }

    juce::PopupMenu::Options getOptionsForComboBoxPopupMenu(juce::ComboBox& box, juce::Label& text) override
    {
        auto options = LookAndFeel_V4::getOptionsForComboBoxPopupMenu(box, text);
        if (auto* editor = box.findParentComponentOfClass<juce::AudioProcessorEditor>())
        {
            const auto bounds = editor->getScreenBounds();
            if (auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect(bounds))
            {
                const int right = display->userArea.getRight() - bounds.getRight();
                const int left = bounds.getX() - display->userArea.getX();
                auto anchor = box.getScreenBounds();
                const bool openLeft = right < anchor.getWidth() + 12 && left > right;
                anchor.setX(openLeft ? bounds.getX() - anchor.getWidth() - 8 : bounds.getRight() + 8);
                options = options.withTargetScreenArea(anchor);
            }
        }
        return options;
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float fraction, float start, float end, juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat();
        const auto ring = bounds.withSizeKeepingCentre(156, 156);
        const auto face = ring.reduced(13);
        const auto color = subdued ? ink.interpolatedWith(juce::Colours::grey, .45f) : ink;
        g.setColour(color.withAlpha(.12f));
        g.fillEllipse(face);
        g.setColour(color.withAlpha(slider.hasKeyboardFocus(true) ? .76f : .32f));
        g.drawEllipse(face, 1);
        const auto arc = [&](float from, float to, float thickness, float opacity)
        {
            if (to <= from) return;
            juce::Path path;
            path.addCentredArc(ring.getCentreX(), ring.getCentreY(), 78, 78, 0, from, to, true);
            g.setColour(color.withAlpha(opacity));
            g.strokePath(path, juce::PathStrokeType(thickness, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        };
        const float filled = juce::jmap(fraction, start, end);
        arc(start, end, 4, .24f);
        if (fraction > 0)
        {
            const float energy = fraction * fraction;
            if (!subdued)
            {
                arc(start, filled, 14, .07f * energy);
                arc(start, filled, 9, .15f * energy);
            }
            arc(start, filled, 4.5f, subdued ? .58f : .74f + .09f * fraction);

            if (!subdued)
            {
                const float length = filled - start;
                const float tip = start + length * sweepPhase;
                const float fade = std::sin(juce::MathConstants<float>::pi * sweepPhase);
                const float intensity = energy * fade * fade;
                arc(std::max(start, tip - .25f * length), tip, 10, .20f * intensity);
                arc(std::max(start, tip - .14f * length), tip, 6.5f, .52f * intensity);
                g.setColour(color.withAlpha(.82f * intensity));
                g.fillEllipse(ring.getCentreX() + 78.0f * std::sin(tip) - 2.3f,
                              ring.getCentreY() - 78.0f * std::cos(tip) - 2.3f, 4.6f, 4.6f);
            }
        }
        g.setColour(color);
        g.setFont(juce::FontOptions(38.0f, juce::Font::bold));
        g.drawText(juce::String(juce::roundToInt(slider.getValue())) + "%", bounds, juce::Justification::centred);
    }
};

class PresetRow final : public juce::PopupMenu::CustomComponent
{
public:
    PresetRow(const juce::ComboBox& owner, size_t index) : CustomComponent(true), menu(owner), preset(index) {}

    const juce::ComboBox& menu;
    const size_t preset;

    void getIdealSize(int& width, int& height) override
    {
        width = 140;
        height = 23;
    }

    void paint(juce::Graphics& g) override
    {
        if (const auto* item = getItem())
            getLookAndFeel().drawPopupMenuItemWithOptions(g, getLocalBounds(), isItemHighlighted(), *item, {});
    }
};

class PresetArrow final : public juce::Button
{
public:
    explicit PresetArrow(int direction) : Button(direction < 0 ? "Previous preset" : "Next preset"), step(direction) {}

    void paintButton(juce::Graphics& g, bool highlighted, bool down) override
    {
        const auto bounds = getLocalBounds().toFloat();
        if (highlighted || down || hasKeyboardFocus(true))
        {
            g.setColour(ink.withAlpha(down ? .22f : .12f));
            g.fillRoundedRectangle(bounds.reduced(2), 6);
        }
        const auto center = bounds.getCentre();
        const float direction = float(step);
        juce::Path arrow;
        arrow.startNewSubPath(center.x - 2.5f * direction, center.y - 5);
        arrow.lineTo(center.x + 2.5f * direction, center.y);
        arrow.lineTo(center.x - 2.5f * direction, center.y + 5);
        g.setColour(ink);
        g.strokePath(arrow, juce::PathStrokeType(1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    juce::Colour ink = juce::Colours::white;

private:
    const int step;
};

class Power final : public juce::ToggleButton
{
public:
    Power() : ToggleButton("Bypass") {}
    void paintButton(juce::Graphics& g, bool highlighted, bool down) override
    {
        const auto center = getLocalBounds().toFloat().getCentre();
        if (highlighted || down || hasKeyboardFocus(true))
        {
            g.setColour(ink.withAlpha(down ? .22f : .13f));
            g.fillEllipse(getLocalBounds().toFloat().reduced(2));
        }
        g.setColour(ink.withAlpha(getToggleState() ? .57f : 1.0f));
        juce::Path icon;
        icon.addCentredArc(center.x, center.y + 1.5f, 8, 8, 0, .58f, colors::tau - .58f, true);
        icon.startNewSubPath(center.x, center.y - 9);
        icon.lineTo(center.x, center.y);
        g.strokePath(icon, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    juce::Colour ink = juce::Colours::white;
};

class Editor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor(Processor& processor) : AudioProcessorEditor(processor),
        menuAttachment(processor.state, "color", menu),
        knobAttachment(processor.state, "intensity", knob),
        bypassAttachment(processor.state, "bypass", power)
    {
        setOpaque(true);
        addAndMakeVisible(content);
        content.setSize(320, 360);
        content.addAndMakeVisible(title);
        content.addAndMakeVisible(caption);
        content.addAndMakeVisible(previous);
        content.addAndMakeVisible(menu);
        content.addAndMakeVisible(next);
        content.addAndMakeVisible(knob);
        content.addAndMakeVisible(power);
        content.addAndMakeVisible(label);

        title.setText("Colors", juce::dontSendNotification);
        title.setFont(juce::FontOptions(28.0f, juce::Font::bold));
        title.setBorderSize({});
        title.setBounds(22, 13, 126, 43);
        label.setFont(juce::FontOptions(13.0f));
        label.setJustificationType(juce::Justification::centred);
        label.setBounds(24, 297, 272, 42);

        caption.setText("Make it sound", juce::dontSendNotification);
        caption.setFont(juce::FontOptions(13.0f, juce::Font::italic));
        caption.setJustificationType(juce::Justification::centred);
        caption.setBounds(82, 58, 156, 19);

        menu.setName("Color");
        menu.setLookAndFeel(&appearance);
        menu.setBounds(82, 78, 156, 36);
        previous.setBounds(46, 78, 32, 36);
        next.setBounds(242, 78, 32, 36);
        previous.onClick = [this] { cyclePreset(-1); };
        next.onClick = [this] { cyclePreset(1); };
        rebuildMenu();
        knob.setName("Intensity");
        knob.setLookAndFeel(&appearance);
        knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        knob.setDoubleClickReturnValue(true, 0);
        knob.setRotaryParameters(juce::degreesToRadians(230.0f), juce::degreesToRadians(490.0f), true);
        knob.setBounds(65, 119, 190, 174);
        power.setBounds(260, 16, 38, 38);

        setResizable(true, true);
        setResizeLimits(240, 270, 800, 900);
        if (auto* constrainer = getConstrainer()) constrainer->setFixedAspectRatio(320.0 / 360.0);
        setSize(320, 360);
        from = target = background = theme();
        refresh();
        updateDescription();
        startTimerHz(60);
    }

    ~Editor() override
    {
        menu.hidePopup();
        menu.setLookAndFeel(nullptr);
        knob.setLookAndFeel(nullptr);
    }

    void paint(juce::Graphics& g) override { g.fillAll(background); }

    void resized() override
    {
        const float scale = std::min(getWidth() / 320.0f, getHeight() / 360.0f);
        content.setTransform(juce::AffineTransform::scale(scale).translated(
            (getWidth() - 320 * scale) * .5f, (getHeight() - 360 * scale) * .5f));
    }

private:
    using State = juce::AudioProcessorValueTreeState;

    // The color items must exist before the parameter attachment applies its initial value.
    class ColorMenu : public juce::ComboBox
    {
    public:
        ColorMenu()
        {
            for (size_t i = 0; i < names.size(); ++i) addItem(names[i], int(i) + 1);
        }
    };

    void cyclePreset(int step)
    {
        const auto count = menu.getNumItems();
        const auto selected = menu.getSelectedItemIndex();
        menu.setSelectedItemIndex((selected + step + count) % count, juce::sendNotificationSync);
        updateDescription();
    }

    void rebuildMenu()
    {
        auto& root = *menu.getRootMenu();
        for (juce::PopupMenu::MenuItemIterator it(root); it.next();)
        {
            auto& item = it.getItem();
            if (!juce::isPositiveAndBelow(item.itemID - 1, int(swatches.size()))) continue;
            auto dot = std::make_unique<juce::DrawablePath>();
            juce::Path circle;
            circle.addEllipse(0, 0, 11, 11);
            dot->setPath(circle);
            auto color = juce::Colour(swatches[static_cast<size_t>(item.itemID - 1)]);
            dot->setFill(power.getToggleState() ? color.withSaturation(0) : color);
            dot->setStrokeFill(juce::Colours::grey);
            dot->setStrokeThickness(.6f);
            item.image = std::move(dot);
            if (item.customComponent == nullptr)
                item.customComponent = new PresetRow(menu, static_cast<size_t>(item.itemID - 1));
        }
    }

    juce::Colour theme() const
    {
        const auto index = static_cast<size_t>(std::max(0, menu.getSelectedId() - 1));
        const auto color = juce::Colour(swatches[index]);
        if (!power.getToggleState()) return color;
        // Use a luminance-weighted grey so dark colors stay dark in bypass.
        const auto grey = juce::roundToInt(.2126f * color.getRed() + .7152f * color.getGreen() + .0722f * color.getBlue());
        return juce::Colour::fromRGB(juce::uint8(grey), juce::uint8(grey), juce::uint8(grey));
    }

    static juce::Colour contrastInk(juce::Colour color)
    {
        const auto linear = [](float s) { return s <= .04045f ? s / 12.92f : std::pow((s + .055f) / 1.055f, 2.4f); };
        const float luminance = .2126f * linear(color.getFloatRed()) + .7152f * linear(color.getFloatGreen())
                              + .0722f * linear(color.getFloatBlue());
        return luminance > .179f ? juce::Colours::black : juce::Colours::white;
    }

    void refresh()
    {
        const auto ink = contrastInk(background);
        appearance.ink = power.ink = previous.ink = next.ink = ink;
        previous.repaint();
        next.repaint();
        if (appearance.subdued != power.getToggleState())
        {
            appearance.subdued = power.getToggleState();
            knob.setEnabled(!appearance.subdued);
            rebuildMenu();
        }
        title.setColour(juce::Label::textColourId, ink);
        caption.setColour(juce::Label::textColourId, ink);
        label.setColour(juce::Label::textColourId, ink.withAlpha(.78f));
        menu.setColour(juce::ComboBox::textColourId, ink);
        menu.repaint();
        knob.repaint();
        power.repaint();
        repaint();
    }

    void updateDescription()
    {
        auto index = static_cast<size_t>(std::max(0, menu.getSelectedId() - 1));
        auto* underMouse = juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse();
        if (auto* row = dynamic_cast<PresetRow*>(underMouse); row != nullptr && &row->menu == &menu)
            index = row->preset;
        label.setText(descriptions[index], juce::dontSendNotification);
    }

    void timerCallback() override
    {
        const auto now = juce::Time::getMillisecondCounterHiRes();
        updateDescription();
        const float amount = float(knob.getValue()) * .01f;
        if (!power.getToggleState() && amount > 0)
        {
            const double elapsed = juce::jlimit(0.0, 50.0, now - lastFrame) * .001;
            animationPhase = std::fmod(animationPhase + elapsed * (.45 + 1.35 * amount * amount), 1.0);
            appearance.sweepPhase = float(animationPhase);
            knob.repaint();
        }
        lastFrame = now;
        const auto desired = theme();
        if (desired != target)
        {
            from = background;
            target = desired;
            began = now;
        }
        const float t = std::clamp(float((now - began) / 250.0), 0.0f, 1.0f);
        const auto next = from.interpolatedWith(target, t * t * (3 - 2 * t));
        if (next != background || power.getToggleState() != appearance.subdued)
        {
            background = next;
            refresh();
        }
    }

    Appearance appearance;
    juce::Component content;
    juce::Label title, caption, label;
    ColorMenu menu;
    juce::Slider knob;
    Power power;
    PresetArrow previous {-1}, next {1};
    State::ComboBoxAttachment menuAttachment;
    State::SliderAttachment knobAttachment;
    State::ButtonAttachment bypassAttachment;
    juce::Colour from, target, background;
    double began = 0, lastFrame = 0, animationPhase = 0;
};

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor; }




