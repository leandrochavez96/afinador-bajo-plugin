#include "PluginEditor.h"

namespace
{
    const juce::Colour bg      { 0xff0d0f12 };
    const juce::Colour panel   { 0xff171a1f };
    const juce::Colour mute    { 0xff8a93a0 };
    const juce::Colour line    { 0xff2a2f37 };
    const juce::Colour okCol   { 0xff3ddc84 };
    const juce::Colour warnCol { 0xffffb020 };
    const juce::Colour badCol  { 0xffff4d5e };
    const char* noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    constexpr float tolerance = 3.0f;
}

AfinadorEditor::AfinadorEditor (AfinadorProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    a4Slider.setSliderStyle (juce::Slider::IncDecButtons);
    a4Slider.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 60, 28);
    a4Slider.setTextValueSuffix (" Hz");
    addAndMakeVisible (a4Slider);

    a4Label.setText ("La (A4)", juce::dontSendNotification);
    a4Label.setColour (juce::Label::textColourId, mute);
    addAndMakeVisible (a4Label);

    channelBox.addItemList (juce::StringArray { "Mezcla L+R", "Entrada 1 (L)", "Entrada 2 (R)" }, 1);
    addAndMakeVisible (channelBox);
    addAndMakeVisible (muteButton);

    a4Att      = std::make_unique<APVTS::SliderAttachment>   (proc.apvts, "a4", a4Slider);
    channelAtt = std::make_unique<APVTS::ComboBoxAttachment> (proc.apvts, "channel", channelBox);
    muteAtt    = std::make_unique<APVTS::ButtonAttachment>   (proc.apvts, "mute", muteButton);

    setResizable (true, true);
    setResizeLimits (420, 300, 1200, 800);
    setSize (560, 360);
    startTimerHz (30);
}

AfinadorEditor::~AfinadorEditor()
{
    stopTimer();
}

void AfinadorEditor::timerCallback()
{
    shownHz = proc.detectedHz.load();
    shownLevel = proc.level.load();
    repaint();
}

void AfinadorEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);

    auto area = getLocalBounds().reduced (12);
    area.removeFromBottom (48);
    g.setColour (panel);
    g.fillRoundedRectangle (area.toFloat(), 14.0f);

    const float cx = (float) area.getCentreX();
    const float h = (float) area.getHeight();
    const float a4 = proc.apvts.getRawParameterValue ("a4")->load();

    if (shownHz > 0.0f)
    {
        const float midi = 69.0f + 12.0f * std::log2 (shownHz / a4);
        const int m = (int) std::lround (midi);
        const float cents = (midi - (float) m) * 100.0f;
        const auto col = std::abs (cents) <= tolerance ? okCol : std::abs (cents) <= 15.0f ? warnCol : badCol;

        // nota
        const float noteSize = juce::jmin (h * 0.40f, 150.0f);
        const juce::String name (noteNames[((m % 12) + 12) % 12]);
        juce::Font big (juce::FontOptions (noteSize, juce::Font::bold));
        g.setFont (big);
        g.setColour (col);
        const float top = (float) area.getY() + h * 0.04f;
        g.drawText (name, juce::Rectangle<float> (cx - 200.0f, top, 400.0f, noteSize), juce::Justification::centred);

        const float nameW = juce::GlyphArrangement::getStringWidth (big, name);
        g.setFont (juce::FontOptions (noteSize * 0.28f));
        g.setColour (mute);
        g.drawText (juce::String (m / 12 - 1),
                    juce::Rectangle<float> (cx + nameW * 0.5f + 2.0f, top + noteSize * 0.55f, 60.0f, noteSize * 0.4f),
                    juce::Justification::centredLeft);

        // escala
        const float sy = (float) area.getY() + h * 0.64f;
        const float sw = (float) area.getWidth() * 0.86f;
        const float sx = cx - sw * 0.5f;
        for (int c = -50; c <= 50; c += 10)
        {
            const float tx = sx + (float) (c + 50) / 100.0f * sw;
            if (c == 0) { g.setColour (okCol); g.fillRect (tx - 1.5f, sy - 22.0f, 3.0f, 44.0f); }
            else        { g.setColour (line);  g.fillRect (tx - 1.0f, sy - 12.0f, 2.0f, 24.0f); }
        }
        const float nx = sx + (juce::jlimit (-50.0f, 50.0f, cents) + 50.0f) / 100.0f * sw;
        g.setColour (col);
        g.fillRoundedRectangle (nx - 3.0f, sy - 30.0f, 6.0f, 60.0f, 3.0f);

        // textos
        juce::String txt = std::abs (cents) <= tolerance ? juce::String ("AFINADO")
                         : cents > 0 ? "+" + juce::String (cents, 1) + " cents  (afloja)"
                                     : juce::String (cents, 1) + " cents  (tensa)";
        g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
        g.drawText (txt, juce::Rectangle<float> ((float) area.getX(), sy + 34.0f, (float) area.getWidth(), 26.0f),
                    juce::Justification::centred);

        const float target = a4 * std::pow (2.0f, (float) (m - 69) / 12.0f);
        g.setFont (juce::FontOptions (15.0f));
        g.setColour (mute);
        g.drawText (juce::String (shownHz, 2) + " Hz   objetivo " + juce::String (target, 2) + " Hz",
                    juce::Rectangle<float> ((float) area.getX(), sy + 60.0f, (float) area.getWidth(), 22.0f),
                    juce::Justification::centred);
    }
    else
    {
        g.setColour (mute);
        g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
        g.drawText ("Toca una cuerda...", area, juce::Justification::centred);
    }

    // nivel
    auto lv = area.removeFromBottom (6).toFloat().reduced (14.0f, 0.0f).translated (0.0f, -10.0f);
    g.setColour (line);
    g.fillRect (lv);
    g.setColour (okCol);
    g.fillRect (lv.withWidth (lv.getWidth() * juce::jmin (1.0f, shownLevel * 2.0f)));
}

void AfinadorEditor::resized()
{
    auto row = getLocalBounds().reduced (12).removeFromBottom (36);
    a4Label.setBounds (row.removeFromLeft (60));
    a4Slider.setBounds (row.removeFromLeft (150));
    row.removeFromLeft (12);
    channelBox.setBounds (row.removeFromLeft (160));
    row.removeFromLeft (12);
    muteButton.setBounds (row);
}
