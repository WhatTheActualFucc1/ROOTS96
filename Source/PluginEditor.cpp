#include "PluginEditor.h"
#include <array>
#include <cmath>
#include <initializer_list>

#if ROOTS96_HAS_BINARY_ASSETS
#if defined(__has_include)
#if __has_include("BinaryData.h")
#include "BinaryData.h"
#elif __has_include("Roots96Assets/BinaryData.h")
#include "Roots96Assets/BinaryData.h"
#endif
#else
#include "BinaryData.h"
#endif
#endif

namespace Roots96Ui {
juce::Font makePanelFont(float height, bool bold) {
    auto opts = juce::FontOptions(height);
    if (bold)
        opts = opts.withStyle("Bold");
    return juce::Font(opts);
}

juce::Font makeBadgeFont(float height) {
    return juce::Font(juce::FontOptions(height).withStyle("Bold"));
}

juce::Image extractStripFrame(const juce::Image& strip, int frameIndex, int totalFrames) {
    if (!strip.isValid() || strip.getWidth() <= 0 || strip.getHeight() <= 0)
        return {};

    const int w = strip.getWidth();
    const int h = strip.getHeight();
    int frames = totalFrames;

    if (frames <= 0) {
        if (h > w && w > 0)
            frames = (h % 3 == 0) ? 3 : juce::jmax(1, h / w);
        else if (w > h && h > 0)
            frames = juce::jmax(1, w / h);
        else
            frames = 1;
    }

    const int idx = juce::jlimit(0, frames - 1, frameIndex);

    if (h >= w && frames > 1) {
        const int frameH = h / frames;
        const int y = juce::jlimit(0, h - frameH, idx * frameH);
        return strip.getClippedImage(juce::Rectangle<int>(0, y, w, frameH));
    }

    if (w > h && frames > 1) {
        const int frameW = w / frames;
        const int x = juce::jlimit(0, w - frameW, idx * frameW);
        return strip.getClippedImage(juce::Rectangle<int>(x, 0, frameW, h));
    }

    return strip;
}
} // namespace Roots96Ui

Roots96AudioProcessorEditor::SpriteLookAndFeel::SpriteLookAndFeel(juce::Image knob,
                                                                 juce::Image button,
                                                                 int numKnobFrames)
    : knobStrip(std::move(knob)), buttonStrip(std::move(button)), knobFrameCount(numKnobFrames) {}

void Roots96AudioProcessorEditor::SpriteLookAndFeel::drawRotarySlider(
    juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
    float rotaryStartAngle, float rotaryEndAngle, juce::Slider& slider) {
    const auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat();
    const float diameter = juce::jmin(bounds.getWidth(), bounds.getHeight() - 14.0f);
    const auto knobRect = juce::Rectangle<float>(bounds.getCentreX() - diameter * 0.5f,
                                                 bounds.getY() + 2.0f,
                                                 diameter, diameter);

    // Тонкая шкала-дуга вокруг крутилки в стиле референса
    const float cx = knobRect.getCentreX();
    const float cy = knobRect.getCentreY();
    const float rTick = diameter * 0.5f + 5.0f;
    const int ticks = 11;
    for (int i = 0; i < ticks; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(ticks - 1);
        const float ang = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
        const float x1 = cx + std::cos(ang) * (rTick - 3.5f);
        const float y1 = cy + std::sin(ang) * (rTick - 3.5f);
        const float x2 = cx + std::cos(ang) * rTick;
        const float y2 = cy + std::sin(ang) * rTick;
        g.setColour(t <= sliderPos ? accentColour.withAlpha(0.85f) : juce::Colour(0x44d8d0c0));
        g.drawLine(x1, y1, x2, y2, (i == 0 || i == ticks - 1 || i == ticks / 2) ? 1.5f : 1.0f);
    }

    if (knobStrip.isValid()) {
        const int w = knobStrip.getWidth();
        const int h = knobStrip.getHeight();
        const int frames = (knobFrameCount > 0)
                               ? knobFrameCount
                               : ((h > w && w > 0) ? juce::jmax(1, h / w) : 1);
        const int frameIdx = juce::jlimit(
            0, frames - 1,
            juce::roundToInt(juce::jlimit(0.0f, 1.0f, sliderPos) * (frames - 1)));
        const auto frame = Roots96Ui::extractStripFrame(knobStrip, frameIdx, frames);
        if (frame.isValid()) {
            g.drawImage(frame, knobRect.reduced(2.0f), juce::RectanglePlacement::centred);
            return;
        }
    }

    // Фолбэк: металлический корпус + указатель
    juce::ColourGradient bodyGrad(juce::Colour(0xff2c3037), cx, knobRect.getY(),
                                  juce::Colour(0xff0b0c0f), cx, knobRect.getBottom(), false);
    g.setGradientFill(bodyGrad);
    g.fillEllipse(knobRect.reduced(2.0f));
    g.setColour(juce::Colour(0x66ffffff));
    g.drawEllipse(knobRect.reduced(2.5f), 1.0f);

    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
    g.setColour(accentColour);
    g.drawLine(cx + std::cos(angle) * (diameter * 0.16f),
               cy + std::sin(angle) * (diameter * 0.16f),
               cx + std::cos(angle) * (diameter * 0.44f),
               cy + std::sin(angle) * (diameter * 0.44f), 2.2f);
}

void Roots96AudioProcessorEditor::SpriteLookAndFeel::drawButtonBackground(
    juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
    bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) {
    const auto r = button.getLocalBounds().toFloat();
    if (buttonStrip.isValid()) {
        const int frame = shouldDrawButtonAsDown ? 2 : (shouldDrawButtonAsHighlighted ? 1 : 0);
        const auto img = Roots96Ui::extractStripFrame(buttonStrip, frame, 3);
        if (img.isValid()) {
            g.drawImage(img, r, juce::RectanglePlacement::stretchToFit);
            g.setColour(accentColour.withAlpha(shouldDrawButtonAsDown ? 0.35f : 0.08f));
            g.drawRoundedRectangle(r.reduced(0.6f), 3.0f, 1.0f);
            return;
        }
    }

    const juce::Colour base = backgroundColour.isTransparent() ? juce::Colour(0xff1c1f25) : backgroundColour;
    g.setColour(shouldDrawButtonAsDown ? base.brighter(0.22f) : base);
    g.fillRoundedRectangle(r, 3.0f);
    g.setColour(shouldDrawButtonAsHighlighted ? accentColour.withAlpha(0.8f) : juce::Colour(0x38ffffff));
    g.drawRoundedRectangle(r.reduced(0.6f), 3.0f, 1.0f);
}

void Roots96AudioProcessorEditor::SpriteLookAndFeel::drawButtonText(
    juce::Graphics& g, juce::TextButton& button,
    bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) {
    auto r = button.getLocalBounds().reduced(3, 2);
    g.setFont(Roots96Ui::makePanelFont(9.5f, true));
    const juce::Colour txtCol = shouldDrawButtonAsDown
                                  ? juce::Colour(0xffffffff)
                                  : (shouldDrawButtonAsHighlighted ? juce::Colour(0xfffff6e5)
                                                                   : juce::Colour(0xffe6dfd0));
    g.setColour(juce::Colour(0xcc000000));
    g.drawFittedText(button.getButtonText(), r.translated(0, 1), juce::Justification::centred, 1);
    g.setColour(txtCol);
    g.drawFittedText(button.getButtonText(), r, juce::Justification::centred, 1);
}

namespace {
juce::String normalizeResourceKey(const juce::String& s) {
    return s.toLowerCase().removeCharacters("_- .()");
}

#if ROOTS96_HAS_BINARY_ASSETS
const char* resolveBinaryResourceName(const char* requestedName) {
    if (requestedName == nullptr || *requestedName == '\0')
        return nullptr;

    int unusedSize = 0;
    if (Roots96BinaryData::getNamedResource(requestedName, unusedSize) != nullptr)
        return requestedName;

    const juce::String targetKey = normalizeResourceKey(juce::String(requestedName));

    for (int i = 0; i < Roots96BinaryData::namedResourceListSize; ++i) {
        const char* candidate = Roots96BinaryData::namedResourceList[i];
        if (candidate != nullptr && normalizeResourceKey(juce::String(candidate)) == targetKey)
            return candidate;
    }
    return nullptr;
}
#endif

juce::Image loadImageFromBinary(const char* resourceName) {
#if ROOTS96_HAS_BINARY_ASSETS
    const char* resolved = resolveBinaryResourceName(resourceName);
    if (resolved == nullptr)
        return {};
    int size = 0;
    const char* data = Roots96BinaryData::getNamedResource(resolved, size);
    if (data != nullptr && size > 0)
        return juce::ImageFileFormat::loadFrom(data, static_cast<size_t>(size));
#else
    juce::ignoreUnused(resourceName);
#endif
    return {};
}

juce::Image loadFirstValidImage(std::initializer_list<const char*> names) {
    for (const char* name : names) {
        juce::Image img = loadImageFromBinary(name);
        if (img.isValid())
            return img;
    }
    return {};
}

juce::String u8(const char* s) { return juce::String::fromUTF8(s); }

const std::array<Roots96AudioProcessorEditor::FactoryPreset, 4>& getFactoryPresets() {
    static const std::array<Roots96AudioProcessorEditor::FactoryPreset, 4> presets {{
        { "Groove", 0, 1, 3, 2, 0, 0, 0,
          5.0f, 6.5f, 4.5f, 6.5f, 6.0f, 5.5f, 5.0f, 4.5f, 5.5f, 4.5f, 4.5f, 5.5f,
          6.0f, 4.0f, 6.0f, 6.0f, 5.5f, 3.5f, 2.5f,
          4.0f, 4.5f, 5.5f, 6.5f, 7.0f, 8.0f, 7.0f, 6.5f },
        { "Tight Riff", 0, 1, 3, 2, 0, 0, 0,
          5.5f, 7.2f, 4.0f, 7.6f, 7.2f, 6.4f, 6.8f, 6.0f, 7.4f, 3.8f, 5.0f, 5.5f,
          6.8f, 4.8f, 6.2f, 6.5f, 6.8f, 4.2f, 2.0f,
          5.2f, 5.5f, 6.0f, 6.5f, 7.0f, 8.0f, 7.0f, 6.5f },
        { "Drop Octave", 1, 1, 3, 3, 0, 1, 1,
          5.0f, 6.8f, 5.2f, 7.0f, 6.6f, 6.0f, 5.8f, 5.0f, 8.2f, 3.5f, 5.2f, 5.0f,
          5.4f, 3.6f, 6.5f, 6.8f, 7.5f, 4.8f, 1.8f,
          4.6f, 4.8f, 6.2f, 6.5f, 7.0f, 8.0f, 8.0f, 7.5f },
        { "Rage Wah", 1, 1, 0, 1, 1, 0, 1,
          5.2f, 7.8f, 4.2f, 7.8f, 5.2f, 7.2f, 5.5f, 7.0f, 5.0f, 4.8f, 5.8f, 5.2f,
          5.2f, 6.4f, 6.8f, 7.2f, 4.5f, 3.2f, 3.2f,
          5.8f, 5.2f, 6.8f, 7.4f, 8.6f, 8.5f, 8.5f, 7.0f }
    }};
    return presets;
}

const std::array<Roots96AudioProcessorEditor::ChaosPreset, 5>& getChaosPresets() {
    static const std::array<Roots96AudioProcessorEditor::ChaosPreset, 5> presets {{
        { "INIT / CLEAN",     0.0f, 0.0f, 2.5f, 1.0f, 0, 100.0f,  0.0f, true },
        { "BREAKDOWN DIVE",   2.2f, 3.4f, 3.0f, 1.8f, 0,  65.0f, -0.5f, true },
        { "OCTAVE RISE",      0.8f, 0.6f, 2.0f, 5.5f, 1,  55.0f, -1.0f, true },
        { "DEATHCORE SHRIEK", 4.0f, 2.5f, 6.2f, 0.8f, 2,  45.0f, -2.0f, true },
        { "CHAOS WOBBLE",     6.8f, 7.5f, 5.0f, 3.2f, 1,  75.0f, -1.5f, true }
    }};
    return presets;
}

float detectPitchYin(const float* samples, int n, double sampleRate) {
    if (samples == nullptr || n < 512 || sampleRate <= 1000.0)
        return 0.0f;
    float rms = 0.0f;
    for (int i = 0; i < n; ++i) rms += samples[i] * samples[i];
    rms = std::sqrt(rms / static_cast<float>(n));
    if (rms < 0.008f) return 0.0f;

    const int minTau = juce::jmax(2, static_cast<int>(sampleRate / 1200.0));
    const int maxTau = juce::jmin(n / 2, static_cast<int>(sampleRate / 32.0));
    if (maxTau <= minTau + 2) return 0.0f;

    std::vector<float> diff(static_cast<size_t>(maxTau + 1), 0.0f);
    for (int tau = 1; tau <= maxTau; ++tau) {
        double sum = 0.0;
        const int limit = n - tau;
        for (int i = 0; i < limit; ++i) {
            const double d = static_cast<double>(samples[i] - samples[i + tau]);
            sum += d * d;
        }
        diff[static_cast<size_t>(tau)] = static_cast<float>(sum);
    }

    std::vector<float> cmnd(static_cast<size_t>(maxTau + 1), 1.0f);
    double runningSum = 0.0;
    for (int tau = 1; tau <= maxTau; ++tau) {
        runningSum += diff[static_cast<size_t>(tau)];
        cmnd[static_cast<size_t>(tau)] = runningSum > 1.0e-9
            ? diff[static_cast<size_t>(tau)] * static_cast<float>(tau) / static_cast<float>(runningSum)
            : 1.0f;
    }

    int bestTau = -1;
    for (int tau = minTau; tau < maxTau; ++tau) {
        if (cmnd[static_cast<size_t>(tau)] < 0.14f) {
            while (tau + 1 < maxTau && cmnd[static_cast<size_t>(tau + 1)] < cmnd[static_cast<size_t>(tau)])
                ++tau;
            bestTau = tau;
            break;
        }
    }
    if (bestTau < 0) return 0.0f;

    float betterTau = static_cast<float>(bestTau);
    if (bestTau > minTau && bestTau + 1 <= maxTau) {
        const float s0 = cmnd[static_cast<size_t>(bestTau - 1)];
        const float s1 = cmnd[static_cast<size_t>(bestTau)];
        const float s2 = cmnd[static_cast<size_t>(bestTau + 1)];
        const float denom = 2.0f * (s0 - 2.0f * s1 + s2);
        if (std::abs(denom) > 1.0e-6f) betterTau += (s0 - s2) / denom;
    }
    const float hz = static_cast<float>(sampleRate / static_cast<double>(betterTau));
    return (hz >= 32.0f && hz <= 1200.0f) ? hz : 0.0f;
}
} // namespace

// ... (конструктор, деструктор, пресеты, тюнер, timerCallback, buildControls, drawers, mouseDown/Up оставляем как в твоём рабочем каркасе)

void Roots96AudioProcessorEditor::loadSprites() {
    backgroundSprite  = loadFirstValidImage({ "roots96_rack_bg_jpg", "Code_Generated_Image (7).jpg" });
    plateBgSprite     = loadFirstValidImage({ "roots96_brushed_dark_jpg", "Code_Generated_Image (34).jpg" });
    plateDarkBgSprite = loadFirstValidImage({ "roots96_chassis_dark_jpg", "Code_Generated_Image (28).jpg" });
    logoSprite        = loadFirstValidImage({ "roots96_badge_custom_shop_png", "Code_Generated_Image (31).png" });
    knobSprite        = loadFirstValidImage({ "roots96_knob_strip_png", "Code_Generated_Image (30).jpg" });
    toggleSprite      = loadFirstValidImage({ "roots96_btn_strip_png", "Code_Generated_Image (35).png" });

    spriteLookAndFeel = std::make_unique<SpriteLookAndFeel>(knobSprite, toggleSprite, 0);
    spriteLookAndFeel->setAccentColour(juce::Colour(0xffe0b84c));

    if (knobSprite.isValid()) {
        for (auto& k : knobs)      if (k.slider) k.slider->setLookAndFeel(spriteLookAndFeel.get());
        for (auto& k : irKnobs)    if (k.slider) k.slider->setLookAndFeel(spriteLookAndFeel.get());
        for (auto& k : chaosKnobs) if (k.slider) k.slider->setLookAndFeel(spriteLookAndFeel.get());
    }
    applyPresetButton.setLookAndFeel(spriteLookAndFeel.get());
    savePresetButton.setLookAndFeel(spriteLookAndFeel.get());
    deletePresetButton.setLookAndFeel(spriteLookAndFeel.get());
}

void Roots96AudioProcessorEditor::drawVentSlots(juce::Graphics& g,
                                                 const juce::Rectangle<int>& area,
                                                 juce::Colour tint) const {
    if (area.getWidth() < 16 || area.getHeight() < 14) return;
    g.setColour(juce::Colour(0xff060709));
    g.fillRoundedRectangle(area.toFloat(), 3.0f);
    g.setColour(juce::Colour(0x30ffffff));
    g.drawRoundedRectangle(area.toFloat().reduced(0.5f), 3.0f, 1.0f);

    // Диагональная сетка как в референсе
    juce::Graphics::ScopedSaveState s(g);
    g.reduceClipRegion(area.reduced(3));
    g.setColour(tint.withAlpha(0.18f));
    const int step = 9;
    for (int x = area.getX() - area.getHeight(); x < area.getRight() + area.getHeight(); x += step) {
        g.drawLine(static_cast<float>(x), static_cast<float>(area.getY()),
                   static_cast<float>(x + area.getHeight()), static_cast<float>(area.getBottom()), 1.0f);
        g.drawLine(static_cast<float>(x + area.getHeight()), static_cast<float>(area.getY()),
                   static_cast<float>(x), static_cast<float>(area.getBottom()), 1.0f);
    }
}

void Roots96AudioProcessorEditor::paint(juce::Graphics& g) {
    const auto full = getLocalBounds().toFloat();
    if (backgroundSprite.isValid())
        g.drawImage(backgroundSprite, full, juce::RectanglePlacement::stretchToFit);
    else
        drawSpriteFallbackBackground(g);

    const int channelIndex = getChoiceIndex("channel", 0);
    const juce::String channelName = [&]() -> juce::String {
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(audioProcessor.apvts.getParameter("channel")))
            return p->choices[juce::jlimit(0, p->choices.size() - 1, channelIndex)];
        return "JUNGLE";
    }();
    const bool rageMode = isRageChannel(channelIndex, channelName);
    const bool powerOn = (!toggles.empty() && toggles[0].button) ? toggles[0].button->getToggleState() : true;
    const juce::Colour ledAccent = powerOn ? (rageMode ? juce::Colour(0xffe04836) : juce::Colour(0xffe8b448))
                                           : juce::Colour(0xff6b707a);
    const juce::Colour neutralAccent = powerOn ? juce::Colour(0xffd8ccb6) : juce::Colour(0xff6b707a);

    // 1. Верхняя рэковая секция: сетка слева + шильдик ROOTS-96 + PRESET + PWR лампа
    if (!headBannerRect.isEmpty()) {
        g.setColour(juce::Colour(0xff14161a));
        g.fillRect(headBannerRect);
        g.setColour(juce::Colour(0x40ffffff));
        g.drawRect(headBannerRect.toFloat(), 1.2f);

        const auto rackInner = headBannerRect.reduced(24, 16);
        const int ventW = juce::jlimit(150, 290, rackInner.getWidth() / 4);
        const int ventGap = 10;
        const int ventH = (rackInner.getHeight() - ventGap) / 2;
        drawVentSlots(g, juce::Rectangle<int>(rackInner.getX(), rackInner.getY(), ventW, ventH), ledAccent);
        drawVentSlots(g, juce::Rectangle<int>(rackInner.getX(), rackInner.getY() + ventH + ventGap, ventW, ventH), ledAccent);

        // Шильдик ROOTS-96 по центру
        if (!headBadgeRect.isEmpty()) {
            const auto bf = headBadgeRect.toFloat();
            if (logoSprite.isValid()) {
                g.drawImage(logoSprite, bf, juce::RectanglePlacement::stretchToFit);
            } else {
                g.setColour(juce::Colour(0xff2a2d33));
                g.fillRoundedRectangle(bf, 4.0f);
                g.setColour(juce::Colour(0x66ffffff));
                g.drawRoundedRectangle(bf, 4.0f, 1.2f);
                g.setColour(juce::Colour(0xfff2ece1));
                g.setFont(Roots96Ui::makeBadgeFont(juce::jmin(46.0f, bf.getHeight() * 0.44f)));
                g.drawText("ROOTS-96", bf.removeFromTop(bf.getHeight() * 0.66f), juce::Justification::centred);
                g.setFont(Roots96Ui::makePanelFont(10.0f, true));
                g.setColour(juce::Colour(0xffc9c0b0));
                g.drawText("CUSTOM SHOP // MULTI-STAGE TUBE PREAMP", bf, juce::Justification::centred);
            }
        }

        // Блок PRESET
        if (!presetPanelRect.isEmpty()) {
            const auto pf = presetPanelRect.toFloat();
            g.setColour(juce::Colour(0xff0d0f12));
            g.fillRoundedRectangle(pf, 4.0f);
            g.setColour(juce::Colour(0x45ffffff));
            g.drawRoundedRectangle(pf, 4.0f, 1.0f);
            g.setColour(ledAccent);
            g.setFont(Roots96Ui::makePanelFont(9.5f, true));
            g.drawText("PRESET", presetPanelRect.getX() + 10, presetPanelRect.getY() + 4, 100, 12, juce::Justification::centredLeft);
        }

        // Лампа PWR ON / BYPASS справа
        if (!toggles.empty()) {
            const auto pr = toggles[0].bounds.toFloat();
            const juce::Colour lamp = powerOn ? juce::Colour(0xffff8a2b) : juce::Colour(0xff3a3e46);
            const auto lampRect = juce::Rectangle<float>(pr.getCentreX() - 16.0f, pr.getY() + 10.0f, 32.0f, 32.0f);
            g.setColour(lamp.withAlpha(powerOn ? 0.35f : 0.1f));
            g.fillEllipse(lampRect.expanded(10.0f));
            g.setColour(lamp);
            g.fillEllipse(lampRect);
            g.setColour(juce::Colour(0xffe6dfd0));
            g.setFont(Roots96Ui::makePanelFont(9.0f, true));
            g.drawText("PWR ON", pr.getX(), pr.getY(), pr.getWidth(), 12, juce::Justification::centred);
            g.drawText("BYPASS", pr.getX(), pr.getBottom() - 14, pr.getWidth(), 12, juce::Justification::centred);
        }
    }

    // 2. Полоса переключателей + LED JUNGLE / RAGE
    if (!stripBarRect.isEmpty()) {
        g.setColour(juce::Colour(0xff101215));
        g.fillRect(stripBarRect);
        g.setColour(juce::Colour(0x38ffffff));
        g.drawRect(stripBarRect.toFloat(), 1.0f);

        auto drawLed = [&](float cx, float cy, bool on, juce::Colour col, const juce::String& lbl) {
            const juce::Rectangle<float> d(cx - 7.0f, cy - 7.0f, 14.0f, 14.0f);
            if (on) {
                g.setColour(col.withAlpha(0.4f));
                g.fillEllipse(d.expanded(6.0f));
            }
            g.setColour(on ? col : juce::Colour(0xff2a2d33));
            g.fillEllipse(d);
            g.setColour(juce::Colour(0xffe6dfd0));
            g.setFont(Roots96Ui::makePanelFont(8.5f, true));
            g.drawText(lbl, juce::roundToInt(cx - 28), juce::roundToInt(cy - 24), 56, 12, juce::Justification::centred);
        };

        for (const auto& c : choices) {
            if (c.combo == nullptr) continue;
            const auto r = c.bounds.toFloat();
            const int idx = c.combo->getSelectedItemIndex();
            const bool isToggle = isToggleEffectParam(c.paramId);

            g.setColour(juce::Colour(0xffe6dfd0));
            g.setFont(Roots96Ui::makePanelFont(9.0f, true));
            g.drawText(c.label.toUpperCase(), r.getX(), r.getY() - 2, r.getWidth(), 13, juce::Justification::centred);

            if (c.paramId == "channel") {
                drawToggleSwitch(g, juce::Rectangle<float>(r.getX(), r.getY() + 14, 58, r.getHeight() - 16), "CH", rageMode, ledAccent);
                drawLed(r.getX() + 78, r.getCentreY() + 8, powerOn && !rageMode, juce::Colour(0xffe8b448), "JUNGLE");
                drawLed(r.getX() + 124, r.getCentreY() + 8, powerOn && rageMode, juce::Colour(0xffe04836), "RAGE");
            } else if (isToggle) {
                drawToggleSwitch(g, r.withTrimmedTop(14), c.combo->getText(), idx > 0, ledAccent);
            } else {
                g.setColour(juce::Colour(0xff191c22));
                g.fillRoundedRectangle(r.withTrimmedTop(16), 3.0f);
                g.setColour(ledAccent.withAlpha(0.75f));
                g.drawRoundedRectangle(r.withTrimmedTop(16), 3.0f, 1.0f);
                g.setColour(juce::Colour(0xfffff6e5));
                g.drawFittedText(c.combo->getText(), r.withTrimmedTop(16).toNearestInt(), juce::Justification::centred, 1);
            }
        }

        // Кнопки шторок CHAOS и CAB IR
        auto drawDrawerTrigger = [&](const juce::Rectangle<int>& rect, const juce::String& txt, bool active) {
            if (rect.isEmpty()) return;
            g.setColour(active ? juce::Colour(0xff262a32) : juce::Colour(0xff16191f));
            g.fillRoundedRectangle(rect.toFloat(), 3.0f);
            g.setColour(active ? ledAccent : juce::Colour(0x40ffffff));
            g.drawRoundedRectangle(rect.toFloat(), 3.0f, 1.2f);
            g.setColour(juce::Colour(0xfffff6e5));
            g.setFont(Roots96Ui::makePanelFont(9.5f, true));
            g.drawText(txt, rect, juce::Justification::centred);
        };
        drawDrawerTrigger(chaosButtonRect, "CHAOS", chaosDrawerOpen || getChoiceIndex("chaos_en", 0) > 0);
        drawDrawerTrigger(irButtonRect, "CAB IR", irDrawerOpen || getChoiceIndex("ir_en", 0) > 0);
    }

    // 3. Секции 01 и 02
    auto drawSection = [&](const juce::Rectangle<int>& rect, const juce::String& title) {
        if (rect.isEmpty()) return;
        g.setColour(juce::Colour(0xff15171c));
        g.fillRect(rect);
        g.setColour(juce::Colour(0x36ffffff));
        g.drawRect(rect.toFloat(), 1.0f);
        g.setColour(juce::Colour(0xffd8ccb6));
        g.setFont(Roots96Ui::makePanelFont(10.5f, true));
        g.drawText(title, rect.getX() + 14, rect.getY() + 6, rect.getWidth() - 28, 16, juce::Justification::centredLeft);
    };
    drawSection(preampSectionRect, "01 // PREAMP & VOICING");
    drawSection(dynamicsSectionRect, "02 // DYNAMICS, AUTO-WAH & DYNAMIC PITCH");

    // Подписи над крутилками
    g.setFont(Roots96Ui::makePanelFont(8.8f, true));
    for (const auto& k : knobs) {
        if (!k.slider || !k.slider->isVisible()) continue;
        g.setColour(juce::Colour(0xffe6dfd0));
        g.drawFittedText(k.label, k.bounds.getX(), k.bounds.getY() - 14, k.bounds.getWidth(), 13, juce::Justification::centred, 1);
    }

    // Аналоговый VU-метр в правом нижнем углу (как на референсе)
    if (!dynamicsSectionRect.isEmpty()) {
        const auto vu = juce::Rectangle<float>(static_cast<float>(dynamicsSectionRect.getRight() - 132),
                                             static_cast<float>(dynamicsSectionRect.getY() + 30),
                                             114.0f, static_cast<float>(dynamicsSectionRect.getHeight() - 42));
        g.setColour(juce::Colour(0xff1c1914));
        g.fillRoundedRectangle(vu, 4.0f);
        g.setColour(juce::Colour(0x55ffffff));
        g.drawRoundedRectangle(vu, 4.0f, 1.2f);
        g.setColour(juce::Colour(0xffe6c373));
        g.setFont(Roots96Ui::makeBadgeFont(20.0f));
        g.drawText("VU", vu.withHeight(34.0f), juce::Justification::centred);
        const float level = juce::jlimit(0.0f, 1.0f, audioProcessor.getRmsLevelForUi());
        const float ang = -0.75f + level * 1.5f;
        const float cx = vu.getCentreX();
        const float cy = vu.getBottom() - 14.0f;
        g.setColour(juce::Colour(0xff12100d));
        g.drawLine(cx, cy, cx + std::sin(ang) * (vu.getHeight() * 0.58f),
                   cy - std::cos(ang) * (vu.getHeight() * 0.58f), 2.0f);
    }

    if (irDrawerProgress > 0.02f || chaosDrawerProgress > 0.02f) {
        g.setColour(juce::Colours::black.withAlpha(0.55f * juce::jmax(irDrawerProgress, chaosDrawerProgress)));
        g.fillRect(getLocalBounds());
    }
    paintChaosDrawer(g, neutralAccent);
    paintIrDrawer(g, neutralAccent);
}

void Roots96AudioProcessorEditor::resized() {
    auto area = getLocalBounds().reduced(12);

    headBannerRect = area.removeFromTop(juce::jlimit(146, 210, area.getHeight() / 4));
    const int padX = 24;
    const int ventW = juce::jlimit(140, 270, headBannerRect.getWidth() / 5);

    const int presetW = 280;
    const int pwrW = 74;
    const int presetX = headBannerRect.getRight() - padX - pwrW - 12 - presetW;
    const int presetY = headBannerRect.getCentreY() - 34;
    presetPanelRect = juce::Rectangle<int>(presetX, presetY, presetW, 68);

    presetBox.setBounds(presetX + 10, presetY + 24, 112, 28);
    applyPresetButton.setBounds(presetX + 128, presetY + 24, 48, 28);
    savePresetButton.setBounds(presetX + 180, presetY + 24, 44, 28);
    deletePresetButton.setBounds(presetX + 228, presetY + 24, 42, 28);

    if (!toggles.empty()) {
        toggles[0].bounds = juce::Rectangle<int>(presetPanelRect.getRight() + 12,
                                                 headBannerRect.getCentreY() - 36,
                                                 pwrW, 72);
    }

    const int badgeLeft = headBannerRect.getX() + padX + ventW + 14;
    const int badgeW = juce::jmax(220, presetX - 14 - badgeLeft);
    headBadgeRect = juce::Rectangle<int>(badgeLeft, headBannerRect.getCentreY() - 52, badgeW, 104);

    area.removeFromTop(6);
    stripBarRect = area.removeFromTop(64);
    auto stripInner = stripBarRect.reduced(10, 6);

    irButtonRect = stripInner.removeFromRight(74);
    stripInner.removeFromRight(6);
    chaosButtonRect = stripInner.removeFromRight(74);
    stripInner.removeFromRight(8);

    if (!choices.empty()) {
        const int n = static_cast<int>(choices.size());
        const int colW = stripInner.getWidth() / n;
        for (int i = 0; i < n; ++i) {
            const int w = (choices[static_cast<size_t>(i)].paramId == "channel")
                              ? juce::jmax(146, colW + 34)
                              : juce::jmax(76, colW - 6);
            choices[static_cast<size_t>(i)].bounds = juce::Rectangle<int>(
                stripInner.getX() + i * colW + 2, stripInner.getY(), w, stripInner.getHeight());
        }
    }

    area.removeFromTop(8);
    const int secGap = 8;
    const int secH = juce::jmax(165, (area.getHeight() - secGap) / 2);
    preampSectionRect = area.removeFromTop(secH);
    area.removeFromTop(secGap);
    dynamicsSectionRect = area;

    auto layoutRow = [](const juce::Rectangle<int>& sec,
                        std::vector<KnobSlot>& list,
                        size_t startIdx, size_t count, int rightReserve = 0) {
        if (sec.isEmpty() || startIdx >= list.size()) return;
        const size_t endIdx = juce::jmin(list.size(), startIdx + count);
        const int n = static_cast<int>(endIdx - startIdx);
        if (n <= 0) return;

        const auto row = sec.reduced(12, 0).withTrimmedTop(38).withTrimmedBottom(8).withTrimmedRight(rightReserve);
        const int cellW = row.getWidth() / n;
        for (int i = 0; i < n; ++i) {
            const auto r = juce::Rectangle<int>(row.getX() + i * cellW + 2, row.getY(),
                                                juce::jmax(44, cellW - 4), row.getHeight());
            list[startIdx + static_cast<size_t>(i)].bounds = r;
            if (list[startIdx + static_cast<size_t>(i)].slider)
                list[startIdx + static_cast<size_t>(i)].slider->setBounds(r);
        }
    };

    layoutRow(preampSectionRect, knobs, 0, 12, 0);
    layoutRow(dynamicsSectionRect, knobs, 12, knobs.size() - 12, 142);

    layoutDrawers();
}
