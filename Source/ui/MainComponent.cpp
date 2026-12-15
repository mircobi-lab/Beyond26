#include "ui/MainComponent.h"

#include "ui/MixerScreen.h"
#include "push2/Push2Protocol.h"
#include "ui/MBStudioLookAndFeel.h"

#include "BinaryData.h"

namespace beyond26
{
namespace
{
// Il telaio, il recesso e la linea incisa: tre pennellate, come sul pannello
// degli altri programmi.
void paintChassis (juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff151617), 0.0f, (float) area.getY(),
                                             juce::Colour (0xff0a0a0b), 0.0f, (float) area.getBottom(),
                                             false));
    g.fillRect (area);
}

void paintRecess (juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setColour (juce::Colour (0xff050506));
    g.fillRect (area);
    g.setColour (juce::Colour (0xff26282b));
    g.drawRect (area, 1);
}

void paintEngravedLine (juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setColour (juce::Colours::black);
    g.fillRect (area.getX(), area.getY(), area.getWidth(), 1);
    g.setColour (juce::Colour (0xff1f2023));
    g.fillRect (area.getX(), area.getY() + 1, area.getWidth(), 1);
}
} // namespace

MainComponent::MainComponent()
{
    font = juce::Typeface::createSystemTypefaceFor (BinaryData::BebasNeueRegular_ttf,
                                                    BinaryData::BebasNeueRegular_ttfSize);

    push.onEvent = [this] (const surface::PushEvent& e) { handlePush (e); };

    addAndMakeVisible (inputLabel);
    addAndMakeVisible (outputLabel);
    addAndMakeVisible (inputChoice);
    addAndMakeVisible (outputChoice);
    addAndMakeVisible (profileButton);
    addAndMakeVisible (flipButton);
    addAndMakeVisible (statusLine);

    statusLine.setJustificationType (juce::Justification::centredLeft);
    flipButton.setClickingTogglesState (true);

    profileButton.onClick = [this]
    {
        surface.setProfile (surface::nextProfile (surface.profile()));
        notice = juce::String (surface::profileName (surface.profile()));
        noticeTicks = 40;
    };
    flipButton.onClick = [this] { surface.setFlip (flipButton.getToggleState()); };

    inputChoice.onChange = [this] { openDawPorts(); };
    outputChoice.onChange = [this] { openDawPorts(); };

    refreshPortLists();
    openDawPorts();

    setSize (720, 300);
    startTimerHz (20);
}

MainComponent::~MainComponent()
{
    stopTimer();
    if (fromDaw != nullptr)
        fromDaw->stop();
}

void MainComponent::refreshPortLists()
{
    const auto ins = juce::MidiInput::getAvailableDevices();
    const auto outs = juce::MidiOutput::getAvailableDevices();

    inputChoice.clear (juce::dontSendNotification);
    outputChoice.clear (juce::dontSendNotification);

    int id = 1;
    for (const auto& d : ins)
        inputChoice.addItem (d.name, id++);
    id = 1;
    for (const auto& d : outs)
        outputChoice.addItem (d.name, id++);
}

void MainComponent::openDawPorts()
{
    if (fromDaw != nullptr)
        fromDaw->stop();
    fromDaw = nullptr;
    toDaw = nullptr;
    virtualPorts = false;

    // Su Mac e su Linux la porta ce la facciamo noi e il programma di montaggio
    // la trova da sola. Su Windows il sistema non lo permette: li' serve una
    // porta ad anello (loopMIDI e simili) e si sceglie qui sotto.
    toDaw = juce::MidiOutput::createNewDevice ("Beyond26");
    fromDaw = juce::MidiInput::createNewDevice ("Beyond26", this);

    if (toDaw != nullptr && fromDaw != nullptr)
    {
        virtualPorts = true;
        fromDaw->start();
        return;
    }

    toDaw = nullptr;
    fromDaw = nullptr;

    const auto ins = juce::MidiInput::getAvailableDevices();
    const auto outs = juce::MidiOutput::getAvailableDevices();

    const int inIndex = inputChoice.getSelectedItemIndex();
    const int outIndex = outputChoice.getSelectedItemIndex();

    if (juce::isPositiveAndBelow (inIndex, ins.size()))
        fromDaw = juce::MidiInput::openDevice (ins[inIndex].identifier, this);
    if (juce::isPositiveAndBelow (outIndex, outs.size()))
        toDaw = juce::MidiOutput::openDevice (outs[outIndex].identifier);

    if (fromDaw != nullptr)
        fromDaw->start();
}

void MainComponent::sendToDaw (const mcu::Bytes& b)
{
    if (toDaw == nullptr || b.empty())
        return;

    if (b.front() == 0xF0)
        toDaw->sendMessageNow (juce::MidiMessage::createSysExMessage (b.data() + 1, (int) b.size() - 2));
    else
        toDaw->sendMessageNow (juce::MidiMessage (b.data(), (int) b.size()));
}

void MainComponent::handlePush (const surface::PushEvent& e)
{
    for (const auto& m : surface.fromPush (e))
        sendToDaw (m);
}

void MainComponent::handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage& m)
{
    surface.fromDaw (m.getRawData(), m.getRawDataSize());
}

juce::String MainComponent::dawDescription() const
{
    if (virtualPorts)
        return "PORTA BEYOND26 APERTA";
    if (toDaw != nullptr && fromDaw != nullptr)
        return "PORTA SCELTA A MANO";
    return "NESSUNA PORTA VERSO IL PROGRAMMA";
}

void MainComponent::timerCallback()
{
    // Luci dei pad
    for (int row = 0; row < 8; ++row)
        for (int col = 0; col < 8; ++col)
            push.setPadLight (row, col, surface.padLight (row, col));

    // Luci dei tasti: solo quelli che fanno qualcosa in questo profilo
    for (int cc = 0; cc < 128; ++cc)
    {
        if (surface.noteForButton (cc) < 0)
            continue;
        const auto led = surface.buttonLight (cc);
        push.setButtonLight (cc, led != mcu::Led::off, led == mcu::Led::blink);
    }

    if (noticeTicks > 0 && --noticeTicks == 0)
        notice.clear();

    screen = renderMixerScreen (surface.mixer(),
                                juce::String (surface::profileName (surface.profile())),
                                notice, font);
    push.setImage (screen);

    const juce::String pushState = push.isConnected()
                                     ? "PUSH 2 COLLEGATO, " + push.portDescription()
                                     : "PUSH 2 NON TROVATO";
    const juce::String life = surface.mixer().anySignOfLife() ? "IL PROGRAMMA PARLA"
                                                             : "IL PROGRAMMA NON HA ANCORA PARLATO";
    statusLine.setText (pushState + "   " + dawDescription() + "   " + life,
                        juce::dontSendNotification);
    repaint();
}

void MainComponent::paint (juce::Graphics& g)
{
    paintChassis (g, getLocalBounds());

    auto area = getLocalBounds().reduced (12);
    brand.paintPrinted (g, area.removeFromTop (34), "BEYOND26");

    area.removeFromTop (6);
    paintEngravedLine (g, area.removeFromTop (2));
    area.removeFromTop (84);                 // dove stanno i comandi

    auto preview = area.removeFromTop (96);
    paintRecess (g, preview);
    if (screen.isValid())
        g.drawImage (screen, preview.reduced (4).toFloat(), juce::RectanglePlacement::centred);

    brand.paintDebossed (g, getLocalBounds().removeFromBottom (26).removeFromRight (150).reduced (4));
}

void MainComponent::resized()
{
    auto area = getLocalBounds().reduced (12);
    area.removeFromTop (34 + 6 + 2);

    auto row = area.removeFromTop (24);
    inputLabel.setBounds (row.removeFromLeft (40));
    inputChoice.setBounds (row.removeFromLeft (260));
    row.removeFromLeft (10);
    profileButton.setBounds (row.removeFromLeft (110));

    area.removeFromTop (6);
    row = area.removeFromTop (24);
    outputLabel.setBounds (row.removeFromLeft (40));
    outputChoice.setBounds (row.removeFromLeft (260));
    row.removeFromLeft (10);
    flipButton.setBounds (row.removeFromLeft (110));

    area.removeFromTop (6);
    statusLine.setBounds (area.removeFromTop (18));
}
} // namespace beyond26
