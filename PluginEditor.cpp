#include "PluginEditor.h"

AtenuadorVocalEditor::AtenuadorVocalEditor(AtenuadorVocalProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    struct ParamMeta { const char* id; const char* title; };
    const std::array<ParamMeta, 10> meta {{
        { "hpfFreq",    "Corte Graves" },
        { "bodyDb",     "Cuerpo 220Hz" },
        { "harshFreq",  "Frec. Chillona" },
        { "harshQ",     "Ancho (Q)" },
        { "threshDb",   "Umbral Pico" },
        { "maxCutDb",   "Atenuacion Max" },
        { "speedPct",   "Velocidad" },
        { "presenceDb", "Claridad" },
        { "airDb",      "Aire" },
        { "outGainDb",  "Salida" }
    }};

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& item = knobs[i];
        item.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        item.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 18);
        item.slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff38bdf8));
        item.slider.setColour(juce::Slider::thumbColourId, juce::Colour(0xfff8fafc));
        addAndMakeVisible(item.slider);

        item.label.setText(meta[i].title, juce::dontSendNotification);
        item.label.setJustificationType(juce::Justification::centred);
        item.label.setColour(juce::Label::textColourId, juce::Colour(0xffe2e8f0));
        addAndMakeVisible(item.label);

        item.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.apvts, meta[i].id, item.slider);
    }

    setSize(720, 390);
    startTimerHz(24);
}

void AtenuadorVocalEditor::timerCallback()
{
    meterReductionDb = processor.getCurrentReductionDb();
    repaint();
}

void AtenuadorVocalEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0f172a));

    g.setColour(juce::Colour(0xff1e293b));
    g.fillRoundedRectangle(16.0f, 12.0f, static_cast<float>(getWidth() - 32), 48.0f, 8.0f);

    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(19.0f, juce::Font::bold));
    g.drawText("ATENUADOR VOCAL PRO  |  Control Anti-Chillido + EQ", 28, 18, 460, 36, juce::Justification::centredLeft);

    // Medidor de reduccion dinamica en tiempo real
    g.setFont(juce::FontOptions(13.0f));
    g.setColour(juce::Colour(0xff94a3b8));
    g.drawText("Atenuacion activa: " + juce::String(meterReductionDb, 1) + " dB", getWidth() - 230, 18, 200, 36, juce::Justification::centredRight);
}

void AtenuadorVocalEditor::resized()
{
    const int cols = 5;
    const int rows = 2;
    const int marginX = 20;
    const int startY = 76;
    const int cellW = (getWidth() - marginX * 2) / cols;
    const int cellH = (getHeight() - startY - 16) / rows;

    for (int i = 0; i < static_cast<int>(knobs.size()); ++i)
    {
        const int r = i / cols;
        const int c = i % cols;
        const int x = marginX + c * cellW;
        const int y = startY + r * cellH;

        knobs[i].label.setBounds(x, y, cellW, 20);
        knobs[i].slider.setBounds(x + 8, y + 22, cellW - 16, cellH - 28);
    }
}
