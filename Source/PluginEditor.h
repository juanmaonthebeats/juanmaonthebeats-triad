#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
// Paleta JMB TRIAD (hardware 500-series)
namespace JMBColors
{
    // Fondo chassis (crema metalizado / brushed)
    const juce::Colour chassisTop    { 0xFFE8E2D4 };
    const juce::Colour chassisBottom { 0xFFB8B0A0 };
    const juce::Colour chassisDark   { 0xFF8F887A };

    // Panel modulo (crema mas claro para destacar)
    const juce::Colour panelTop    { 0xFFF2EDE0 };
    const juce::Colour panelBottom { 0xFFCDC6B4 };

    // Linea brushed
    const juce::Colour brushedLine { 0x15000000 };

    // Separador entre modulos
    const juce::Colour separator      { 0xFF2A2A2A };
    const juce::Colour separatorLight { 0xFFF8F3E5 };

    // Dorado JMB
    const juce::Colour gold       { 0xFFC9A961 };
    const juce::Colour goldLight  { 0xFFE8CF8A };
    const juce::Colour goldDark   { 0xFF8A7340 };
    const juce::Colour goldDeep   { 0xFF5E4F2B };

    // Knobs (cuerpo)
    const juce::Colour knobBodyTop    { 0xFF3A3A3A };
    const juce::Colour knobBodyBottom { 0xFF0E0E0E };
    const juce::Colour knobRim        { 0xFF5C5048 };
    const juce::Colour knobShadow     { 0xC0000000 };

    // Textos sobre chassis
    const juce::Colour textDark   { 0xFF1A1A1A };
    const juce::Colour textMuted  { 0xFF4A4A4A };
    const juce::Colour textOnDark { 0xFFE8E2D4 };

    // LED / Switch states
    const juce::Colour ledOff    { 0xFF3B2A14 };
    const juce::Colour ledOn     { 0xFFFFB84A };
    const juce::Colour ledRed    { 0xFFE24A4A };
    const juce::Colour ledGreen  { 0xFF52D178 };

    // VU meter
    const juce::Colour vuFaceTop    { 0xFFF4EBD1 };
    const juce::Colour vuFaceBottom { 0xFFD8CBA8 };
    const juce::Colour vuScale      { 0xFF1A1A1A };
    const juce::Colour vuScaleRed   { 0xFFBF2E2E };
    const juce::Colour vuNeedle     { 0xFF1A1A1A };
    const juce::Colour vuGlass      { 0x22FFFFFF };
}

//==============================================================================
// Screw (tornillo) decorativo estilo hardware real
class JMBScrew : public juce::Component
{
public:
    JMBScrew() { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override;
    void setSlotAngleDegrees (float deg) noexcept { slotAngleDeg = deg; repaint(); }
private:
    float slotAngleDeg { 32.0f };
};

//==============================================================================
// LookAndFeel con knobs 3D estilo UAD/hardware
class JMBLookAndFeel : public juce::LookAndFeel_V4
{
public:
    JMBLookAndFeel();

    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPosProportional,
                           float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;

    void drawToggleButton (juce::Graphics& g,
                           juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted,
                           bool shouldDrawButtonAsDown) override;

    void drawButtonBackground (juce::Graphics& g,
                               juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;

    juce::Font getPopupMenuFont() override;
    juce::Font getLabelFont (juce::Label&) override;

    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override;
    void drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area,
                            bool isSeparator, bool isActive, bool isHighlighted,
                            bool isTicked, bool hasSubMenu, const juce::String& text,
                            const juce::String& shortcutKeyText, const juce::Drawable* icon,
                            const juce::Colour* textColour) override;
};

//==============================================================================
// VU Meter analogico (aguja + escala)
// Calibracion: 0 VU = -18 dBFS (sweet spot +4 dBu)
class JMBVUMeter : public juce::Component, private juce::Timer
{
public:
    JMBVUMeter();
    ~JMBVUMeter() override = default;

    void paint (juce::Graphics& g) override;

    // Entrada de niveles dBFS (actualizados por el editor)
    void setLevelsDbfs (float left, float right) noexcept;

private:
    void timerCallback() override;

    // dbfs -> dB VU (0 VU = -18 dBFS)
    static float dbfsToVU (float dbfs) noexcept { return dbfs + 18.0f; }

    // Normalizar -20 VU..+3 VU a 0..1
    static float vuToNormalised (float vu) noexcept
    {
        return juce::jlimit (0.0f, 1.0f, (vu + 20.0f) / 23.0f);
    }

    // Suavizado tipo VU clasico (ballistics ~300ms)
    float smoothedNorm { 0.0f };
    float targetNorm   { 0.0f };

    // Pico instantaneo para "red peak LED"
    float peakHoldDb  { -100.0f };
    int   peakHoldCountdown { 0 };
};

//==============================================================================
// Un modulo (banda) con el panel, screws, knobs, crossover slider
class JMBBandModule : public juce::Component
{
public:
    enum class BandKind { Low, Mid, High };

    JMBBandModule (JMBTriadAudioProcessor& p, BandKind kind, const juce::String& title);
    ~JMBBandModule() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

    const juce::String title;
    const BandKind     bandKind;

private:
    JMBTriadAudioProcessor& processor;

    JMBScrew screwTL, screwTR, screwBL, screwBR;

    // Knobs principales
    juce::Slider driveKnob, clipKnob, mixKnob;
    juce::Label  driveLabel, clipLabel, mixLabel;

    // Crossover (solo en Low y High)
    juce::Slider xoSlider;
    juce::Label  xoLabel;
    bool         hasCrossover { false };
    juce::String crossoverParamId;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SA> driveAtt, clipAtt, mixAtt, xoAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JMBBandModule)
};

//==============================================================================
// Editor principal
class JMBTriadAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit JMBTriadAudioProcessorEditor (JMBTriadAudioProcessor&);
    ~JMBTriadAudioProcessorEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

    // Tamanio base (100% zoom)
    static constexpr int BASE_WIDTH  = 820;
    static constexpr int BASE_HEIGHT = 580;

    void setZoomFactor (float factor);
    float getZoomFactor() const noexcept { return currentZoom; }

private:
    void timerCallback() override;
    void openZoomMenu();

    JMBTriadAudioProcessor& processor;
    JMBLookAndFeel          laf;

    // Zoom
    juce::TextButton zoomButton { "UI ZOOM" };
    float currentZoom { 1.0f };

    // Bypass
    juce::ToggleButton bypassButton { "BYPASS" };
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<BA> bypassAtt;

    // Master IO
    juce::Slider inputGainKnob, outputGainKnob;
    juce::Label  inputGainLabel, outputGainLabel;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SA> inputAtt, outputAtt;

    // VU
    JMBVUMeter vuMeter;
    juce::Label calibLabel;

    // 3 modulos
    JMBBandModule lowModule;
    JMBBandModule midModule;
    JMBBandModule highModule;

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JMBTriadAudioProcessorEditor)
};
