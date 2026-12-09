#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
// JMBScrew — tornillo decorativo con gradient radial
//==============================================================================
void JMBScrew::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (1.0f);
    const auto cx = bounds.getCentreX();
    const auto cy = bounds.getCentreY();
    const auto r  = bounds.getWidth() * 0.5f;

    // Sombra externa
    {
        juce::DropShadow ds { juce::Colours::black.withAlpha (0.45f), 3, { 0, 1 } };
        juce::Path p; p.addEllipse (bounds);
        ds.drawForPath (g, p);
    }

    // Cuerpo del tornillo con gradient radial (metal brillante)
    juce::ColourGradient grad (juce::Colour (0xFFDAD2BE), cx - r * 0.4f, cy - r * 0.4f,
                                juce::Colour (0xFF5A5346), cx + r * 0.6f, cy + r * 0.6f, true);
    g.setGradientFill (grad);
    g.fillEllipse (bounds);

    // Anillo externo
    g.setColour (juce::Colour (0xFF2A2621));
    g.drawEllipse (bounds, 0.8f);

    // Slot (ranura)
    const float slotLen = r * 1.3f;
    const float slotW  = juce::jmax (1.2f, r * 0.22f);

    juce::Path slot;
    slot.addRectangle (-slotLen * 0.5f, -slotW * 0.5f, slotLen, slotW);

    auto rotate = juce::AffineTransform::rotation (juce::degreesToRadians (slotAngleDeg))
                    .translated (cx, cy);

    g.setColour (juce::Colour (0xFF1A1710));
    g.fillPath (slot, rotate);

    // Highlight en el slot
    juce::Path slotHl;
    slotHl.addRectangle (-slotLen * 0.5f, -slotW * 0.5f - 0.5f, slotLen * 0.5f, 0.6f);
    g.setColour (juce::Colour (0x66FFFFFF));
    g.fillPath (slotHl, rotate);
}

//==============================================================================
// JMBLookAndFeel
//==============================================================================
JMBLookAndFeel::JMBLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId,       JMBColors::textDark);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId,    juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId,               JMBColors::textDark);
    setColour (juce::PopupMenu::backgroundColourId,     JMBColors::chassisDark);
    setColour (juce::PopupMenu::textColourId,           JMBColors::textOnDark);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, JMBColors::gold);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
}

juce::Font JMBLookAndFeel::getPopupMenuFont()
{
    return juce::Font (juce::FontOptions (13.0f).withStyle ("Bold"));
}

juce::Font JMBLookAndFeel::getLabelFont (juce::Label& label)
{
    return label.getFont();
}

void JMBLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                        int x, int y, int width, int height,
                                        float sliderPos,
                                        float rotaryStartAngle, float rotaryEndAngle,
                                        juce::Slider& slider)
{
    juce::ignoreUnused (slider);

    auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (3.0f);
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // 1) Sombra externa (drop shadow)
    {
        juce::DropShadow ds { JMBColors::knobShadow.withAlpha (0.6f), 8, { 0, 3 } };
        juce::Path p; p.addEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
        ds.drawForPath (g, p);
    }

    // 2) Anillo externo (bevel) con gradient metalico
    const float rimW = radius * 0.18f;
    juce::ColourGradient rimGrad (juce::Colour (0xFF6A5E50), cx - radius, cy - radius,
                                   juce::Colour (0xFF201C18), cx + radius, cy + radius, false);
    g.setGradientFill (rimGrad);
    g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

    // 3) Cuerpo del knob (gradient radial 3D)
    const float bodyR = radius - rimW;
    juce::ColourGradient bodyGrad (JMBColors::knobBodyTop, cx - bodyR * 0.4f, cy - bodyR * 0.5f,
                                    JMBColors::knobBodyBottom, cx + bodyR * 0.6f, cy + bodyR * 0.6f, true);
    g.setGradientFill (bodyGrad);
    g.fillEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);

    // 4) Highlight superior (brillo especular)
    juce::ColourGradient hlGrad (juce::Colour (0x88FFFFFF), cx, cy - bodyR * 0.7f,
                                  juce::Colour (0x00FFFFFF), cx, cy, false);
    g.setGradientFill (hlGrad);
    g.fillEllipse (cx - bodyR * 0.85f, cy - bodyR * 0.9f, bodyR * 1.7f, bodyR * 0.9f);

    // 5) Anillo interior oscuro
    g.setColour (juce::Colour (0xFF0A0A0A));
    g.drawEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);

    // 6) Ticks (marcas de escala alrededor)
    {
        const int numTicks = 11;
        for (int i = 0; i < numTicks; ++i)
        {
            const float t = (float) i / (float) (numTicks - 1);
            const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            const float r1 = radius + 2.0f;
            const float r2 = radius + 6.0f;
            const float x1 = cx + std::cos (a - juce::MathConstants<float>::halfPi) * r1;
            const float y1 = cy + std::sin (a - juce::MathConstants<float>::halfPi) * r1;
            const float x2 = cx + std::cos (a - juce::MathConstants<float>::halfPi) * r2;
            const float y2 = cy + std::sin (a - juce::MathConstants<float>::halfPi) * r2;
            g.setColour (JMBColors::textDark.withAlpha (0.55f));
            g.drawLine (x1, y1, x2, y2, 1.0f);
        }
    }

    // 7) Arco indicador dorado (de inicio al valor actual)
    {
        const float arcR = radius + 4.0f;
        juce::Path arc;
        arc.addCentredArc (cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (JMBColors::gold);
        g.strokePath (arc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    // 8) Indicador (linea del knob)
    {
        const float pointerLen = bodyR * 0.70f;
        const float pointerW   = juce::jmax (2.0f, bodyR * 0.14f);
        juce::Path pointer;
        pointer.addRoundedRectangle (-pointerW * 0.5f, -bodyR * 0.90f,
                                     pointerW, pointerLen, pointerW * 0.4f);
        g.setColour (JMBColors::goldLight);
        g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (cx, cy));

        // Punto central
        const float dotR = bodyR * 0.15f;
        juce::ColourGradient dotGrad (JMBColors::goldLight, cx - dotR * 0.4f, cy - dotR * 0.4f,
                                      JMBColors::goldDark,  cx + dotR * 0.5f, cy + dotR * 0.5f, true);
        g.setGradientFill (dotGrad);
        g.fillEllipse (cx - dotR, cy - dotR, dotR * 2.0f, dotR * 2.0f);
    }
}

void JMBLookAndFeel::drawToggleButton (juce::Graphics& g,
                                        juce::ToggleButton& button,
                                        bool shouldDrawButtonAsHighlighted,
                                        bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused (shouldDrawButtonAsDown);

    auto bounds = button.getLocalBounds().toFloat().reduced (2.0f);
    const bool isOn = button.getToggleState();

    // Fondo switch (negro con gradient)
    juce::ColourGradient bg (juce::Colour (0xFF2A2420), bounds.getX(), bounds.getY(),
                              juce::Colour (0xFF0A0806), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (bounds, 4.0f);

    // Borde
    g.setColour (juce::Colour (0xFF0A0806));
    g.drawRoundedRectangle (bounds, 4.0f, 1.0f);

    // LED a la izquierda
    const float ledR = juce::jmin (6.0f, bounds.getHeight() * 0.28f);
    const float ledCx = bounds.getX() + bounds.getHeight() * 0.42f;
    const float ledCy = bounds.getCentreY();

    const auto ledColour = isOn ? JMBColors::ledRed : JMBColors::ledOff;
    juce::ColourGradient ledGrad (ledColour.brighter (0.4f), ledCx - ledR * 0.4f, ledCy - ledR * 0.4f,
                                   ledColour.darker (0.6f), ledCx + ledR * 0.6f, ledCy + ledR * 0.6f, true);
    g.setGradientFill (ledGrad);
    g.fillEllipse (ledCx - ledR, ledCy - ledR, ledR * 2.0f, ledR * 2.0f);

    if (isOn)
    {
        // Glow del LED prendido
        g.setColour (ledColour.withAlpha (0.4f));
        g.fillEllipse (ledCx - ledR * 1.8f, ledCy - ledR * 1.8f, ledR * 3.6f, ledR * 3.6f);
    }

    // Texto
    g.setColour (isOn ? JMBColors::textOnDark : JMBColors::textOnDark.withAlpha (0.65f));
    g.setFont (juce::Font (juce::FontOptions (11.0f).withStyle ("Bold")));
    auto textBounds = bounds;
    textBounds.removeFromLeft (bounds.getHeight() * 0.85f);
    g.drawText (button.getButtonText(), textBounds.toNearestInt(),
                juce::Justification::centred, false);

    if (shouldDrawButtonAsHighlighted)
    {
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.fillRoundedRectangle (bounds, 4.0f);
    }
}

void JMBLookAndFeel::drawButtonBackground (juce::Graphics& g,
                                            juce::Button& button,
                                            const juce::Colour& backgroundColour,
                                            bool shouldDrawButtonAsHighlighted,
                                            bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused (backgroundColour);

    auto bounds = button.getLocalBounds().toFloat().reduced (1.5f);

    juce::ColourGradient bg (juce::Colour (0xFF2A2420), bounds.getX(), bounds.getY(),
                              juce::Colour (0xFF0A0806), bounds.getX(), bounds.getBottom(), false);

    if (shouldDrawButtonAsDown)
        bg = juce::ColourGradient (juce::Colour (0xFF0A0806), bounds.getX(), bounds.getY(),
                                     juce::Colour (0xFF2A2420), bounds.getX(), bounds.getBottom(), false);

    g.setGradientFill (bg);
    g.fillRoundedRectangle (bounds, 3.0f);

    g.setColour (juce::Colour (0xFF0A0806));
    g.drawRoundedRectangle (bounds, 3.0f, 1.0f);

    if (shouldDrawButtonAsHighlighted)
    {
        g.setColour (JMBColors::gold.withAlpha (0.14f));
        g.fillRoundedRectangle (bounds, 3.0f);
    }
}

void JMBLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h);
    juce::ColourGradient bg (juce::Colour (0xFF2A2420), 0.0f, 0.0f,
                              juce::Colour (0xFF151310), 0.0f, (float) h, false);
    g.setGradientFill (bg);
    g.fillRect (bounds);

    g.setColour (JMBColors::gold.withAlpha (0.5f));
    g.drawRect (bounds, 1.0f);
}

void JMBLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area,
                                         bool isSeparator, bool isActive, bool isHighlighted,
                                         bool isTicked, bool hasSubMenu, const juce::String& text,
                                         const juce::String& shortcutKeyText, const juce::Drawable* icon,
                                         const juce::Colour* textColour)
{
    juce::ignoreUnused (shortcutKeyText, icon, textColour);

    if (isSeparator)
    {
        auto r = area.toFloat().reduced (8.0f, 0.0f);
        g.setColour (JMBColors::gold.withAlpha (0.3f));
        g.drawHorizontalLine (static_cast<int> (r.getCentreY()), r.getX(), r.getRight());
        return;
    }

    if (isHighlighted && isActive)
    {
        g.setColour (JMBColors::gold.withAlpha (0.85f));
        g.fillRect (area);
    }

    g.setColour (isHighlighted && isActive ? juce::Colours::black : JMBColors::textOnDark);
    g.setFont (juce::Font (juce::FontOptions (13.0f).withStyle (isTicked ? "Bold" : "Regular")));
    auto r = area.reduced (14, 0);
    g.drawText (text, r, juce::Justification::centredLeft, false);

    if (isTicked)
    {
        g.setFont (juce::Font (juce::FontOptions (12.0f).withStyle ("Bold")));
        auto tickArea = area;
        g.drawText ("*", tickArea.removeFromLeft (14), juce::Justification::centredRight, false);
    }

    juce::ignoreUnused (hasSubMenu);
}

//==============================================================================
// JMBVUMeter
//==============================================================================
JMBVUMeter::JMBVUMeter()
{
    startTimerHz (30);
}

void JMBVUMeter::setLevelsDbfs (float left, float right) noexcept
{
    const float maxDb = juce::jmax (left, right);
    const float vu = dbfsToVU (maxDb);
    targetNorm = vuToNormalised (vu);

    if (maxDb > peakHoldDb)
    {
        peakHoldDb = maxDb;
        peakHoldCountdown = 30; // 1 segundo a 30 fps
    }
}

void JMBVUMeter::timerCallback()
{
    // Ballistics tipo VU clasico: ataque ~0.3s, release ~0.3s
    const float a = 0.12f;
    smoothedNorm += (targetNorm - smoothedNorm) * a;

    if (peakHoldCountdown > 0)
        --peakHoldCountdown;
    else
        peakHoldDb -= 0.6f; // decay suave

    repaint();
}

void JMBVUMeter::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // 1) Marco del vumetro (exterior metalico)
    {
        juce::DropShadow ds { juce::Colours::black.withAlpha (0.45f), 6, { 0, 2 } };
        juce::Path p; p.addRoundedRectangle (bounds.reduced (2.0f), 6.0f);
        ds.drawForPath (g, p);
    }
    juce::ColourGradient frameGrad (juce::Colour (0xFF5C544A), bounds.getX(), bounds.getY(),
                                      juce::Colour (0xFF1A1612), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (frameGrad);
    g.fillRoundedRectangle (bounds.reduced (1.0f), 6.0f);

    // 2) Cara interior (crema con gradient)
    auto face = bounds.reduced (8.0f);
    juce::ColourGradient faceGrad (JMBColors::vuFaceTop, face.getX(), face.getY(),
                                    JMBColors::vuFaceBottom, face.getX(), face.getBottom(), false);
    g.setGradientFill (faceGrad);
    g.fillRoundedRectangle (face, 3.0f);

    // Centro de rotacion de la aguja: abajo-centro, fuera un poco
    const float cx = face.getCentreX();
    const float cy = face.getBottom() + face.getHeight() * 0.35f;
    const float needleLen = face.getHeight() * 1.05f;

    // 3) Escala con marcas (-20, -10, -5, -3, 0, +3)
    struct Mark { float vu; const char* label; bool bold; bool red; };
    const Mark marks[] = {
        { -20, "-20", false, false },
        { -10, "-10", true,  false },
        { -7,  "",    false, false },
        { -5,  "-5",  false, false },
        { -3,  "-3",  false, false },
        {  0,  "0",   true,  false },
        { +1,  "",    false, true  },
        { +3,  "+3",  true,  true  }
    };

    for (const auto& m : marks)
    {
        const float norm = vuToNormalised (m.vu);
        const float ang = juce::jmap (norm, -0.78f, 0.78f);

        const float r1 = needleLen * 0.92f;
        const float r2 = needleLen * (m.bold ? 1.02f : 0.98f);

        const float x1 = cx + std::sin (ang) * r1;
        const float y1 = cy - std::cos (ang) * r1;
        const float x2 = cx + std::sin (ang) * r2;
        const float y2 = cy - std::cos (ang) * r2;

        g.setColour (m.red ? JMBColors::vuScaleRed : JMBColors::vuScale);
        g.drawLine (x1, y1, x2, y2, m.bold ? 1.6f : 1.0f);

        if (juce::String (m.label).isNotEmpty())
        {
            const float rT = needleLen * 0.84f;
            const float xT = cx + std::sin (ang) * rT;
            const float yT = cy - std::cos (ang) * rT;
            g.setColour (m.red ? JMBColors::vuScaleRed : JMBColors::vuScale);
            g.setFont (juce::Font (juce::FontOptions (m.bold ? 10.0f : 8.5f).withStyle ("Bold")));
            g.drawText (m.label, juce::Rectangle<float> (xT - 14, yT - 6, 28, 12),
                        juce::Justification::centred, false);
        }
    }

    // Arco de escala continuo
    {
        juce::Path arc;
        arc.addCentredArc (cx, cy, needleLen * 0.95f, needleLen * 0.95f,
                           0.0f, -0.78f, 0.78f, true);
        g.setColour (JMBColors::vuScale.withAlpha (0.55f));
        g.strokePath (arc, juce::PathStrokeType (0.8f));

        // Arco rojo (de 0 VU a +3 VU)
        const float a0 = juce::jmap (vuToNormalised (0.0f),  -0.78f, 0.78f);
        const float a1 = juce::jmap (vuToNormalised (3.0f), -0.78f, 0.78f);
        juce::Path arcRed;
        arcRed.addCentredArc (cx, cy, needleLen * 0.95f, needleLen * 0.95f,
                              0.0f, a0, a1, true);
        g.setColour (JMBColors::vuScaleRed);
        g.strokePath (arcRed, juce::PathStrokeType (2.0f));
    }

    // Logo/label del VU
    g.setColour (JMBColors::vuScale.withAlpha (0.7f));
    g.setFont (juce::Font (juce::FontOptions (10.0f).withStyle ("Bold")));
    g.drawText ("VU",
                juce::Rectangle<float> (face.getX(), face.getCentreY() - 4, face.getWidth(), 12),
                juce::Justification::centred, false);
    g.setFont (juce::Font (juce::FontOptions (8.0f)));
    g.drawText (juce::String (juce::CharPointer_UTF8 ("0 VU = +4 dBu")),
                juce::Rectangle<float> (face.getX(), face.getCentreY() + 8, face.getWidth(), 10),
                juce::Justification::centred, false);

    // 4) Aguja
    const float angle = juce::jmap (smoothedNorm, -0.78f, 0.78f);
    {
        juce::Path needle;
        needle.addTriangle (-1.3f, -needleLen * 0.95f,
                            1.3f, -needleLen * 0.95f,
                            0.0f, -needleLen * 0.15f);
        // Sombra
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillPath (needle, juce::AffineTransform::rotation (angle).translated (cx + 1.0f, cy + 1.0f));
        // Aguja real
        g.setColour (JMBColors::vuNeedle);
        g.fillPath (needle, juce::AffineTransform::rotation (angle).translated (cx, cy));
    }

    // 5) Pivot central
    {
        const float pR = 6.0f;
        juce::ColourGradient pivot (juce::Colour (0xFF3A332A), cx - 2.0f, cy - 2.0f,
                                     juce::Colour (0xFF0E0A06), cx + 3.0f, cy + 3.0f, true);
        g.setGradientFill (pivot);
        g.fillEllipse (cx - pR, cy - pR, pR * 2.0f, pR * 2.0f);
    }

    // 6) "Cristal" (highlight superior)
    {
        auto glassArea = face.withHeight (face.getHeight() * 0.35f);
        juce::ColourGradient glass (juce::Colour (0x44FFFFFF), glassArea.getX(), glassArea.getY(),
                                     juce::Colour (0x00FFFFFF), glassArea.getX(), glassArea.getBottom(), false);
        g.setGradientFill (glass);
        g.fillRoundedRectangle (glassArea, 3.0f);
    }

    // 7) LED de peak (si supera 0 VU durante hold)
    {
        const float peakVU = dbfsToVU (peakHoldDb);
        const bool peakOn = peakVU >= 0.0f;
        const float ledR = 4.5f;
        const float ledCx = face.getRight() - 12.0f;
        const float ledCy = face.getY() + 10.0f;
        const auto col = peakOn ? JMBColors::ledRed : JMBColors::ledOff;
        juce::ColourGradient gg (col.brighter (0.5f), ledCx - 1.0f, ledCy - 1.0f,
                                  col.darker (0.6f), ledCx + 2.0f, ledCy + 2.0f, true);
        g.setGradientFill (gg);
        g.fillEllipse (ledCx - ledR, ledCy - ledR, ledR * 2.0f, ledR * 2.0f);
        g.setFont (juce::Font (juce::FontOptions (7.5f).withStyle ("Bold")));
        g.setColour (JMBColors::vuScale.withAlpha (0.7f));
        g.drawText ("PEAK", juce::Rectangle<float> (ledCx - 24, ledCy + 6, 24, 10),
                    juce::Justification::centredRight, false);
    }
}

//==============================================================================
// JMBBandModule
//==============================================================================
JMBBandModule::JMBBandModule (JMBTriadAudioProcessor& p, BandKind kind, const juce::String& titleIn)
    : title (titleIn),
      bandKind (kind),
      processor (p)
{
    addAndMakeVisible (screwTL);
    addAndMakeVisible (screwTR);
    addAndMakeVisible (screwBL);
    addAndMakeVisible (screwBR);
    screwTL.setSlotAngleDegrees (24.0f);
    screwTR.setSlotAngleDegrees (-18.0f);
    screwBL.setSlotAngleDegrees (-33.0f);
    screwBR.setSlotAngleDegrees (12.0f);

    auto setupKnob = [this] (juce::Slider& k)
    {
        addAndMakeVisible (k);
        k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 16);
        k.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                               juce::MathConstants<float>::pi * 2.8f, true);
        k.setColour (juce::Slider::textBoxTextColourId, JMBColors::textDark);
    };

    auto setupLabel = [this] (juce::Label& l, const juce::String& text)
    {
        addAndMakeVisible (l);
        l.setText (text, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setFont (juce::Font (juce::FontOptions (10.5f).withStyle ("Bold")));
        l.setColour (juce::Label::textColourId, JMBColors::textDark);
    };

    setupKnob (driveKnob);
    setupKnob (clipKnob);
    setupKnob (mixKnob);

    setupLabel (driveLabel, "DRIVE");
    setupLabel (clipLabel,  "CLIP");
    setupLabel (mixLabel,   "MIX");

    juce::String prefix;
    switch (kind)
    {
        case BandKind::Low:  prefix = "low";  hasCrossover = true;  crossoverParamId = "xoLow";  break;
        case BandKind::Mid:  prefix = "mid";  hasCrossover = false; break;
        case BandKind::High: prefix = "high"; hasCrossover = true;  crossoverParamId = "xoHigh"; break;
    }

    driveAtt = std::make_unique<SA> (processor.apvts, prefix + "Drive", driveKnob);
    clipAtt  = std::make_unique<SA> (processor.apvts, prefix + "Clip",  clipKnob);
    mixAtt   = std::make_unique<SA> (processor.apvts, prefix + "Mix",   mixKnob);

    if (hasCrossover)
    {
        addAndMakeVisible (xoSlider);
        xoSlider.setSliderStyle (juce::Slider::LinearHorizontal);
        xoSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 16);
        xoSlider.setColour (juce::Slider::backgroundColourId, juce::Colour (0xFF2A2420));
        xoSlider.setColour (juce::Slider::trackColourId,      JMBColors::gold);
        xoSlider.setColour (juce::Slider::thumbColourId,      JMBColors::goldLight);
        xoSlider.setColour (juce::Slider::textBoxTextColourId, JMBColors::textDark);

        addAndMakeVisible (xoLabel);
        xoLabel.setJustificationType (juce::Justification::centredLeft);
        xoLabel.setFont (juce::Font (juce::FontOptions (9.5f).withStyle ("Bold")));
        xoLabel.setColour (juce::Label::textColourId, JMBColors::textDark);
        xoLabel.setText (kind == BandKind::Low ? "LOW/MID XO" : "MID/HIGH XO",
                         juce::dontSendNotification);

        xoAtt = std::make_unique<SA> (processor.apvts, crossoverParamId, xoSlider);
    }
}

JMBBandModule::~JMBBandModule() = default;

void JMBBandModule::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Panel crema vertical con gradient
    juce::ColourGradient panelGrad (JMBColors::panelTop, bounds.getX(), bounds.getY(),
                                      JMBColors::panelBottom, bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (panelGrad);
    g.fillRect (bounds);

    // Lineas brushed horizontales sutiles
    g.setColour (JMBColors::brushedLine);
    for (float y = bounds.getY(); y < bounds.getBottom(); y += 2.0f)
        g.drawHorizontalLine ((int) y, bounds.getX(), bounds.getRight());

    // Bordes laterales negros (separadores)
    g.setColour (JMBColors::separator);
    g.fillRect (bounds.withWidth (2.0f));
    g.fillRect (bounds.withLeft (bounds.getRight() - 2.0f));

    // Highlight interno (reflejo)
    g.setColour (JMBColors::separatorLight.withAlpha (0.6f));
    g.fillRect (bounds.withX (bounds.getX() + 2.0f).withWidth (1.0f));

    // Titulo con "placa" dorada
    auto titleArea = juce::Rectangle<float> (bounds.getX() + 30.0f, bounds.getY() + 10.0f,
                                               bounds.getWidth() - 60.0f, 22.0f);
    juce::ColourGradient titleGrad (JMBColors::goldLight, titleArea.getX(), titleArea.getY(),
                                      JMBColors::goldDark, titleArea.getX(), titleArea.getBottom(), false);
    g.setGradientFill (titleGrad);
    g.fillRoundedRectangle (titleArea, 3.0f);

    g.setColour (JMBColors::goldDeep);
    g.drawRoundedRectangle (titleArea, 3.0f, 0.8f);

    g.setColour (juce::Colour (0xFF1F1A10));
    g.setFont (juce::Font (juce::FontOptions (12.5f).withStyle ("Bold")));
    g.drawText (title, titleArea.toNearestInt(), juce::Justification::centred, false);

    // Numero de banda en esquina
    g.setColour (JMBColors::textMuted);
    g.setFont (juce::Font (juce::FontOptions (8.5f).withStyle ("Bold")));
    const juce::String bandNum = (bandKind == BandKind::Low)  ? "01"
                                : (bandKind == BandKind::Mid) ? "02" : "03";
    g.drawText (bandNum,
                juce::Rectangle<float> (bounds.getRight() - 32.0f, bounds.getBottom() - 16.0f, 28.0f, 12.0f).toNearestInt(),
                juce::Justification::centredRight, false);
}

void JMBBandModule::resized()
{
    auto bounds = getLocalBounds();

    const int screwSize = 14;
    const int screwPad  = 6;
    screwTL.setBounds (screwPad, screwPad, screwSize, screwSize);
    screwTR.setBounds (bounds.getWidth() - screwPad - screwSize, screwPad, screwSize, screwSize);
    screwBL.setBounds (screwPad, bounds.getHeight() - screwPad - screwSize, screwSize, screwSize);
    screwBR.setBounds (bounds.getWidth() - screwPad - screwSize,
                        bounds.getHeight() - screwPad - screwSize, screwSize, screwSize);

    bounds.removeFromTop (38);    // deja espacio al titulo
    bounds.removeFromBottom (24); // deja espacio a los screws + numero

    // DRIVE: knob grande centrado
    auto driveArea = bounds.removeFromTop (130);
    driveArea.reduce (20, 4);
    driveLabel.setBounds (driveArea.removeFromTop (14));
    driveKnob.setBounds (driveArea);

    // CLIP + MIX: 2 knobs lado a lado
    auto twoKnobsArea = bounds.removeFromTop (100);
    const int half = twoKnobsArea.getWidth() / 2;
    auto clipArea = twoKnobsArea.removeFromLeft (half).reduced (8, 4);
    auto mixArea  = twoKnobsArea.reduced (8, 4);

    clipLabel.setBounds (clipArea.removeFromTop (14));
    clipKnob.setBounds  (clipArea);

    mixLabel.setBounds (mixArea.removeFromTop (14));
    mixKnob.setBounds  (mixArea);

    // Crossover (si aplica)
    if (hasCrossover)
    {
        bounds.removeFromTop (4);
        auto xoArea = bounds.removeFromTop (34).reduced (12, 2);
        xoLabel.setBounds (xoArea.removeFromTop (12));
        xoSlider.setBounds (xoArea.reduced (0, 1));
    }
}

//==============================================================================
// JMBTriadAudioProcessorEditor
//==============================================================================
JMBTriadAudioProcessorEditor::JMBTriadAudioProcessorEditor (JMBTriadAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      lowModule  (p, JMBBandModule::BandKind::Low,  "LOW"),
      midModule  (p, JMBBandModule::BandKind::Mid,  "MID"),
      highModule (p, JMBBandModule::BandKind::High, "HIGH")
{
    setLookAndFeel (&laf);

    addAndMakeVisible (lowModule);
    addAndMakeVisible (midModule);
    addAndMakeVisible (highModule);
    addAndMakeVisible (vuMeter);

    // Botones del header
    addAndMakeVisible (zoomButton);
    zoomButton.setButtonText ("UI ZOOM 100%");
    zoomButton.onClick = [this]() { openZoomMenu(); };

    addAndMakeVisible (bypassButton);
    bypassAtt = std::make_unique<BA> (processor.apvts, "bypass", bypassButton);

    // Input / Output knobs
    auto setupMasterKnob = [this] (juce::Slider& k)
    {
        addAndMakeVisible (k);
        k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 16);
        k.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                               juce::MathConstants<float>::pi * 2.8f, true);
    };
    setupMasterKnob (inputGainKnob);
    setupMasterKnob (outputGainKnob);

    addAndMakeVisible (inputGainLabel);
    inputGainLabel.setText ("INPUT", juce::dontSendNotification);
    inputGainLabel.setJustificationType (juce::Justification::centred);
    inputGainLabel.setFont (juce::Font (juce::FontOptions (10.5f).withStyle ("Bold")));
    inputGainLabel.setColour (juce::Label::textColourId, JMBColors::textDark);

    addAndMakeVisible (outputGainLabel);
    outputGainLabel.setText ("OUTPUT", juce::dontSendNotification);
    outputGainLabel.setJustificationType (juce::Justification::centred);
    outputGainLabel.setFont (juce::Font (juce::FontOptions (10.5f).withStyle ("Bold")));
    outputGainLabel.setColour (juce::Label::textColourId, JMBColors::textDark);

    inputAtt  = std::make_unique<SA> (processor.apvts, "inputGain",  inputGainKnob);
    outputAtt = std::make_unique<SA> (processor.apvts, "outputGain", outputGainKnob);

    addAndMakeVisible (calibLabel);
    calibLabel.setText (juce::String (juce::CharPointer_UTF8 ("SWEET SPOT: 0 VU = +4 dBu (-18 dBFS)")),
                        juce::dontSendNotification);
    calibLabel.setJustificationType (juce::Justification::centred);
    calibLabel.setFont (juce::Font (juce::FontOptions (9.0f).withStyle ("Bold")));
    calibLabel.setColour (juce::Label::textColourId, JMBColors::textMuted);

    // Zoom inicial (desde state si hay)
    currentZoom = juce::jlimit (0.5f, 2.0f, processor.uiZoom.load());
    setSize (int (BASE_WIDTH * currentZoom), int (BASE_HEIGHT * currentZoom));
    setTransform (juce::AffineTransform::scale (currentZoom));
    zoomButton.setButtonText ("UI ZOOM " + juce::String ((int) (currentZoom * 100.0f)) + "%");

    startTimerHz (30);
}

JMBTriadAudioProcessorEditor::~JMBTriadAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void JMBTriadAudioProcessorEditor::setZoomFactor (float factor)
{
    currentZoom = juce::jlimit (0.5f, 2.0f, factor);
    processor.uiZoom.store (currentZoom);

    setTransform (juce::AffineTransform::scale (currentZoom));
    setSize (int (BASE_WIDTH * currentZoom), int (BASE_HEIGHT * currentZoom));
    zoomButton.setButtonText ("UI ZOOM " + juce::String ((int) (currentZoom * 100.0f)) + "%");
}

void JMBTriadAudioProcessorEditor::openZoomMenu()
{
    juce::PopupMenu m;
    const std::array<float, 6> options { 0.5f, 0.75f, 1.0f, 1.25f, 1.5f, 2.0f };
    for (float opt : options)
    {
        const int percent = static_cast<int> (opt * 100.0f);
        const juce::String label = juce::String (percent) + "%";
        const bool isCurrent = std::abs (opt - currentZoom) < 0.001f;
        m.addItem (percent, label, true, isCurrent);
    }

    m.setLookAndFeel (&laf);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&zoomButton),
                     [this] (int id)
                     {
                         if (id > 0)
                             setZoomFactor ((float) id / 100.0f);
                     });
}

void JMBTriadAudioProcessorEditor::timerCallback()
{
    vuMeter.setLevelsDbfs (processor.vuLevelL.load(), processor.vuLevelR.load());
}

void JMBTriadAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Fondo chassis con gradient metalizado
    juce::ColourGradient chassis (JMBColors::chassisTop, bounds.getX(), bounds.getY(),
                                   JMBColors::chassisBottom, bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (chassis);
    g.fillAll();

    // Brushed metal lines
    g.setColour (JMBColors::brushedLine.withAlpha (0.08f));
    for (float y = 0.0f; y < bounds.getHeight(); y += 2.0f)
        g.drawHorizontalLine ((int) y, bounds.getX(), bounds.getRight());

    // Top bar: franja oscura
    auto topBar = juce::Rectangle<float> (0.0f, 0.0f, bounds.getWidth(), 42.0f);
    juce::ColourGradient topGrad (juce::Colour (0xFF1F1A14), 0.0f, 0.0f,
                                   juce::Colour (0xFF0A0806), 0.0f, 42.0f, false);
    g.setGradientFill (topGrad);
    g.fillRect (topBar);

    // Linea dorada bajo top bar
    g.setColour (JMBColors::gold);
    g.fillRect (juce::Rectangle<float> (0.0f, 42.0f, bounds.getWidth(), 1.5f));

    // Titulo "JMB TRIAD"
    g.setColour (JMBColors::gold);
    g.setFont (juce::Font (juce::FontOptions (22.0f).withStyle ("Bold")));
    g.drawText ("JMB TRIAD", topBar.toNearestInt(), juce::Justification::centred, false);

    // Subtitulo
    g.setColour (JMBColors::goldLight.withAlpha (0.7f));
    g.setFont (juce::Font (juce::FontOptions (8.5f).withStyle ("Bold")));
    g.drawText ("MULTIBAND CLIPPER + HARMONIC SATURATOR",
                juce::Rectangle<int> (0, 28, (int) bounds.getWidth(), 12),
                juce::Justification::centred, false);

    // Linea dorada arriba del master section
    const int masterY = BASE_HEIGHT - 150;
    g.setColour (JMBColors::separator.withAlpha (0.5f));
    g.fillRect (juce::Rectangle<float> (12.0f, (float) masterY, bounds.getWidth() - 24.0f, 1.0f));

    // Fondo del master section: una cinta mas oscura
    auto masterBg = juce::Rectangle<float> (12.0f, (float) masterY + 2.0f,
                                              bounds.getWidth() - 24.0f, 140.0f);
    juce::ColourGradient mg (JMBColors::chassisBottom, masterBg.getX(), masterBg.getY(),
                              JMBColors::chassisDark, masterBg.getX(), masterBg.getBottom(), false);
    g.setGradientFill (mg);
    g.fillRoundedRectangle (masterBg, 4.0f);

    // Pie: marca JMB
    g.setColour (JMBColors::textDark.withAlpha (0.4f));
    g.setFont (juce::Font (juce::FontOptions (8.0f).withStyle ("Bold")));
    g.drawText (juce::String (juce::CharPointer_UTF8 ("JMB AUDIO LABS  -  v0.1.0")),
                juce::Rectangle<int> (12, BASE_HEIGHT - 14,
                                       (int) bounds.getWidth() - 24, 12),
                juce::Justification::centredLeft, false);
    g.drawText (juce::String (juce::CharPointer_UTF8 ("juanmaonthebeats.com.ar")),
                juce::Rectangle<int> (12, BASE_HEIGHT - 14,
                                       (int) bounds.getWidth() - 24, 12),
                juce::Justification::centredRight, false);
}

void JMBTriadAudioProcessorEditor::resized()
{
    auto bounds = juce::Rectangle<int> (0, 0, BASE_WIDTH, BASE_HEIGHT);

    // Top bar
    auto topBar = bounds.removeFromTop (42);
    zoomButton.setBounds   (topBar.removeFromLeft (120).reduced (10, 10));
    bypassButton.setBounds (topBar.removeFromRight (100).reduced (10, 10));

    // Master section (abajo)
    auto master = bounds.removeFromBottom (150);
    master.removeFromTop (6); // separador visual
    master.reduce (16, 6);

    // VU al centro, input y output a los lados
    auto masterLeft  = master.removeFromLeft (150);
    auto masterRight = master.removeFromRight (150);
    auto vuArea = master;

    inputGainLabel.setBounds (masterLeft.removeFromTop (18));
    inputGainKnob.setBounds  (masterLeft.reduced (18, 4));

    outputGainLabel.setBounds (masterRight.removeFromTop (18));
    outputGainKnob.setBounds  (masterRight.reduced (18, 4));

    auto calibArea = vuArea.removeFromBottom (14);
    calibLabel.setBounds (calibArea);
    vuMeter.setBounds    (vuArea.reduced (14, 2));

    // 3 modulos
    bounds.reduce (2, 4);
    const int modW = bounds.getWidth() / 3;
    lowModule.setBounds  (bounds.removeFromLeft (modW));
    midModule.setBounds  (bounds.removeFromLeft (modW));
    highModule.setBounds (bounds);
}
