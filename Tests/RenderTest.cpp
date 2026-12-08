// Arnés de prueba: renderiza cada preset a WAV, mide picos/RMS/NaN y captura la interfaz a PNG.
// Uso: CymaticsRender <carpeta_salida>
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

static void writeWav (const juce::File& f, const juce::AudioBuffer<float>& buf, double sr)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::FileOutputStream> os (f.createOutputStream());
    if (os == nullptr) return;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), sr, 2, 24, {}, 0));
    if (w == nullptr) return;
    os.release();
    w->writeFromAudioSampleBuffer (buf, 0, buf.getNumSamples());
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File out (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    out.createDirectory();

    const double sr = 48000.0;
    const int block = 512;
    CymaticsProcessor proc;
    proc.setPlayConfigDetails (0, 2, sr, block);
    proc.prepareToPlay (sr, block);

    bool ok = true;
    const int chord[4] = { 50, 57, 62, 65 };   // Re menor 7 abierto
    std::printf ("%-34s %8s %8s %8s\n", "preset", "peak", "rms", "tail");

    for (int p = 0; p < cymatics::kNumPresets; ++p)
    {
        proc.setCurrentProgram (p);
        proc.prepareToPlay (sr, block);            // limpia colas entre presets
        const bool arp = cymatics::kPresets[p].arpMode != 0;
        const bool hold = cymatics::kPresets[p].hold;
        const double seconds = 10.0;
        const int total = (int) (seconds * sr);
        const int offAt = (int) (5.0 * sr);
        juce::AudioBuffer<float> all (2, total);
        all.clear();

        for (int pos = 0; pos < total; pos += block)
        {
            const int n = juce::jmin (block, total - pos);
            juce::AudioBuffer<float> buf (2, n);
            juce::MidiBuffer midi;
            if (pos == 0)
            {
                if (arp) midi.addEvent (juce::MidiMessage::noteOn (1, 50, (juce::uint8) 100), 0);
                else for (int k : chord) midi.addEvent (juce::MidiMessage::noteOn (1, k, (juce::uint8) 100), 0);
                midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, 30), 0);
            }
            if (pos <= offAt && offAt < pos + n)
            {
                if (arp) midi.addEvent (juce::MidiMessage::noteOff (1, 50), offAt - pos);
                else for (int k : chord) midi.addEvent (juce::MidiMessage::noteOff (1, k), offAt - pos);
                if (hold) // con HOLD las notas siguen: soltamos todo para medir la cola
                    midi.addEvent (juce::MidiMessage::allNotesOff (1), offAt - pos);
            }
            proc.processBlock (buf, midi);
            for (int c = 0; c < 2; ++c) all.copyFrom (c, pos, buf, c, 0, n);
        }

        float peak = 0; double sum = 0; bool nan = false;
        for (int c = 0; c < 2; ++c)
        {
            auto* d = all.getReadPointer (c);
            for (int i = 0; i < total; ++i)
            {
                if (! std::isfinite (d[i])) nan = true;
                peak = juce::jmax (peak, std::abs (d[i]));
                sum += (double) d[i] * d[i];
            }
        }
        const float rms = (float) std::sqrt (sum / (2.0 * total));
        const float tail = all.getRMSLevel (0, total - (int) sr, (int) sr);
        const auto name = proc.getProgramName (p);
        std::printf ("%-34s %8.3f %8.3f %8.4f%s\n", name.toRawUTF8(), peak, rms, tail, nan ? "  NaN!" : "");
        if (nan || peak < 0.02f) ok = false;

        auto file = out.getChildFile (juce::String (p + 1).paddedLeft ('0', 2) + "_" +
                                      name.replaceCharacters (" ", "_").removeCharacters ("-") + ".wav");
        writeWav (file, all, sr);
    }

    // captura de interfaz: un estilo por imagen para revisar los acentos
    for (int p : { 0, 4, 7, 9, 15, 21 })
    {
        proc.setCurrentProgram (p);
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        // alimentar algo de audio para que el cymatics y el scope tengan vida
        for (int i = 0; i < 60; ++i)
        {
            juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi;
            if (i == 0) for (int k : chord) midi.addEvent (juce::MidiMessage::noteOn (1, k, (juce::uint8) 100), 0);
            proc.processBlock (buf, midi);
        }
        auto* me = dynamic_cast<CymaticsEditor*> (ed.get());
        for (int i = 0; i < 45; ++i)   // deja correr el timer de la UI con audio sonando
        {
            for (int k = 0; k < 3; ++k) { juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi; proc.processBlock (buf, midi); }
            juce::MessageManager::getInstance()->runDispatchLoopUntil (34);
            juce::ignoreUnused (me);
        }
        ed->resized();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::PNGImageFormat png;
        auto f = out.getChildFile ("ui_" + juce::String (p + 1) + ".png");
        f.deleteFile();
        if (auto os = f.createOutputStream()) png.writeImageToStream (img, *os);
        juce::MidiBuffer off; off.addEvent (juce::MidiMessage::allNotesOff (1), 0);
        juce::AudioBuffer<float> b (2, block); proc.processBlock (b, off);
    }

    std::printf (ok ? "OK\n" : "FALLO\n");
    return ok ? 0 : 1;
}
