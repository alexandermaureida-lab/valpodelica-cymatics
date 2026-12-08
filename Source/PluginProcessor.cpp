#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace cymatics;

static juce::String pct (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; }

juce::AudioProcessorValueTreeState::ParameterLayout CymaticsProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    juce::StringArray styles;
    for (auto& s : kStyles) styles.add (s.name);
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "style", 1 }, "Style", styles, 0));

    auto knob = [&] (const char* id, const char* name, float def)
    {
        p.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (0.0f, 1.0f), def,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    };
    knob ("tone",     "Tone",     0.5f);
    knob ("swirl",    "Swirl",    0.5f);
    knob ("drift",    "Drift",    0.55f);
    knob ("bloom",    "Bloom",    0.55f);
    knob ("shimmer",  "Shimmer",  0.45f);
    knob ("air",      "Air",      0.15f);
    knob ("res",      "Resonance",0.45f);
    knob ("phase",    "Phaser",   0.25f);
    knob ("ensemble", "Ensemble", 0.5f);
    knob ("width",    "Width",    0.85f);
    knob ("echo",     "Echo",     0.3f);
    knob ("space",    "Space",    0.65f);
    knob ("volume",   "Volume",   0.72f);
    knob ("glide",    "Glide",    0.0f);

    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "hold", 1 }, "Hold", false));

    juce::StringArray modes, rates, octs, scales;
    for (auto* m : kArpModeNames) modes.add (m);
    for (auto* r : kArpRateNames) rates.add (r);
    octs.addArray ({ "1 OCT", "2 OCT", "3 OCT", "4 OCT" });
    for (auto& s : kScales) scales.add (s.name);
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "arpMode", 1 }, "Arp Mode", modes, 0));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "arpRate", 1 }, "Arp Rate", rates, 3));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "arpOct", 1 },  "Arp Octaves", octs, 1));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "scale", 1 },   "Scale", scales, 0));

    return { p.begin(), p.end() };
}

CymaticsProcessor::CymaticsProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "CYMATICS", createLayout())
{
    setCurrentProgram (0);
}

bool CymaticsProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void CymaticsProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    engine.setParams (readParams());
}

Params CymaticsProcessor::readParams() const
{
    auto f = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    Params p;
    p.style    = (int) f ("style");
    p.tone     = f ("tone");    p.swirl = f ("swirl"); p.drift = f ("drift");
    p.bloom    = f ("bloom");   p.shimmer = f ("shimmer"); p.air = f ("air");
    p.res      = f ("res");     p.phase = f ("phase"); p.ensemble = f ("ensemble"); p.width = f ("width");
    p.echo     = f ("echo");    p.space = f ("space");
    p.volume   = f ("volume");  p.glide = f ("glide");
    p.hold     = f ("hold") > 0.5f;
    p.arpMode  = (int) f ("arpMode");
    p.arpRate  = (int) f ("arpRate");
    p.arpOct   = (int) f ("arpOct") + 1;
    p.scale    = (int) f ("scale");
    return p;
}

void CymaticsProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    auto p = readParams();
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm()) p.bpm = *bpm;
    engine.setParams (p);

    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : L;
    const int n = buffer.getNumSamples();
    int pos = 0;

    for (const auto meta : midi)
    {
        const int t = juce::jlimit (0, n, meta.samplePosition);
        if (t > pos) { engine.render (L + pos, R + pos, t - pos); pos = t; }
        const auto m = meta.getMessage();
        if (m.isNoteOn())                 engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff())           engine.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
        else if (m.isPitchWheel())        engine.setBend ((m.getPitchWheelValue() - 8192) / 8192.0f);
        else if (m.isController())
        {
            if (m.getControllerNumber() == 1)  engine.setModWheel (m.getControllerValue() / 127.0f);
            if (m.getControllerNumber() == 64) engine.setPedal (m.getControllerValue() >= 64);
        }
    }
    if (pos < n) engine.render (L + pos, R + pos, n - pos);
}

void CymaticsProcessor::setParam (const juce::String& id, float plainValue)
{
    if (auto* prm = apvts.getParameter (id))
        prm->setValueNotifyingHost (prm->convertTo0to1 (plainValue));
}

void CymaticsProcessor::setCurrentProgram (int index)
{
    index = juce::jlimit (0, kNumPresets - 1, index);
    currentProgram = index;
    currentProgramAtomic.store (index);
    const auto& pr = kPresets[index];
    setParam ("style", (float) pr.style);
    setParam ("tone", pr.tone);   setParam ("swirl", pr.swirl);  setParam ("drift", pr.drift);
    setParam ("bloom", pr.bloom); setParam ("shimmer", pr.shimmer); setParam ("air", pr.air);
    setParam ("res", pr.res);     setParam ("phase", pr.phase);  setParam ("ensemble", pr.ensemble);
    setParam ("width", pr.width); setParam ("echo", pr.echo);    setParam ("space", pr.space);
    setParam ("glide", pr.glide); setParam ("hold", pr.hold ? 1.0f : 0.0f);
    setParam ("arpMode", (float) pr.arpMode); setParam ("arpRate", (float) pr.arpRate);
    setParam ("arpOct", (float) (pr.arpOct - 1)); setParam ("scale", (float) pr.scale);
}

const juce::String CymaticsProcessor::getProgramName (int index)
{
    if (index < 0 || index >= kNumPresets) return {};
    return juce::String (kStyles[kPresets[index].style].name) + " - " + juce::String::fromUTF8 (kPresets[index].name);
}

void CymaticsProcessor::mutate()
{
    auto r = [this] (float a, float b) { return a + rng.nextFloat() * (b - a); };
    setParam ("tone", r (0.30f, 0.72f));  setParam ("swirl", r (0.25f, 0.85f));
    setParam ("drift", r (0.30f, 0.80f)); setParam ("bloom", r (0.35f, 0.85f));
    setParam ("shimmer", r (0.10f, 0.75f)); setParam ("air", r (0.05f, 0.50f));
    setParam ("res", r (0.30f, 0.75f));   setParam ("phase", r (0.0f, 0.8f));
    setParam ("ensemble", r (0.1f, 0.85f)); setParam ("width", r (0.6f, 1.0f));
    setParam ("echo", r (0.15f, 0.6f));   setParam ("space", r (0.4f, 0.9f));
}

void CymaticsProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void CymaticsProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            currentProgram = (int) vt.getProperty ("program", 0);
            currentProgramAtomic.store (currentProgram);
            apvts.replaceState (vt);
        }
}

juce::AudioProcessorEditor* CymaticsProcessor::createEditor() { return new CymaticsEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CymaticsProcessor(); }
