#include "PluginEditor.h"
#include <BinaryData.h>

using namespace cymatics;

namespace
{
const juce::Colour kBgTop    { 0xff202022 };
const juce::Colour kBgBottom { 0xff0c0c0d };
const juce::Colour kPanel    { 0xd0141415 };
const juce::Colour kText     { 0xfff3ede2 };
const juce::Colour kGold     { 0xfff0b03c };
const juce::Colour kDim      { 0xff9b948a };

juce::Font font (float size, bool bold = false)
{
    return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
}
} // namespace

// =====================================================================================
//  LookAndFeel
// =====================================================================================
CymaticsLAF::CymaticsLAF()
{
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff1e1e20));
    setColour (juce::ComboBox::textColourId, kText);
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0x40ffffff));
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff181819));
    setColour (juce::PopupMenu::textColourId, kText);
    setColour (juce::PopupMenu::headerTextColourId, kGold);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff3d3324));
    setColour (juce::Label::textColourId, kText);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff181819));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxTextColourId, kDim);
}

juce::Label* CymaticsLAF::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setColour (juce::Label::textColourId, kDim);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff1e1e20));
    l->setFont (font (11.0f));
    return l;
}

void CymaticsLAF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    const bool hot = s.isMouseOverOrDragging();

    // halo
    g.setGradientFill (juce::ColourGradient (accent.withAlpha (hot ? 0.35f : 0.18f), c.x, c.y,
                                             accent.withAlpha (0.0f), c.x + r * 1.1f, c.y, true));
    g.fillEllipse (c.x - r * 1.1f, c.y - r * 1.1f, r * 2.2f, r * 2.2f);

    // pista
    const float tr = r * 0.86f, th = r * 0.13f;
    juce::Path track; track.addCentredArc (c.x, c.y, tr, tr, 0, a0, a1, true);
    g.setColour (juce::Colour (0xff2b2b2d));
    g.strokePath (track, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // arco de valor con degradé
    juce::Path val; val.addCentredArc (c.x, c.y, tr, tr, 0, a0, ang, true);
    juce::ColourGradient grad (accent.darker (0.7f), c.x - r, c.y + r, accent.brighter (0.35f), c.x + r, c.y - r, false);
    g.setGradientFill (grad);
    g.strokePath (val, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // cuerpo
    const float br = r * 0.64f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3c3c40), c.x - br * 0.5f, c.y - br * 0.7f,
                                             juce::Colour (0xff121213), c.x + br * 0.5f, c.y + br, false));
    g.fillEllipse (c.x - br, c.y - br, br * 2, br * 2);
    g.setColour (juce::Colour (0x50ffffff));
    g.drawEllipse (c.x - br, c.y - br, br * 2, br * 2, 1.0f);

    // pétalos decorativos alrededor del cuerpo
    for (int i = 0; i < 6; ++i)
    {
        const float a = ang + (float) i * juce::MathConstants<float>::twoPi / 6.0f;
        const float px = c.x + std::sin (a) * br * 0.55f, py = c.y - std::cos (a) * br * 0.55f;
        g.setColour (accent.withAlpha (i == 0 ? 0.95f : 0.18f));
        const float d = i == 0 ? br * 0.26f : br * 0.13f;
        g.fillEllipse (px - d * 0.5f, py - d * 0.5f, d, d);
    }
}

void CymaticsLAF::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    const auto col = b.getProperties().contains ("styleColour")
                         ? juce::Colour ((juce::uint32) (juce::int64) b.getProperties()["styleColour"]) : accent;
    if (on)
    {
        g.setGradientFill (juce::ColourGradient (col.withAlpha (0.85f), r.getX(), r.getY(), col.darker (0.5f).withAlpha (0.75f), r.getRight(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 6.0f);
    }
    else
    {
        g.setColour (juce::Colour (0xff1e1e20).brighter (over ? 0.25f : 0.0f).darker (down ? 0.3f : 0.0f));
        g.fillRoundedRectangle (r, 6.0f);
    }
    g.setColour (col.withAlpha (on ? 1.0f : (over ? 0.7f : 0.35f)));
    g.drawRoundedRectangle (r, 6.0f, 1.2f);
}

void CymaticsLAF::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setColour (b.getToggleState() ? juce::Colour (0xff121110) : kText);
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred, 1);
}

juce::Font CymaticsLAF::getTextButtonFont (juce::TextButton&, int h) { return font (juce::jmin (14.0f, h * 0.45f), true); }

void CymaticsLAF::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? accent.withAlpha (0.9f) : juce::Colour (0xff1e1e20).brighter (over ? 0.2f : 0.0f));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (accent.withAlpha (on ? 1.0f : 0.45f));
    g.drawRoundedRectangle (r, 6.0f, 1.2f);
    g.setColour (on ? juce::Colour (0xff121110) : kText);
    g.setFont (font (12.5f, true));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred, 1);
}

void CymaticsLAF::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (juce::Colour (0xff1e1e20));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (accent.withAlpha (0.5f));
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
    juce::Path tri;
    const float cx = (float) w - 13.0f, cy = (float) h * 0.5f;
    tri.addTriangle (cx - 4, cy - 2, cx + 4, cy - 2, cx, cy + 3);
    g.setColour (accent);
    g.fillPath (tri);
}

juce::Font CymaticsLAF::getComboBoxFont (juce::ComboBox&) { return font (13.0f, true); }

// =====================================================================================
//  Plato cimático (figuras de Chladni reactivas)
// =====================================================================================
namespace
{
// pares (n, m) ordenados por complejidad: graves → figuras simples, agudos → figuras densas
const int kPairN[CymaticsView::kPairs] = { 1, 2, 1, 3, 2, 3, 4, 1, 3, 5, 2, 4, 6, 3, 5, 7 };
const int kPairM[CymaticsView::kPairs] = { 2, 3, 4, 4, 5, 5, 5, 6, 7, 6, 7, 7, 7, 8, 8, 9 };
}

CymaticsView::CymaticsView (CymaticsProcessor& p) : proc (p)
{
    fftData.assign (4096, 0.0f);
    window.resize (2048);
    for (int i = 0; i < 2048; ++i) window[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / 2047.0f);
    field.assign ((size_t) (kRes * kRes), 0.0f);
    w[0] = wT[0] = 1.0f;
    buildTables();
    buildPalette();
}

void CymaticsView::setStyle (juce::Colour a, int s)
{
    accent = a;
    buildPalette();
    if (s != sym) { sym = s; buildTables(); }
}

void CymaticsView::buildTables()
{
    // coordenadas plegadas en una cuña de 2π/sym (con espejo): la figura de Chladni
    // se vuelve un plato circular con simetría radial, como el agua en un parlante.
    const size_t N = (size_t) (kRes * kRes);
    cosU.assign (N * (kMaxN + 1), 0.0f);
    cosV.assign (N * (kMaxN + 1), 0.0f);
    mask.assign (N, 0.0f);
    const float wedge = juce::MathConstants<float>::twoPi / (float) juce::jmax (1, sym);
    for (int y = 0; y < kRes; ++y)
        for (int x = 0; x < kRes; ++x)
        {
            const size_t i = (size_t) (y * kRes + x);
            const float fx = ((float) x + 0.5f) / kRes * 2.0f - 1.0f;
            const float fy = ((float) y + 0.5f) / kRes * 2.0f - 1.0f;
            const float r = std::sqrt (fx * fx + fy * fy);
            float th = std::atan2 (fy, fx) + juce::MathConstants<float>::pi;
            th = std::fmod (th, wedge);
            if (th > wedge * 0.5f) th = wedge - th;
            const float u = r * std::cos (th);
            const float v = 0.15f + r * std::sin (th) * 1.4f;
            for (int n = 0; n <= kMaxN; ++n)
            {
                cosU[(size_t) n * N + i] = std::cos ((float) n * juce::MathConstants<float>::pi * u);
                cosV[(size_t) n * N + i] = std::cos ((float) n * juce::MathConstants<float>::pi * v);
            }
            mask[i] = juce::jlimit (0.0f, 1.0f, (0.985f - r) * 40.0f);
        }
}

void CymaticsView::buildPalette()
{
    for (int i = 0; i < 256; ++i)
    {
        const float v = (float) i / 255.0f;
        juce::Colour c;
        if (v < 0.5f) c = accent.darker (2.0f).interpolatedWith (accent, v * 2.0f).withAlpha (v * 1.6f);
        else          c = accent.interpolatedWith (juce::Colours::white, (v - 0.5f) * 1.6f).withAlpha (juce::jmin (1.0f, 0.8f + v * 0.2f));
        pal[i] = c.getPixelARGB();
        pal[i].premultiply();
    }
}

void CymaticsView::advance()
{
    auto& eng = proc.engine;
    const int end = eng.scopePos.load();
    for (int i = 0; i < 2048; ++i)
        fftData[(size_t) i] = eng.scope[(size_t) ((end - 2048 + i) & (cymatics::Engine::kScope - 1))] * window[(size_t) i];
    std::fill (fftData.begin() + 2048, fftData.end(), 0.0f);
    fft.performFrequencyOnlyForwardTransform (fftData.data());

    // 16 bandas logarítmicas 70 Hz – 6 kHz → peso de cada modo
    const double sr = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    const float binHz = (float) (sr / 2048.0);
    float mx = 1.0e-6f;
    for (int p = 0; p < kPairs; ++p)
    {
        const float f0 = 70.0f * std::pow (6000.0f / 70.0f, (float) p / kPairs);
        const float f1 = 70.0f * std::pow (6000.0f / 70.0f, (float) (p + 1) / kPairs);
        const int b0 = juce::jlimit (1, 1023, (int) (f0 / binHz)), b1 = juce::jlimit (b0 + 1, 1024, (int) (f1 / binHz) + 1);
        float e = 0;
        for (int b = b0; b < b1; ++b) e = juce::jmax (e, fftData[(size_t) b]);
        wT[p] = e * (1.0f + 0.12f * (float) p);   // compensa la caída natural de agudos
        mx = juce::jmax (mx, wT[p]);
    }
    const float level = eng.level.load();
    lvl += (level - lvl) * 0.2f;
    if (level > 0.003f)
        for (int p = 0; p < kPairs; ++p) { const float q = wT[p] / mx; wT[p] = q * q * q; }  // los picos dominan
    else
        for (int p = 0; p < kPairs; ++p) wT[p] = w[p];                                       // en silencio la figura se congela
    for (int p = 0; p < kPairs; ++p) w[p] += (wT[p] - w[p]) * 0.12f;

    // campo de Chladni: Σ w (cos nπu·cos mπv − cos mπu·cos nπv)
    const size_t N = (size_t) (kRes * kRes);
    std::fill (field.begin(), field.end(), 0.0f);
    float wsum = 0;
    for (int p = 0; p < kPairs; ++p)
    {
        if (w[p] < 0.02f) continue;
        wsum += w[p];
        const float* un = &cosU[(size_t) kPairN[p] * N]; const float* um = &cosU[(size_t) kPairM[p] * N];
        const float* vn = &cosV[(size_t) kPairN[p] * N]; const float* vm = &cosV[(size_t) kPairM[p] * N];
        for (size_t i = 0; i < N; ++i) field[i] += w[p] * (un[i] * vm[i] - um[i] * vn[i]);
    }
    const float inv = wsum > 0 ? 1.0f / wsum : 1.0f;

    // la arena se junta en los nodos; más volumen = líneas más nítidas y brillantes
    t += 0.05f;
    const float targetSharp = 6.0f + juce::jmin (1.0f, lvl * 2.0f) * 22.0f;
    sharp += (targetSharp - sharp) * 0.1f;
    const float glow = 0.35f + juce::jmin (1.0f, lvl * 2.5f) * 0.75f;
    const float swirl = proc.apvts.getRawParameterValue ("swirl")->load();
    rot += 0.002f + swirl * 0.01f * (0.3f + lvl);

    juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < kRes; ++y)
    {
        auto* row = reinterpret_cast<juce::PixelARGB*> (bd.getLinePointer (y));
        for (int x = 0; x < kRes; ++x)
        {
            const size_t i = (size_t) (y * kRes + x);
            const float f = std::abs (field[i] * inv);
            const float sand = std::exp (-f * sharp);                   // líneas nodales
            const float plate = 0.12f * (1.0f - std::exp (-f * 2.0f));  // vientres, apenas visibles
            const float v = juce::jlimit (0.0f, 1.0f, (sand * glow + plate) * mask[i]);
            row[x] = pal[(int) (v * 255.0f)];
        }
    }
}

void CymaticsView::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    const auto c = b.getCentre();
    const float R = juce::jmin (b.getWidth(), b.getHeight()) * 0.48f;

    // halo y plato
    g.setGradientFill (juce::ColourGradient (accent.withAlpha (0.10f + lvl * 0.35f), c.x, c.y, juce::Colours::transparentBlack, c.x + R * 1.15f, c.y, true));
    g.fillEllipse (c.x - R * 1.15f, c.y - R * 1.15f, R * 2.3f, R * 2.3f);
    g.setColour (juce::Colour (0xff080808));
    g.fillEllipse (c.x - R, c.y - R, R * 2, R * 2);

    {
    juce::Graphics::ScopedSaveState ss (g);
    juce::Path dish; dish.addEllipse (c.x - R, c.y - R, R * 2, R * 2);
    g.reduceClipRegion (dish);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    const float scale = R * 2.0f / (float) kRes;
    g.drawImageTransformed (img, juce::AffineTransform::translation (-kRes * 0.5f, -kRes * 0.5f)
                                     .scaled (scale).rotated (rot).translated (c.x, c.y));
    }

    // borde del plato
    g.setColour (accent.withAlpha (0.55f));
    g.drawEllipse (c.x - R, c.y - R, R * 2, R * 2, 1.5f);
    g.setColour (accent.withAlpha (0.15f));
    g.drawEllipse (c.x - R - 4, c.y - R - 4, R * 2 + 8, R * 2 + 8, 1.0f);
}

void ScopeView::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0b0b0c));
    g.fillRoundedRectangle (b, 6.0f);
    g.setColour (accent.withAlpha (0.15f));
    g.drawHorizontalLine ((int) b.getCentreY(), b.getX(), b.getRight());

    const int N = 512;
    const int end = proc.engine.scopePos.load();
    juce::Path p;
    for (int i = 0; i < N; ++i)
    {
        const float v = proc.engine.scope[(size_t) ((end - N + i) & (Engine::kScope - 1))];
        const float x = b.getX() + b.getWidth() * (float) i / (float) (N - 1);
        const float y = b.getCentreY() - juce::jlimit (-1.0f, 1.0f, v * 0.6f) * b.getHeight() * 0.45f;
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (accent.withAlpha (0.25f));
    g.strokePath (p, juce::PathStrokeType (4.0f));
    g.setColour (accent);
    g.strokePath (p, juce::PathStrokeType (1.3f));
}

// =====================================================================================
//  Editor
// =====================================================================================
CymaticsEditor::CymaticsEditor (CymaticsProcessor& p)
    : AudioProcessorEditor (&p), proc (p), cymatics (p), scope (p)
{
    setLookAndFeel (&laf);
    logo = juce::ImageCache::getFromMemory (BinaryData::valpodelica_logo_png, BinaryData::valpodelica_logo_pngSize);
    defaultHint = juce::String::fromUTF8 ("Pasa el mouse sobre un control para ver qué hace. Doble clic en una perilla = valor por defecto.");
    hint = defaultHint;

    addAndMakeVisible (cymatics);
    addAndMakeVisible (scope);

    const char* ids[14]   = { "tone", "swirl", "drift", "bloom", "shimmer", "air", "res", "phase", "ensemble", "width", "echo", "space", "volume", "glide" };
    const char* names[14] = { "TONE", "SWIRL", "DRIFT", "BLOOM", "SHIMMER", "AIR", "RES", "PHASER", "ENSEMBLE", "WIDTH", "ECHO", "SPACE", "VOLUME", "GLIDE" };
    const char* hints[14] =
    {
        "TONE: brillo del pad. Abre o cierra el filtro ±3 octavas alrededor del corte del estilo.",
        "SWIRL: profundidad y velocidad del LFO que hace girar el filtro (L/R desfasados). El mod wheel suma aquí.",
        "DRIFT: apertura del supersaw + deriva analógica lenta de cada oscilador. Más = más ancho y vivo.",
        "BLOOM: cuánto tarda el pad en florecer y desvanecerse (ataque, release y envolvente de filtro ×0.25 … ×4).",
        "SHIMMER: capa una octava arriba + reverb con octavador en la realimentación: cola celestial.",
        "AIR: ruido respirado que entra al filtro: viento, aliento, textura.",
        "RES: resonancia del filtro. Con SWIRL alto da los barridos burbujeantes clásicos.",
        "PHASER: phaser de 6 etapas con realimentación, velocidad ligada al estilo y a SWIRL.",
        "ENSEMBLE: chorus triple estilo máquina de cuerdas.",
        "WIDTH: apertura estéreo de las sierras + ancho M/S de la salida.",
        "ECHO: eco ping-pong dub sincronizado al BPM, con saturación de cinta y filtro oscuro en la realimentación.",
        "SPACE: reverb FDN de 8 líneas modulada. Más = sala más grande y cola más larga.",
        "VOLUME: nivel de salida (con limitador suave).",
        "GLIDE: portamento entre notas. Con el arpegiador SCALE RUN da glissandos líquidos."
    };
    for (int i = 0; i < 14; ++i) makeKnob (knobs[(size_t) i], ids[i], names[i], hints[i]);

    for (int i = 0; i < kNumStyles; ++i)
    {
        auto* b = styleButtons.add (new juce::TextButton (kStyles[i].name));
        b->setClickingTogglesState (false);
        b->getProperties().set ("hint", juce::String (kStyles[i].name) + ": " + juce::String::fromUTF8 (kStyles[i].tagline));
        b->onClick = [this, i]
        {
            if (auto* prm = proc.apvts.getParameter ("style"))
                prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i));
        };
        addAndMakeVisible (b);
    }

    // presets
    for (int s = 0; s < kNumStyles; ++s)
    {
        presetBox.addSectionHeading (kStyles[s].name);
        for (int i = 0; i < kNumPresets; ++i)
            if (kPresets[i].style == s) presetBox.addItem (juce::String::fromUTF8 (kPresets[i].name), i + 1);
    }
    presetBox.onChange = [this] { const int id = presetBox.getSelectedId(); if (id > 0) proc.setCurrentProgram (id - 1); };
    presetBox.getProperties().set ("hint", juce::String::fromUTF8 ("Presets de fábrica: 3 por estilo. También aparecen como programas en tu DAW."));
    prevBtn.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + kNumPresets - 1) % kNumPresets); };
    nextBtn.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % kNumPresets); };
    mutateBtn.onClick = [this] { proc.mutate(); };
    mutateBtn.getProperties().set ("hint", juce::String::fromUTF8 ("MUTATE: variación aleatoria de las 12 perillas sin salir del estilo."));
    for (auto* c : { (juce::Component*) &presetBox, (juce::Component*) &prevBtn, (juce::Component*) &nextBtn, (juce::Component*) &mutateBtn })
        addAndMakeVisible (c);

    // arpegiador
    auto setupCombo = [this] (juce::ComboBox& cb, juce::Label& l, const char* title, const juce::StringArray& items, const char* id,
                              std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>& att, const char* h)
    {
        cb.addItemList (items, 1);
        cb.getProperties().set ("hint", juce::String::fromUTF8 (h));
        addAndMakeVisible (cb);
        l.setText (title, juce::dontSendNotification);
        l.setFont (font (10.5f, true));
        l.setColour (juce::Label::textColourId, kDim);
        addAndMakeVisible (l);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id, cb);
    };
    juce::StringArray modes, rates, octs, scales;
    for (auto* m : kArpModeNames) modes.add (m);
    for (auto* r : kArpRateNames) rates.add (r);
    octs.addArray ({ "1 OCT", "2 OCT", "3 OCT", "4 OCT" });
    for (auto& s : kScales) scales.add (s.name);
    setupCombo (arpMode, arpModeL, "MODO", modes, "arpMode", arpModeA,
                "ARP MODO: UP / DOWN / UP-DOWN / RANDOM sobre las notas tocadas. SCALE RUN recorre la ESCALA desde la nota más grave: los runs orientales.");
    setupCombo (arpRate, arpRateL, "RATE", rates, "arpRate", arpRateA, "ARP RATE: subdivisión sincronizada al BPM del DAW.");
    setupCombo (arpOct, arpOctL, "OCTAVAS", octs, "arpOct", arpOctA, "ARP OCTAVAS: cuántas octavas recorre el patrón.");
    setupCombo (scaleBox, scaleL, "ESCALA", scales, "scale", scaleA,
                "ESCALA del SCALE RUN: Hijaz, Dórico, Lidio, Mixolidio, Penta menor, Bhairav, Hirajoshi, Tonos enteros.");

    holdBtn.getProperties().set ("hint", "HOLD / DRONE: las notas quedan sonando al soltar las teclas. Un acorde nuevo reemplaza al anterior.");
    holdBtn.setClickingTogglesState (true);
    addAndMakeVisible (holdBtn);
    holdA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "hold", holdBtn);

    addMouseListener (this, true);
    setSize (1100, 700);
    refreshStyle ((int) proc.apvts.getRawParameterValue ("style")->load());
    syncPresetBox();
    startTimerHz (30);
}

CymaticsEditor::~CymaticsEditor()
{
    stopTimer();
    removeMouseListener (this);
    setLookAndFeel (nullptr);
}

void CymaticsEditor::makeKnob (Knob& k, const char* id, const char* name, const char* h)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 16);
    k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k.slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    k.slider.setColour (juce::Slider::textBoxTextColourId, kDim);
    k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    k.slider.getProperties().set ("hint", juce::String::fromUTF8 (h));
    addAndMakeVisible (k.slider);
    k.label.setText (name, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (font (12.5f, true));
    k.label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (k.label);
    k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k.slider);
    if (auto* prm = proc.apvts.getParameter (id))
        k.slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
}

void CymaticsEditor::refreshStyle (int style)
{
    style = juce::jlimit (0, kNumStyles - 1, style);
    shownStyle = style;
    const auto col = kGold;   // tema fijo: gris oscuro + dorado
    laf.accent = col; scope.accent = col;
    cymatics.setStyle (col, kStyles[style].symmetry);
    for (int i = 0; i < styleButtons.size(); ++i) styleButtons[i]->setToggleState (i == style, juce::dontSendNotification);
    repaint();
}

void CymaticsEditor::syncPresetBox()
{
    shownProgram = proc.currentProgramAtomic.load();
    presetBox.setSelectedId (shownProgram + 1, juce::dontSendNotification);
}

void CymaticsEditor::timerCallback()
{
    const int st = (int) proc.apvts.getRawParameterValue ("style")->load();
    if (st != shownStyle) refreshStyle (st);
    if (proc.currentProgramAtomic.load() != shownProgram) syncPresetBox();
    cymatics.advance();
    cymatics.repaint();
    scope.repaint();
    meter = juce::jmax (proc.engine.level.load(), meter * 0.9f);
    repaint (meterArea);
    repaint (secInfo);
}

void CymaticsEditor::mouseEnter (const juce::MouseEvent& e)
{
    for (auto* c = e.eventComponent; c != nullptr && c != this; c = c->getParentComponent())
        if (c->getProperties().contains ("hint")) { hint = c->getProperties()["hint"].toString(); repaint (0, getHeight() - 52, getWidth(), 52); return; }
}

void CymaticsEditor::mouseExit (const juce::MouseEvent&)
{
    hint = defaultHint;
    repaint (0, getHeight() - 52, getWidth(), 52);
}

void CymaticsEditor::paint (juce::Graphics& g)
{
    const auto acc = laf.accent;
    g.setGradientFill (juce::ColourGradient (kBgTop, 0, 0, kBgBottom, 0, (float) getHeight(), false));
    g.fillAll();

    // nebulosa de fondo
    g.setGradientFill (juce::ColourGradient (acc.withAlpha (0.05f), 180, 280, juce::Colours::transparentBlack, 700, 280, true));
    g.fillRect (getLocalBounds());
    const auto accent_dust = acc.brighter (0.3f);
    juce::Random r (7);
    for (int i = 0; i < 140; ++i)
    {
        const float x = r.nextFloat() * (float) getWidth(), y = r.nextFloat() * (float) getHeight();
        const float s = 0.6f + r.nextFloat() * 1.4f;
        g.setColour (accent_dust.withAlpha (0.05f + r.nextFloat() * 0.18f));
        g.fillEllipse (x, y, s, s);
    }

    // logo Valpodelica Music (máscara blanca teñida con el color del estilo)
    const auto logoBox = juce::Rectangle<float> (18.0f, 7.0f, 62.0f, 62.0f);
    g.setGradientFill (juce::ColourGradient (acc.withAlpha (0.35f), logoBox.getCentreX(), logoBox.getCentreY(),
                                             juce::Colours::transparentBlack, logoBox.getRight() + 6.0f, logoBox.getCentreY(), true));
    g.fillEllipse (logoBox.expanded (6.0f));
    if (logo.isValid())
    {
        g.setGradientFill (juce::ColourGradient (acc.brighter (0.4f), logoBox.getX(), logoBox.getY(),
                                                 acc.darker (0.45f), logoBox.getRight(), logoBox.getBottom(), false));
        g.drawImage (logo, logoBox, juce::RectanglePlacement::centred, true);
    }

    g.setColour (acc);
    g.setFont (font (11.5f, true));
    g.drawText ("V A L P O D E L I C A   M U S I C", 92, 13, 320, 16, juce::Justification::left);
    g.setGradientFill (juce::ColourGradient (acc.brighter (0.45f), 92, 30, acc.darker (0.35f), 360, 64, false));
    g.setFont (font (34.0f, true));
    g.drawText ("CYMATICS", 90, 26, 300, 40, juce::Justification::left);
    g.setColour (kDim);
    g.setFont (font (11.5f));
    g.drawText ("cymatic pad & atmos engine  v1.0", 288, 44, 240, 16, juce::Justification::left);

    auto panel = [&] (juce::Rectangle<int> rc, const char* title)
    {
        g.setColour (kPanel);
        g.fillRoundedRectangle (rc.toFloat(), 10.0f);
        g.setColour (acc.withAlpha (0.28f));
        g.drawRoundedRectangle (rc.toFloat().reduced (0.5f), 10.0f, 1.0f);
        if (title != nullptr)
        {
            g.setColour (acc);
            g.setFont (font (11.5f, true));
            g.drawText (juce::String::fromUTF8 (title), rc.getX() + 14, rc.getY() + 6, rc.getWidth() - 28, 16, juce::Justification::left);
        }
    };
    panel (secVis, nullptr);
    panel (secCore, "CORE  ·  MACROS");
    panel (secInfo, "ESTILO");
    panel (secChar, "CHARACTER");
    panel (secFx, "FX RACK");
    panel (secArp, "ARP  ·  ESCALAS");
    panel (secMaster, "MASTER");

    // info del estilo
    const auto& st = kStyles[juce::jlimit (0, kNumStyles - 1, shownStyle)];
    auto info = secInfo.reduced (14, 0);
    g.setColour (kText);
    g.setFont (font (26.0f, true));
    g.drawText (st.name, info.getX(), secInfo.getY() + 26, info.getWidth(), 30, juce::Justification::left);
    g.setColour (kDim);
    g.setFont (font (12.5f));
    g.drawFittedText (juce::String::fromUTF8 (st.tagline), info.getX(), secInfo.getY() + 58, info.getWidth(), 34, juce::Justification::topLeft, 2);
    const char* fm[] = { "LP 12", "LP 24", "BANDPASS" };
    const char* lf[] = { "SENO", "TRIÁNGULO", "SAMPLE & HOLD", "DERIVA" };
    g.setFont (font (11.0f, true));
    g.setColour (acc.withAlpha (0.9f));
    juce::String spec;
    spec << st.sawVoices << " SIERRAS  ·  " << fm[st.filterMode] << "  ·  LFO " << juce::String::fromUTF8 (lf[st.lfoShape]);
    g.drawText (spec, info.getX(), secInfo.getY() + 96, info.getWidth(), 16, juce::Justification::left);
    g.setColour (kDim);
    g.setFont (font (11.0f));
    g.drawText ("VOCES ACTIVAS  " + juce::String (proc.engine.activeVoices()) + " / " + juce::String (kMaxVoices),
                info.getX(), secInfo.getBottom() - 24, info.getWidth(), 16, juce::Justification::left);

    // vúmetro
    g.setColour (juce::Colour (0xff0b0b0c));
    g.fillRoundedRectangle (meterArea.toFloat(), 3.0f);
    const float m = juce::jlimit (0.0f, 1.0f, meter);
    auto filled = meterArea.toFloat().withWidth ((float) meterArea.getWidth() * m);
    g.setGradientFill (juce::ColourGradient (acc.darker (0.6f), (float) meterArea.getX(), 0, m > 0.95f ? juce::Colour (0xffff5a3c) : acc.brighter (0.4f), (float) meterArea.getRight(), 0, false));
    g.fillRoundedRectangle (filled, 3.0f);

    // barra de ayuda
    auto hb = juce::Rectangle<int> (24, getHeight() - 48, getWidth() - 48, 34);
    g.setColour (juce::Colour (0x99141415));
    g.fillRoundedRectangle (hb.toFloat(), 8.0f);
    g.setColour (acc.withAlpha (0.8f));
    g.fillEllipse ((float) hb.getX() + 12, (float) hb.getCentreY() - 3, 6, 6);
    g.setColour (kText.withAlpha (0.85f));
    g.setFont (font (12.5f));
    g.drawFittedText (hint, hb.withTrimmedLeft (28).withTrimmedRight (10), juce::Justification::centredLeft, 2);
}

void CymaticsEditor::resized()
{
    // cabecera
    mutateBtn.setBounds (984, 22, 92, 32);
    nextBtn.setBounds (944, 22, 32, 32);
    presetBox.setBounds (640, 22, 298, 32);
    prevBtn.setBounds (602, 22, 32, 32);

    const int sx = 24, sw = getWidth() - 48;
    const int bw = (sw - 7 * 6) / 8;
    for (int i = 0; i < styleButtons.size(); ++i)
        styleButtons[i]->setBounds (sx + i * (bw + 6), 76, bw, 36);

    secVis  = { 24, 124, 300, 300 };
    secCore = { 336, 124, 470, 300 };
    secInfo = { 818, 124, 258, 300 };
    cymatics.setBounds (secVis.reduced (6));
    scope.setBounds (secInfo.getX() + 14, secInfo.getY() + 122, secInfo.getWidth() - 28, 140);

    auto placeKnob = [] (Knob& k, juce::Rectangle<int> cell)
    {
        k.label.setBounds (cell.removeFromTop (18));
        k.slider.setBounds (cell);
    };
    // core 3x2
    {
        auto area = secCore.reduced (10).withTrimmedTop (18);
        const int cw = area.getWidth() / 3, ch = area.getHeight() / 2;
        for (int i = 0; i < 6; ++i)
            placeKnob (knobs[(size_t) i], { area.getX() + (i % 3) * cw, area.getY() + (i / 3) * ch, cw, ch - 8 });
    }

    const int y2 = 436, h2 = 200;
    secChar   = { 24, y2, 404, h2 };
    secFx     = { 440, y2, 214, h2 };
    secArp    = { 666, y2, 246, h2 };
    secMaster = { 924, y2, 152, h2 };

    {
        auto area = secChar.reduced (10).withTrimmedTop (26);
        const int cw = area.getWidth() / 4;
        for (int i = 0; i < 4; ++i)
            placeKnob (knobs[(size_t) (6 + i)], { area.getX() + i * cw, area.getY() + 10, cw, 130 });
    }
    {
        auto area = secFx.reduced (10).withTrimmedTop (26);
        const int cw = area.getWidth() / 2;
        for (int i = 0; i < 2; ++i)
            placeKnob (knobs[(size_t) (10 + i)], { area.getX() + i * cw, area.getY() + 10, cw, 130 });
    }
    {
        auto area = secArp.reduced (14).withTrimmedTop (22);
        const int cw = (area.getWidth() - 10) / 2;
        juce::ComboBox* cbs[4] = { &arpMode, &arpRate, &arpOct, &scaleBox };
        juce::Label* lbs[4] = { &arpModeL, &arpRateL, &arpOctL, &scaleL };
        for (int i = 0; i < 4; ++i)
        {
            const int x = area.getX() + (i % 2) * (cw + 10);
            const int y = area.getY() + (i / 2) * 74 + 4;
            lbs[i]->setBounds (x - 4, y, cw, 16);
            cbs[i]->setBounds (x, y + 18, cw, 30);
        }
    }
    {
        auto area = secMaster.reduced (8).withTrimmedTop (22);
        const int cw = area.getWidth() / 2;
        placeKnob (knobs[12], { area.getX(), area.getY(), cw, 96 });
        placeKnob (knobs[13], { area.getX() + cw, area.getY(), cw, 96 });
        holdBtn.setBounds (area.getX() + 4, area.getY() + 104, area.getWidth() - 8, 30);
        meterArea = { area.getX() + 4, area.getY() + 146, area.getWidth() - 8, 8 };
    }
}
