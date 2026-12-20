#pragma once

#include <JuceHeader.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include "LoudnessNormalizer.h"

//==============================================================================
/*
    This component lives inside our window, and this is where you should put all
    your controls and content.
*/
class LogWindow;

class MainComponent  : public juce::AudioAppComponent,
                       public juce::Timer,
                       public juce::MidiInputCallback,
                       public juce::ChangeListener
{
public:
    //==============================================================================
    MainComponent();
    ~MainComponent() override;

    //==============================================================================
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;
    void changeListenerCallback (juce::ChangeBroadcaster* source) override;

    //==============================================================================
    void paint (juce::Graphics& g) override;
    void resized() override;
    void timerCallback() override;
    void handleIncomingMidiMessage(juce::MidiInput* source, const juce::MidiMessage& message) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    bool keyPressed(const juce::KeyPress& key) override;

    juce::String getSavedWindowState() const;
    void saveWindowState(const juce::String& state);

private:
    class GearButton : public juce::Component
    {
    public:
        GearButton()
        {
            setMouseCursor(juce::MouseCursor::PointingHandCursor);
        }
        void paint(juce::Graphics& g) override
        {
            auto b = getLocalBounds().reduced(juce::roundToInt(getWidth() * 0.12f)).toFloat();
            auto cx = b.getCentreX(), cy = b.getCentreY();
            float size = juce::jmin(b.getWidth(), b.getHeight());
            float s = size / 1024.0f;

            juce::Path gear;
            gear.setUsingNonZeroWinding(false);

            gear.addEllipse(511.92f - 162.0f, 512.032f - 162.0f, 324.0f, 324.0f);

            gear.startNewSubPath(836.624f, 605.056f);
            gear.lineTo(807.44f, 675.36f);
            gear.lineTo(866.384f, 791.104f);
            gear.lineTo(794.192f, 863.296f);
            gear.lineTo(675.76f, 807.36f);
            gear.lineTo(605.456f, 836.224f);
            gear.lineTo(569.776f, 945.472f);
            gear.lineTo(565.2f, 959.968f);
            gear.lineTo(463.184f, 959.968f);
            gear.lineTo(419.024f, 836.64f);
            gear.lineTo(348.72f, 807.648f);
            gear.lineTo(232.816f, 866.336f);
            gear.lineTo(160.656f, 794.208f);
            gear.lineTo(216.528f, 675.712f);
            gear.lineTo(187.568f, 605.472f);
            gear.lineTo(64.048f, 565.152f);
            gear.lineTo(64.048f, 463.168f);
            gear.lineTo(187.44f, 418.944f);
            gear.lineTo(216.4f, 348.768f);
            gear.lineTo(164.496f, 246.304f);
            gear.lineTo(157.648f, 232.864f);
            gear.lineTo(229.712f, 160.8f);
            gear.lineTo(348.304f, 216.64f);
            gear.lineTo(418.512f, 187.616f);
            gear.lineTo(454.16f, 78.432f);
            gear.lineTo(458.768f, 63.968f);
            gear.lineTo(560.784f, 63.968f);
            gear.lineTo(604.976f, 187.424f);
            gear.lineTo(675.088f, 216.448f);
            gear.lineTo(791.152f, 157.632f);
            gear.lineTo(863.28f, 229.696f);
            gear.lineTo(807.408f, 348.096f);
            gear.lineTo(836.272f, 418.432f);
            gear.lineTo(960.016f, 458.688f);
            gear.lineTo(960.016f, 560.64f);
            gear.lineTo(836.656f, 605.024f);
            gear.closeSubPath();

            gear.applyTransform(juce::AffineTransform::scale(s, s)
                .translated(cx - 512.0f * s, cy - 512.0f * s));

            g.setColour(juce::Colours::lightgrey);
            g.fillPath(gear);
        }
        void mouseDown(const juce::MouseEvent&) override
        {
            if (onClick)
                onClick();
        }
        std::function<void()> onClick;
    };

    class LoudnessLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        juce::Label* createSliderTextBox (juce::Slider& s) override
        {
            auto* l = juce::LookAndFeel_V4::createSliderTextBox (s);
            l->setFont (juce::Font (juce::FontOptions (fontHeight)));
            return l;
        }

        juce::Font getTextButtonFont (juce::TextButton&, int) override
        {
            return juce::Font (juce::FontOptions (fontHeight));
        }

        void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override
        {
            auto fontSize = fontHeight;
            auto tickWidth = fontSize * 1.3f;

            drawTickBox (g, button, 4.0f, ((float) button.getHeight() - tickWidth) * 0.5f,
                         tickWidth, tickWidth,
                         button.getToggleState(), button.isEnabled(),
                         shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);

            g.setColour (button.findColour (juce::ToggleButton::textColourId));
            g.setFont (juce::Font (juce::FontOptions (fontSize)));
            g.drawFittedText (button.getButtonText(),
                              button.getLocalBounds().withTrimmedLeft (juce::roundToInt (tickWidth) + 10)
                                                     .withTrimmedRight (2),
                              juce::Justification::centredLeft, 10);
        }

        void drawTickBox (juce::Graphics& g, juce::Component& component,
                          float x, float y, float w, float h,
                          bool ticked, bool, bool, bool) override
        {
            auto box = juce::Rectangle<float>(x, y, w, h);

            if (ticked)
            {
                g.setColour (component.findColour (juce::ToggleButton::tickColourId));
                g.fillRoundedRectangle (box, 3.0f);
                g.setColour (juce::Colours::black.withAlpha (0.85f));
                auto tick = getTickShape (0.95f);
                g.fillPath (tick, tick.getTransformToScaleToFit (box.reduced (2.0f, 2.5f), false));
            }
            else
            {
                g.setColour (component.findColour (juce::ToggleButton::tickDisabledColourId));
                g.drawRoundedRectangle (box, 3.0f, 1.0f);
            }
        }

        float fontHeight = 13.0f;
    };

    class KnobLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                               float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                               juce::Slider&) override
        {
            auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (1.0f);
            auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
            auto centreX = bounds.getCentreX();
            auto centreY = bounds.getCentreY();
            auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

            const float arcThickness = juce::jmax (2.0f, radius * 0.12f);
            auto arcRadius = radius - arcThickness * 0.5f;
            auto knobRadius = juce::jmax (3.0f, radius - arcThickness - 2.0f);

            juce::Path track;
            track.addCentredArc (centreX, centreY, arcRadius, arcRadius, 0.0f,
                                 rotaryStartAngle, rotaryEndAngle, true);
            g.setColour (juce::Colours::grey.withAlpha (0.3f));
            g.strokePath (track, juce::PathStrokeType (arcThickness, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));

            juce::Path valueArc;
            valueArc.addCentredArc (centreX, centreY, arcRadius, arcRadius, 0.0f,
                                    rotaryStartAngle, angle, true);
            g.setColour (juce::Colours::lightgrey);
            g.strokePath (valueArc, juce::PathStrokeType (arcThickness, juce::PathStrokeType::curved,
                                                          juce::PathStrokeType::rounded));

            auto body = juce::Rectangle<float> (knobRadius * 2.0f, knobRadius * 2.0f)
                            .withCentre ({ centreX, centreY });
            g.setColour (juce::Colour (0xff303030));
            g.fillEllipse (body);
            g.setColour (juce::Colours::grey.withAlpha (0.6f));
            g.drawEllipse (body, 1.0f);

            auto pointerThickness = juce::jmax (1.5f, knobRadius * 0.14f);
            auto pointerInset = juce::jmax (2.0f, knobRadius * 0.16f);
            auto pointerLength = juce::jmax (2.0f, knobRadius - pointerInset * 2.0f);
            juce::Path pointer;
            pointer.addRoundedRectangle (-pointerThickness * 0.5f, -knobRadius + pointerInset,
                                         pointerThickness, pointerLength, pointerThickness * 0.5f);
            pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centreX, centreY));
            g.setColour (juce::Colours::white);
            g.fillPath (pointer);
        }
    };

    static constexpr float sectionTitleFont = 13.0f;

    void initializeISO226Filter(double sampleRate);
    void updateFreqResponse(double sampleRate);
    void updateSpectrum();
    void rebuildFilter();
    void setUIScale(float scale);
    std::vector<float> buildIR(double sampleRate);
    void updateLoudnessReadouts();
    void resetLoudness();
    void openMidiDevice(const juce::String& identifier);
    juce::StringArray getAsioDeviceNames();
    void selectAsioDevice(const juce::String& deviceName);
    void tryReconnectAsioDevice();

    float inputLevels[6] = {};
    float outputLevels[6] = {};
    float meterInDisp[6] = {};
    float meterOutDisp[6] = {};
    float meterInPeak[6] = {};
    float meterOutPeak[6] = {};
    int meterInPeakHold[6] = {};
    int meterOutPeakHold[6] = {};
    juce::ToggleButton bypassToggle;
    bool bypass = false;
    std::unique_ptr<juce::MidiInput> midiInput;
    juce::String selectedMidiDeviceId;
    juce::String selectedAsioDeviceName;
    juce::TextButton sourceLearnBtn{ "L" }, targetLearnBtn{ "L" };
    KnobLookAndFeel knobLnf;
    juce::Slider actualPhonSlider;
    juce::Slider targetPhonSlider;
    juce::Label actualTitle;
    juce::Label targetTitle;
    juce::Label appTitle;
    juce::Font vikingFont{ juce::FontOptions() };
    juce::Label actualPhonLabel;
    juce::Label targetPhonLabel;
    juce::Label phonUnitLabel;
    juce::Slider volumeSlider;
    juce::Label volumeLabel;
    juce::Label volumeTitle;
    juce::Label loudInputHeader;
    juce::Label loudPostIsoHeader;
    juce::Label loudOutputHeader;
    juce::Label loudStatNames[3][4];
    juce::Label loudStatValues[3][4];
    juce::TextButton volumeLearnBtn{ "L" };
    double actualPhon = 60.0;
    double targetPhon = 80.0;
    double masterVolume = 1.0;
    int midiSourceCC = -1, midiTargetCC = -1, midiVolumeCC = -1;
    bool learningForSource = false, learningForTarget = false, learningForVolume = false;
    double currentSampleRate = 0.0;
    juce::dsp::ProcessSpec spec;
    juce::dsp::Convolution convolutionL, convolutionR;
    juce::SharedResourcePointer<juce::TooltipWindow> tooltipWindow;
    juce::ApplicationProperties appProperties;

    std::vector<float> freqRespFrequencies;
    std::vector<float> freqRespDb;
    double nyquist = 0.0;

    enum class SpectrumMode { off = 0, input = 1, output = 2 };
    static constexpr int spectrumFftOrder = 13;
    static constexpr int spectrumFftSize  = 1 << spectrumFftOrder;
    static constexpr int spectrumNumBins  = spectrumFftSize / 2 + 1;
    SpectrumMode spectrumMode = SpectrumMode::output;
    std::atomic<int> spectrumAudioMode { (int)SpectrumMode::output };
    juce::dsp::FFT spectrumFft { spectrumFftOrder };
    juce::dsp::WindowingFunction<float> spectrumWindow { (size_t)spectrumFftSize,
                                                         juce::dsp::WindowingFunction<float>::hann };
    std::array<float, spectrumFftSize> spectrumRing {};
    std::atomic<int> spectrumWritePos { 0 };
    std::vector<float> spectrumFftData;
    std::vector<float> spectrumDb;

    juce::TextButton minimiseButton;
    juce::TextButton closeButton;
    GearButton settingsButton;
    juce::TextButton logButton{ "Log" };
    std::unique_ptr<LogWindow> logWindow;

    LoudnessNormalizer loudnessNormalizer;
    LoudnessLookAndFeel loudnessLnf;
    juce::ToggleButton loudnessToggle;
    juce::TextButton loudnessResetButton{ "Reset" };
    juce::Slider targetISlider, targetLraSlider, targetTpSlider;
    bool loudnessEnabled = false;
    float loudTargetI = -23.0f, loudTargetLra = 10.0f, loudTargetTp = -1.0f;
    float loudInM = LoudnessMeter::invalidValue, loudInI = LoudnessMeter::invalidValue;
    float loudInLra = LoudnessMeter::invalidValue, loudInTp = LoudnessMeter::invalidValue;
    float loudOutM = LoudnessMeter::invalidValue, loudOutI = LoudnessMeter::invalidValue;
    float loudOutLra = LoudnessMeter::invalidValue, loudOutTp = LoudnessMeter::invalidValue;
    float loudSrcM = LoudnessMeter::invalidValue, loudSrcI = LoudnessMeter::invalidValue;
    float loudSrcLra = LoudnessMeter::invalidValue, loudSrcTp = LoudnessMeter::invalidValue;
    float loudGainDb = 0.0f;

    float uiScale = 1.0f;
    bool noDeviceLogged = false;
    std::atomic<bool> audioProcessingReady { false };
    bool asioReconnectWarningLogged = false;
    juce::uint32 lastAudioDeviceRetryMs = 0;
    juce::CriticalSection audioDeviceStateLock;
    juce::String activeAudioDeviceName;
    juce::String asioReconnectDeviceName;
    juce::String lastDeviceName;
    juce::String lastMidiDeviceName;
    juce::ComponentDragger windowDragger;
    bool isDraggingWindow = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
