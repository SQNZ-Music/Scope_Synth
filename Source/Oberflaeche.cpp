#include "Oberflaeche.h"
#include "ScopeDaten.h"
using namespace scope;
using juce::Colour; using juce::Graphics; using juce::Justification; using juce::Path; using juce::String;

static constexpr int BR = 1200, HO = 846;
static const Colour cGrund(0xff17181c), cFlaeche(0xff212329), cRille(0xff363943), cText(0xffeeedea), cLeise(0xffa6a8b2);
const Farben& farben(int e) {
    static const Farben f[] = {
        {Colour(0xff2a2bd4), Colour(0xfff0ecff), Colour(0xff14125c), Colour(0xff9a97ff)},   // Ultramarin
        {Colour(0xffc6421f), Colour(0xffffeedd), Colour(0xff2a0b05), Colour(0xffff8055)},   // Rost
        {Colour(0xff0d6a56), Colour(0xffe2f9e6), Colour(0xff053429), Colour(0xff45cfa3)},   // Gruenspan
        {Colour(0xffebb3d7), Colour(0xff3c0f3b), Colour(0xffc98ab9), Colour(0xfff19ed3)},
        {Colour(0xfff2c02e), Colour(0xff2e1d02), Colour(0xffc48d0a), Colour(0xfff7cf56)},
        {Colour(0xffe8e2d4), Colour(0xff1c1a17), Colour(0xffcf4327), Colour(0xffe8e2d4)},
        {Colour(0xff7fc3e6), Colour(0xff0b2233), Colour(0xff4c97bf), Colour(0xff8ccff0)}};  // Papier mit schwarzem und rotem Faden   // Sonnengelb mit dunkler Tinte  // Rosa mit dunkler Tinte
    return f[juce::jlimit(0, 6, e)];
}
static float mix(float a, float b, float t) { return a + (b - a) * t; }

// ================================================================ Stil
Stil::Stil() {
    normal = juce::Typeface::createSystemTypefaceFor(ScopeDaten::InstrumentSans_500Medium_ttf, ScopeDaten::InstrumentSans_500Medium_ttfSize);
    fett = juce::Typeface::createSystemTypefaceFor(ScopeDaten::InstrumentSans_700Bold_ttf, ScopeDaten::InstrumentSans_700Bold_ttfSize);
    titel = juce::Typeface::createSystemTypefaceFor(ScopeDaten::Unbounded_600SemiBold_ttf, ScopeDaten::Unbounded_600SemiBold_ttfSize);
    setColour(juce::PopupMenu::textColourId, cText); setColour(juce::PopupMenu::highlightedTextColourId, cGrund); setColour(juce::PopupMenu::headerTextColourId, cLeise);
    setColour(juce::ComboBox::textColourId, cText); setColour(juce::Label::textColourId, cText);
    setColour(juce::AlertWindow::backgroundColourId, cFlaeche); setColour(juce::AlertWindow::textColourId, cText);
}
void Stil::drawPopupMenuBackground(Graphics& g, int, int) { g.fillAll(Colour(0xff2a2d35)); }
void Stil::drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) {
    const auto r = juce::Rectangle<int>(x, y, w, h).toFloat().reduced(2); const float d = std::min(r.getWidth(), r.getHeight()), dick = d > 60 ? 5.f : 3.5f; const auto c = r.getCentre(); const float rad = d / 2 - dick / 2;
    const auto& fa = farben(engine); const bool bi = s.getMinimum() < 0; const float a = a0 + pos * (a1 - a0), n = bi ? (a0 + a1) / 2 : a0;
    Path bahn; bahn.addCentredArc(c.x, c.y, rad, rad, 0, a0, a1, true); const bool hellerGrund = s.getProperties()["buehne"]; g.setColour(hellerGrund ? fa.tinte.withAlpha(.22f) : cRille); g.strokePath(bahn, juce::PathStrokeType(dick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (std::abs(a - n) > .02f) { Path v; v.addCentredArc(c.x, c.y, rad, rad, 0, std::min(a, n), std::max(a, n), true); g.setColour(hellerGrund ? fa.tief : fa.akzent); g.strokePath(v, juce::PathStrokeType(dick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    const float in = rad - dick - (d > 60 ? 4 : 2); g.setColour(s.isMouseOverOrDragging() ? Colour(0xff464a56) : Colour(0xff3a3d47)); g.fillEllipse(juce::Rectangle<float>(in * 2, in * 2).withCentre(c));
    const juce::Point<float> ri(std::sin(a), -std::cos(a)); g.setColour(cText); g.drawLine({c + ri * in * .38f, c + ri * in * .86f}, d > 60 ? 4.f : 2.6f);
    if (s.hasKeyboardFocus(true)) { g.setColour(cText.withAlpha(.6f)); g.drawEllipse(juce::Rectangle<float>(in * 2 + 3, in * 2 + 3).withCentre(c), 1.2f); }
}
void Stil::drawComboBox(Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& c) {
    g.setColour(c.isMouseOver(true) ? Colour(0xff464a56) : cRille); g.fillRoundedRectangle(0, 0, float(w), float(h), 5); Path p; const float x = float(w) - 14, y = float(h) / 2; p.startNewSubPath(x - 4, y - 2); p.lineTo(x, y + 2.5f); p.lineTo(x + 4, y - 2); g.setColour(cLeise); g.strokePath(p, juce::PathStrokeType(1.8f));
}
void Stil::positionComboBoxText(juce::ComboBox& c, juce::Label& l) { l.setBounds(5, 0, c.getWidth() - 24, c.getHeight()); l.setFont(getComboBoxFont(c)); l.setMinimumHorizontalScale(.8f); }
void Stil::drawButtonBackground(Graphics& g, juce::Button& b, const Colour&, bool d, bool u) {
    auto r = b.getLocalBounds().toFloat(); const auto& f = farben(engine); const bool buehne = b.getProperties()["buehne"];
    Colour c = buehne ? f.tinte.withAlpha(b.getToggleState() ? 1.f : d || u ? .30f : .17f) : b.getToggleState() ? f.akzent : (d || u ? Colour(0xff464a56) : cRille); g.setColour(c); g.fillRoundedRectangle(r, 5);
}
void Stil::drawButtonText(Graphics& g, juce::TextButton& b, bool, bool) {
    const auto& f = farben(engine); const bool buehne = b.getProperties()["buehne"]; const auto t = b.getButtonText();
    g.setColour(buehne ? (b.getToggleState() ? f.buehne : f.tinte) : b.getToggleState() ? cGrund : cText);
    if (t == "<" || t == ">") { const float s = t == "<" ? -1.f : 1.f; const auto c = b.getLocalBounds().toFloat().getCentre(); Path p; p.startNewSubPath(c.x - 3 * s, c.y - 6); p.lineTo(c.x + 3 * s, c.y); p.lineTo(c.x - 3 * s, c.y + 6); g.strokePath(p, juce::PathStrokeType(2)); return; }
    g.setFont(text(16)); g.drawFittedText(t, b.getLocalBounds().reduced(10, 0), b.getProperties()["links"] ? Justification::centredLeft : Justification::centred, 1, .8f);
}

// ================================================================ Knopf, Auswahl
Knopf::Knopf(ScopeProcessor& p, Stil& st, const String& i, bool gr) : id(i), gross(gr), stil(st) {
    if (auto* r = finde(id)) name = U(r->name); else if (id == "stimmen") name = "Stimmen"; else if (id == "bend") name = "Pitchbend"; if (id.startsWith("strum")) s.getProperties().set("buehne", true);
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0); s.setRotaryParameters(3.8f, 8.77f, true); s.setTitle(name); s.setLookAndFeel(&stil); s.setMouseDragSensitivity(gr ? 260 : 200);
    addAndMakeVisible(s); s.addMouseListener(this, false); auto* par = p.apvts.getParameter(id); jassert(par != nullptr); bindung = std::make_unique<juce::SliderParameterAttachment>(*par, s);
    s.setDoubleClickReturnValue(true, par->convertFrom0to1(par->getDefaultValue())); s.onValueChange = [this] { repaint(); };
}
void Knopf::setzeMod(float m) { if (std::abs(m - mod) > .002f) { mod = m; repaint(); } }
void Knopf::paintOverChildren(Graphics& g) { // Punkt auf dem Ring: wo der Regler durch LFO und Modrad gerade steht
    if (mod < 0) return; const auto r = s.getBounds().toFloat().reduced(2); const float dick = r.getWidth() > 60 ? 5.f : 3.5f, a = 3.8f + mod * (8.77f - 3.8f), rad = r.getWidth() / 2 - dick / 2, d = r.getWidth() > 60 ? 11.f : 8.f;
    const auto q = juce::Rectangle<float>(d, d).withCentre({r.getCentreX() + rad * std::sin(a), r.getCentreY() - rad * std::cos(a)}); g.setColour(cGrund); g.fillEllipse(q.expanded(1.5f)); g.setColour(cText); g.fillEllipse(q);
}
void Knopf::resized() { auto r = getLocalBounds(); r.removeFromBottom(gross ? 24 : 21); const int d = std::min(r.getWidth(), r.getHeight()); s.setBounds(r.withSizeKeepingCentre(d, d)); }
void Knopf::paint(Graphics& g) {
    const bool wert = drauf || s.isMouseButtonDown(); auto r = getLocalBounds().removeFromBottom(gross ? 22 : 19); g.setFont(stil.text(gross ? 17.f : 15.f, wert)); g.setColour(id.startsWith("strum") ? farben(stil.engine).tinte : wert ? farben(stil.engine).akzent : gross ? cText : cLeise);
    const float v = float(s.getValue()); g.drawFittedText(wert ? (id == "stimmen" ? String(int(v)) : id == "bend" ? String(int(v)) + " HT" : text(id, v)) : name, r, Justification::centred, 1, .72f);
}
void Knopf::mouseEnter(const juce::MouseEvent&) { drauf = true; if (hilfe) hilfe(finde(id) ? U(finde(id)->hilfe) : U(wahlHilfe(id))); repaint(); }
void Knopf::mouseExit(const juce::MouseEvent&) { drauf = false; if (hilfe) hilfe({}); repaint(); }
Auswahl::Auswahl(ScopeProcessor& p, Stil& st, const String& i, const String& n) : id(i), name(n), stil(st) {
    auto* par = p.apvts.getParameter(id); jassert(par != nullptr); if (auto* ch = dynamic_cast<juce::AudioParameterChoice*>(par)) c.addItemList(ch->choices, 1);
    c.setLookAndFeel(&stil); c.setTitle(name); addAndMakeVisible(c); c.addMouseListener(this, true); bindung = std::make_unique<juce::ComboBoxParameterAttachment>(*par, c);
}
void Auswahl::resized() { auto r = getLocalBounds(); if (name.isNotEmpty()) r.removeFromBottom(21); c.setBounds(r.withSizeKeepingCentre(r.getWidth(), 30)); }
void Auswahl::paint(Graphics& g) { if (name.isEmpty()) return; g.setFont(stil.text(15)); g.setColour(id.startsWith("obj") || id.startsWith("strum") || id == "gitarre" ? farben(stil.engine).tinte : cLeise); g.drawFittedText(name, getLocalBounds().removeFromBottom(19), Justification::centred, 1, .8f); }
void Auswahl::mouseEnter(const juce::MouseEvent&) { if (hilfe) hilfe(U(wahlHilfe(id))); }
void Auswahl::mouseExit(const juce::MouseEvent&) { if (hilfe) hilfe({}); }

// ================================================================ Buehne
static constexpr int ZB = 220, ZH = 150;
Buehne::Buehne(ScopeProcessor& pr, Stil& s) : p(pr), stil(s), zeit(juce::Image::RGB, ZB, ZH, true, juce::SoftwareImageType()), karte(juce::Image::RGB, kSpalten, kZeilen, true, juce::SoftwareImageType()), sinTab(size_t(2 * ZB * 4)) {
    juce::Graphics g(zeit); g.fillAll(farben(0).buehne);
}
void Buehne::resized() {}
float Buehne::wertVon(const char* id) const { return p.apvts.getRawParameterValue(id)->load(); }
std::pair<const char*, const char*> Buehne::achsen() const { switch (engine) { case 0: return {"zeit2", "zeit1"}; case 2: return {"obj4", "obj3"}; case 3: return {"geo2", "geo1"}; case 4: return {"stim1", "stim2"}; case 5: return {"ks1", "ks2"}; case 6: return {"ort", "haerte"}; default: return {nullptr, nullptr}; } }

void Buehne::zeile(const Bild& x) { // eine Zeitzeile: Wellenfeld ueber dem Ort
    const auto& f = farben(0); juce::Image::BitmapData d(zeit, 0, zeitPos, ZB, 1, juce::Image::BitmapData::writeOnly); const float dichte = 1 + 3 * wertVon("zeit3"); float spitze = .12f; float v[ZB];
    for (int i = 0; i < ZB; ++i) { float s = 0; const float ph = kPi * (float(i) + .5f) / float(ZB); // sin(k x) rekursiv
        const float c2 = 2 * std::cos(ph); float a = 0, bb = std::sin(ph); for (int k = 0; k < std::min(x.n, 64); ++k) { s += bb * x.q[k]; const float n = c2 * bb - a; a = bb; bb = n; } v[i] = s; spitze = std::max(spitze, std::abs(s)); }
    juce::ignoreUnused(dichte); const float sk = 1.f / (.05f + .85f * spitze);
    for (int i = 0; i < ZB; ++i) { const float t = klemm(v[i] * sk, -1.f, 1.f); auto c = t > 0 ? f.buehne.interpolatedWith(f.tinte, std::pow(t, .8f)) : f.buehne.interpolatedWith(f.tief, std::pow(-t, .7f)); if (x.hub > .5f) c = c.interpolatedWith(Colour(0xffff9ad0), .22f + .3f * std::max(0.f, t)); d.setPixelColour(i, 0, c); }
    zeitPos = (zeitPos + 1) % ZH;
}
void Buehne::takt(int e, float dt) {
    if (e != engine) { engine = e; stille = 1; std::fill(std::begin(glatt), std::end(glatt), 0.f); }
    Bild x; bool da = false; while (p.synth.bild.hole(x)) { if (x.engine != engine) continue; b = x; da = true; if (engine == 0) zeile(x); }
    if (da) stille = 0; else { stille = std::min(1.f, stille + dt); if (engine == 0 && stille > .1f) { Bild leer; leer.n = 0; zeile(leer); } if (stille > .08f) for (auto& q : b.q) q *= .7f; if (stille > .08f) for (auto& q : b.x) q *= .8f; }
    for (int i = 0; i < kModen; ++i) glatt[i] += (b.x[i] > glatt[i] ? .7f : .16f) * (b.x[i] - glatt[i]);
    uhr += dt; dreh += dt * (.12f + wert::rotation(wertVon("geo3")) * .12f); repaint();
}
void Buehne::paint(Graphics& g) {
    const auto& f = farben(engine); Path k; k.addRoundedRectangle(getLocalBounds().toFloat(), 8); g.reduceClipRegion(k); g.fillAll(f.buehne);
    switch (engine) { case 0: malZeit(g); break; case 1: malMaterial(g); break; case 2: malObjekt(g); break; case 3: malRaum(g); break; case 4: malStimme(g); break; case 5: malSaite(g); break; default: malGitarre(g); }
    if (engine != 1) griff(g);
    if (hinweis.isNotEmpty()) { // Erklaerung zum Regler unter der Maus
        const auto ft = stil.text(16.5f); juce::AttributedString t; t.append(hinweis, ft, f.buehne); juce::TextLayout l; l.createLayout(t, 500); auto r = juce::Rectangle<float>(l.getWidth() + 28, l.getHeight() + 20).withX(12).withBottomY(float(getHeight()) - 12); g.setColour(f.tinte); g.fillRoundedRectangle(r, 6); l.draw(g, r.reduced(14, 10)); }
    if (zieht || p.rechnet.load()) { g.setColour(farben(2).tief.withAlpha(.92f)); g.fillAll(); g.setColour(farben(2).tinte); g.setFont(stil.gross(24)); g.drawText(p.rechnet.load() ? U("Körper wird berechnet") : U("Loslassen: aus dem Sample wird ein Körper"), getLocalBounds().withTrimmedBottom(20), Justification::centred);
        if (p.rechnet.load()) { auto r = juce::Rectangle<float>(320, 6).withCentre({float(getWidth()) / 2, float(getHeight()) / 2 + 28}); g.setColour(farben(2).tinte.withAlpha(.25f)); g.fillRoundedRectangle(r, 3); g.setColour(farben(2).tinte); g.fillRoundedRectangle(r.withWidth(r.getWidth() * std::max(.02f, p.fortschritt.load())), 3); } }
}
void Buehne::griff(Graphics& g) {
    const auto a = achsen(); if (!a.first) return; auto n = [&](const char* id) { auto* q = p.apvts.getParameter(id); return q->getValue(); }; const auto& f = farben(engine);
    const juce::Point<float> c(engine == Klampfe ? steg().x - n(a.first) * steg().x * .5f : mix(16, float(getWidth()) - 16, n(a.first)), mix(float(getHeight()) - 16, 16, n(a.second))); const float al = maus.x >= 0 || malt ? 1.f : .55f; g.setColour(f.tinte.withAlpha(al)); g.drawEllipse(juce::Rectangle<float>(18, 18).withCentre(c), 2.2f);
    if (maus.x >= 0) { g.setColour(f.tinte.withAlpha(.35f)); g.drawHorizontalLine(int(c.y), 0, c.x - 10); g.drawVerticalLine(int(c.x), c.y + 10, float(getHeight())); }
}
void Buehne::malZeit(Graphics& g) {
    g.setImageResamplingQuality(Graphics::mediumResamplingQuality); const float W = float(getWidth()), H = float(getHeight()), z = H / float(ZH); // neueste Zeile unten
    const int oben = zeitPos; const float h1 = float(ZH - oben) * z;
    g.drawImage(zeit, 0, 0, int(W), int(std::ceil(h1)), 0, oben, ZB, ZH - oben); if (oben > 0) g.drawImage(zeit, 0, int(h1), int(W), int(std::ceil(float(oben) * z)) + 1, 0, 0, ZB, oben);
}
void Buehne::malMaterial(Graphics& g) {
    const auto& f = farben(1); { juce::Image::BitmapData d(karte, juce::Image::BitmapData::writeOnly); 
        for (int z = 0; z < kZeilen; ++z) for (int s = 0; s < kSpalten; ++s) { const float v = p.synth.material.lies(z, s); d.setPixelColour(s, kZeilen - 1 - z, f.buehne.interpolatedWith(f.tief, std::pow(v, .75f))); } }
    g.setImageResamplingQuality(Graphics::highResamplingQuality); const float W = float(getWidth()), H = float(getHeight()); g.drawImage(karte, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
    if (b.engine == 1 && stille < .9f && b.n > 0) { // schwingende Kette auf ihrer Zeile
        const float y = H - (b.note * .5f + .5f) / float(kZeilen) * H, al = 1 - stille / .9f; float m = .02f; for (int i = 0; i < b.n; ++i) m = std::max(m, std::abs(b.q[i])); const float sk = std::min(150.f, 46.f / m); Path k; k.startNewSubPath(0, y); for (int i = 0; i < b.n; ++i) k.lineTo(float(i) / float(b.n - 1) * W, y - b.q[i] * sk);
        g.setColour(f.tinte.withAlpha(.25f * al)); g.fillRect(0.f, y - .5f, W, 1.f); g.setColour(f.tinte.withAlpha(al)); g.strokePath(k, juce::PathStrokeType(2.6f, juce::PathStrokeType::curved));
    }
    if (maus.x >= 0) { g.setColour(f.tinte.withAlpha(.8f)); g.drawEllipse(juce::Rectangle<float>(30, 22).withCentre(maus), 1.6f); }
}
void Buehne::malObjekt(Graphics& g) {
    const auto& f = farben(2); const float W = float(getWidth()), H = float(getHeight()); const juce::Point<float> c(W * .30f, H * .5f);
    const float gr = std::pow(2.f, .42f * wertVon("obj1")), bi = wertVon("obj3"), kr = wertVon("obj4"); float sum = .001f; for (int i = 0; i < std::min(b.n, kObjModen); ++i) sum += glatt[i];
    // Koerper als Hoehenlinien; jede Schwingung verformt den Umriss
    for (int ring = 0; ring < 9; ++ring) { const float t = 1 - float(ring) / 9.f; Path k; for (int s = 0; s <= 180; ++s) { const float a = 2 * kPi * float(s) / 180.f; float r = 1 + .07f * std::sin(2 * a + .6f) + .05f * std::sin(3 * a + 1.7f * kr * 3) + .10f * kr * std::cos(4 * a);
            for (int i = 0; i < std::min(b.n, 40); ++i) if (glatt[i] > .002f) r += .17f * std::tanh(glatt[i] * 1.6f) * std::sin(float(i % 14 + 2) * a + float(i) * 1.3f + dreh * (2 + float(i % 5))) * (.35f + .65f * t) / (1 + .12f * float(i));
            const float R = H * .355f * gr * t * r; const juce::Point<float> q(c.x + R * std::cos(a) * (1.25f + .35f * bi), c.y + R * std::sin(a) * (1 - .30f * bi)); s ? k.lineTo(q) : k.startNewSubPath(q); }
        k.closeSubPath(); if (ring == 0) { g.setColour(f.tief.withAlpha(.55f)); g.fillPath(k); } g.setColour(f.tinte.withAlpha(ring == 0 ? 1.f : .62f - .05f * float(ring))); g.strokePath(k, juce::PathStrokeType(ring == 0 ? 2.6f : 1.2f)); }
    // Rechts: die Schwingungen als Spektrum
    const auto r = juce::Rectangle<float>(W * .60f, 46, W * .36f, H - 122); const auto& om = p.synth.objekt; const int ia = juce::jlimit(0, kObjekte - 1, int(wertVon("obja") + .5f)), ib = juce::jlimit(0, kObjekte - 1, int(wertVon("objb") + .5f)); g.setColour(f.tinte.withAlpha(.35f)); g.fillRect(r.getX(), r.getBottom(), r.getWidth(), 1.f);
    auto x = [&](float v) { return r.getX() + r.getWidth() * klemm(std::log2(std::max(.5f, v) / .5f) / 7.f, 0.f, 1.f); };
    const int n = kr < .001f ? om[ia].n : kr > .999f ? om[ib].n : std::max(om[ia].n, om[ib].n);
    for (int i = 0; i < n; ++i) { auto v = [&](const ObjektModell& o, float& a) { const int j = std::min(i, std::max(0, o.n - 1)); a = i < o.n ? std::abs(o.amp[j]) : 0.f; return std::pow(std::max(.05f, o.f[j] / o.grund), 1 + .6f * bi); }; float a1, a2; const float v1 = v(om[ia], a1), v2 = v(om[ib], a2); const float px = x(v1 * std::pow(v2 / v1, kr)), a = mix(a1, a2, kr);
        const float h = r.getHeight() * std::pow(klemm(a, 0, 1), .45f), l = i < kModen ? klemm(glatt[i] * 3.f, 0, 1) : 0; g.setColour(f.tinte.withAlpha(.32f + .68f * l)); g.fillRect(px - 1, r.getBottom() - h, 2.f, h); g.fillEllipse(px - 3 - 3 * l, r.getBottom() - h - 3 - 3 * l, 6 + 6 * l, 6 + 6 * l); }
}
void Buehne::malRaum(Graphics& g) {
    const auto& f = farben(3); const float W = float(getWidth()), H = float(getHeight()); const juce::Point<float> c(W * .5f, H * .53f); const float K = wert::kruemmung(wertVon("geo2")), dim = wert::dimension(wertVon("geo1"));
    const float wk = std::sqrt(std::abs(K)); auto proj = [&](float r) { if (K < -.05f) return std::tanh(wk * r / 2) / std::tanh(wk / 2); if (K > .05f) return std::tan(std::min(1.45f, wk * r / 2)) / std::tan(std::min(1.45f, wk / 2)); return r; };
    float a[geo::nL][geo::nN]{}; if (b.engine == 3) for (int l = 0; l < geo::nL; ++l) for (int m = 0; m < geo::nN; ++m) { const int i = (l * geo::nN + m) * 2; a[l][m] = klemm(b.q[i] + b.q[i + 1], -1.2f, 1.2f); }
    // Jede weitere Dimension erscheint als weiterer, verdrehter Schnitt durch den Raum
    const float mehr = klemm(dim - 2, 0, 5), breite = klemm(dim - 1, .035f, 1.f); const int lagen = 1 + int(std::ceil(mehr)); const int RI = 15;
    for (int la = lagen - 1; la >= 0; --la) { const float da = la == 0 ? 1.f : klemm(mehr - float(la - 1), 0, 1), kipp = la == 0 ? .50f : .50f + .34f * std::sin(dreh * .7f + float(la) * 1.25f), neig = la == 0 ? 0.f : .5f * std::sin(float(la) * 2.1f + dreh * .5f), sk = 1 - .07f * float(la);
        for (int ri = 0; ri <= RI; ++ri) { const float r = float(ri) / float(RI), rp = proj(r); const int N = ri == 0 ? 1 : 6 * ri;
            float rad[geo::nL]{}; for (int l = 0; l < geo::nL; ++l) for (int m = 0; m < geo::nN; ++m) rad[l] += a[l][m] * std::cos((float(m) + .5f) * kPi * r) * (l == 0 ? 1.f : std::pow(r, .5f * float(l)) * 1.3f);
            for (int s = 0; s < N; ++s) { const float th = 2 * kPi * float(s) / float(N) + dreh * .35f + float(la) * .6f; float d = 0; const float c2 = 2 * std::cos(th); float x0 = std::cos(th), x1 = 1; for (int l = 0; l < geo::nL; ++l) { d += rad[l] * x1; const float n = c2 * x1 - x0; x0 = x1; x1 = n; }
                const float R = W * .30f * sk * rp, X = R * std::cos(th), Y = R * std::sin(th) * kipp * breite, z = d * H * .24f; const juce::Point<float> q(c.x + X * std::cos(neig) - Y * std::sin(neig), c.y + X * std::sin(neig) * .5f + Y * std::cos(neig) - z);
                const float gk = klemm((K < 0 ? mix(3.3f, 1.3f, rp) : mix(2.2f, 3.0f, rp)) + std::abs(d) * 3.4f, .8f, 7.f) * (la == 0 ? 1.f : .72f); g.setColour(f.tinte.withAlpha((la == 0 ? .92f : .34f) * da)); g.fillEllipse(q.x - gk, q.y - gk, 2 * gk, 2 * gk); } } }
}
void Buehne::malStimme(Graphics& g) {
    const auto& f = farben(4); const float W = float(getWidth()), H = float(getHeight()), vok = stille < .3f && b.engine == 4 ? b.x[1] : wertVon("stim1"), we = stille < .3f && b.engine == 4 ? b.x[2] : wertVon("stim2"), laut = klemm(glatt[0] * 2.2f, 0, 1);
    // Vokale entlang der Zugrichtung
    const char* vs[] = {"U", "O", "A", "E", "I"}; g.setFont(stil.gross(20)); for (int i = 0; i < 5; ++i) { const float n = klemm(1 - std::abs(vok * 4 - float(i)), 0, 1); g.setColour(f.tinte.withAlpha(.38f + .62f * n)); const float x = mix(26, W - 26, float(i) / 4); g.drawText(vs[i], juce::Rectangle<float>(40, 28).withCentre({x, 26}), Justification::centred); }
    // Links der Vokaltrakt: Stimmlippen, Rachen, Mund, Lippen
    const float gr = std::pow(2.f, .5f * we), x0 = 74, L = 330 * std::pow(2.f, .42f * we), cy = H * .53f; Path ob, un; const int N = 60;
    for (int i = 0; i <= N; ++i) { const float t = float(i) / N, r = 9 + 25 * gr * std::sqrt(mund::flaeche(vok, t)) * klemm(t * 9 + .25f, 0, 1), y = r * .92f; const juce::Point<float> a(x0 + L * t, cy - y), c(x0 + L * t, cy + y); if (i) { ob.lineTo(a); un.lineTo(c); } else { ob.startNewSubPath(a); un.startNewSubPath(c); } }
    Path voll = ob; for (int i = N; i >= 0; --i) { const float t = float(i) / N, r = 9 + 25 * gr * std::sqrt(mund::flaeche(vok, t)) * klemm(t * 9 + .25f, 0, 1); voll.lineTo(x0 + L * t, cy + r * .92f); } voll.closeSubPath();
    g.setColour(f.tief.withAlpha(.55f)); g.fillPath(voll); { Graphics::ScopedSaveState s(g); g.reduceClipRegion(voll); // Schallwelle im Rohr
        for (int i = 0; i < 26; ++i) { const float t = std::fmod(float(i) / 26 + uhr * .22f, 1.f); g.setColour(f.tinte.withAlpha(laut * .55f * std::sin(kPi * t))); g.fillRect(x0 + L * t, 0.f, 3.f, H); } }
    g.setColour(f.tinte); const juce::PathStrokeType st(3, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); g.strokePath(ob, st); g.strokePath(un, st);
    const float auf = laut > .02f ? 3 + 7 * std::abs(std::sin(uhr * 17)) : 1.5f; for (float s : {-1.f, 1.f}) { Path k; k.startNewSubPath(x0 - 34, cy + s * 12); k.lineTo(x0 - 6, cy + s * 12); k.quadraticTo(x0 + 8, cy + s * 12, x0 + 6, cy + s * auf * .5f); k.lineTo(x0 - 34, cy + s * auf * .5f); k.closeSubPath(); g.fillPath(k); }
    for (int i = 0; i < 4; ++i) { const float t = std::fmod(uhr * .9f + float(i) * .25f, 1.f), r = 16 + 60 * t; Path a; a.addCentredArc(x0 + L + 4, cy, r, r, 0, kPi * .30f, kPi * .70f, true); g.setColour(f.tinte.withAlpha(laut * (1 - t))); g.strokePath(a, juce::PathStrokeType(3)); }
    // Rechts das Wesen, das gerade singt: Insekt mit grossen Augen, Riese mit grossem Mund
    const juce::Point<float> c(W * .775f, H * .50f); const float ein = klemm(-we, 0, 1), rie = klemm(we, 0, 1), aug = mix(mix(15, 40, ein), 10, rie), abst = mix(mix(52, 62, ein), 74, rie), ay = c.y - mix(mix(48, 36, ein), 74, rie); const bool zu = std::fmod(uhr, 4.3f) < .13f;
    g.setColour(f.tinte); for (float s : {-1.f, 1.f}) { const juce::Point<float> a(c.x + s * abst, ay); if (zu) g.fillRoundedRectangle(a.x - aug, a.y - 2, 2 * aug, 4, 2); else { g.fillEllipse(juce::Rectangle<float>(2 * aug, 2 * aug).withCentre(a)); g.setColour(f.buehne); g.fillEllipse(juce::Rectangle<float>(aug * .55f, aug * .55f).withCentre({a.x + aug * .32f, a.y - aug * .34f})); g.setColour(f.tinte); }
        if (ein > .15f) { Path q; q.startNewSubPath(a.x - s * 14, a.y - aug - 2); q.quadraticTo(a.x, a.y - aug - 34 * ein, a.x + s * 26 * ein, a.y - aug - 38 * ein); g.strokePath(q, st); g.fillEllipse(juce::Rectangle<float>(8, 8).withCentre(q.getCurrentPosition())); }
        if (rie > .15f) { Path q; q.startNewSubPath(a.x - s * 26, a.y - 18 - 4 * rie); q.lineTo(a.x + s * 24, a.y - 24 - 10 * rie); g.strokePath(q, juce::PathStrokeType(4 + 6 * rie, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); } }
    constexpr float mb[] = {17, 27, 44, 54, 60}, mh[] = {13, 27, 42, 19, 8}; const float v4 = klemm(vok, 0, 1) * 4; const int vi = std::min(3, int(v4)); const float vt = v4 - float(vi), sk = mix(mix(1, .42f, ein), 1.55f, rie), bw = mix(mb[vi], mb[vi + 1], vt) * sk, bh = mix(mh[vi], mh[vi + 1], vt) * sk * (.45f + .75f * laut) + 3; const auto m = juce::Rectangle<float>(2 * bw, 2 * bh).withCentre({c.x, c.y + mix(mix(38, 30, ein), 34, rie)});
    g.fillRoundedRectangle(m, std::min(m.getHeight(), m.getWidth()) * .5f); if (m.getHeight() > 26) { Graphics::ScopedSaveState s(g); Path k; k.addRoundedRectangle(m.reduced(4), std::min(m.getHeight(), m.getWidth()) * .5f - 4); g.reduceClipRegion(k); g.setColour(f.tief); g.fillEllipse(m.withTop(m.getCentreY() + bh * .28f).expanded(-bw * .22f, 0).translated(0, bh * .22f)); }
}
void Buehne::malSaite(Graphics& g) { // Eine Periode der Schleife, zum Ring gebogen
    const auto& f = farben(5); const float W = float(getWidth()), H = float(getHeight()), zw = wertVon("ks4"); const juce::Point<float> c(W * .5f, H * .5f); float m = .06f; for (int i = 0; i < kModen; ++i) m = std::max({m, std::abs(b.q[i]), std::abs(b.x[i])});
    const float sk = b.engine == 5 ? std::min(3.2f, .62f / m) * (1 - .0f * stille) : 0; auto ring = [&](const float* q, float R, float hub, float dick, Colour col, float drehung) { Path k; for (int i = 0; i <= 2 * kModen; ++i) { const float x = float(i % (2 * kModen)) / 2; const int j = int(x) % kModen; const float v = .5f * (q[j] + q[(j + (x > std::floor(x) ? 1 : 0)) % kModen]), a = 2 * kPi * x / kModen + drehung, r = R + hub * v * sk; const juce::Point<float> pt(c.x + r * std::cos(a) * 1.9f, c.y + r * std::sin(a)); i ? k.lineTo(pt) : k.startNewSubPath(pt); } k.closeSubPath(); g.setColour(col); g.strokePath(k, juce::PathStrokeType(dick, juce::PathStrokeType::curved)); };
    for (int i = 1; i < 5; ++i) { g.setColour(f.tinte.withAlpha(.07f)); const float R = H * (.10f + .085f * float(i)); g.drawEllipse(juce::Rectangle<float>(3.8f * R, 2 * R).withCentre(c), 1); }
    if (wertVon("strum") > .5f && p.synth.griffAnzeige[5].load() > -2 && p.synth.griffZaehler.load() > 0) { // Griffbild
        int bu[kSaiten], lo = 99, hi = 0; for (int s = 0; s < kSaiten; ++s) { bu[s] = p.synth.griffAnzeige[s].load(); if (bu[s] > 0) { lo = std::min(lo, bu[s]); hi = std::max(hi, bu[s]); } } const int ab = hi <= 4 ? 1 : lo; const juce::Rectangle<float> k(40, 48, 100, 124); g.setColour(f.tinte.withAlpha(.35f)); for (int i = 0; i <= 4; ++i) g.fillRect(k.getX(), k.getY() + 31.f * float(i) - 1, k.getWidth(), i == 0 && ab == 1 ? 5.f : 1.5f);
        g.setFont(stil.text(15, true)); if (ab > 1) { g.setColour(f.tinte); g.drawText(String(ab), juce::Rectangle<float>(8, k.getY() + 5, 24, 20), Justification::centredRight); }
        for (int s = 0; s < kSaiten; ++s) { auto& bl = p.synth.saitenBlitz[s]; const float x = k.getX() + 20.f * float(s), v = bl.load(); bl.store(v * .84f); const float aus = 3.5f * v * std::sin(uhr * 90 + float(s)); g.setColour(f.tinte.withAlpha(bu[s] < 0 ? .25f : .9f)); Path q; q.startNewSubPath(x, k.getY()); q.quadraticTo(x + 2 * aus, k.getCentreY(), x, k.getBottom()); g.strokePath(q, juce::PathStrokeType(2.8f - .3f * float(s)));
            if (bu[s] <= 0) { g.setColour(f.tinte); g.drawText(bu[s] < 0 ? U("×") : String("o"), juce::Rectangle<float>(20, 18).withCentre({x, k.getY() - 13}), Justification::centred); } else { g.setColour(f.tief); g.fillEllipse(juce::Rectangle<float>(17, 17).withCentre({x, k.getY() + 31.f * (float(bu[s] - ab) + .5f)})); } } }
    const float d = uhr * .15f; if (zw > .01f) ring(b.x, H * .19f, H * .13f, 2.4f, f.tief, -d); ring(b.q, H * (zw > .01f ? .345f : .30f), H * .15f, 3.2f, f.tinte, d);
}
void Buehne::malGitarre(Graphics& g) { // Kopf links, Korpus rechts; der Griff zeigt, wo und wie hart angeschlagen wird
    const auto& f = farben(6); const float H = float(getHeight()), xs = steg().x, cy = steg().y, hoch = 74, spr = hoch / 5; const int m = juce::jlimit(0, kGitarren - 1, int(wertVon("gitarre") + .5f)); const bool el = gitarren[m].elektrisch; const float gr = 1 + .10f * wertVon("git3");
    auto bx = [&](float t) { return xs * std::pow(2.f, -t / 12.f); };            // Bundlage: gleichstufig vom Sattel (links, x = 0) aus gespiegelt
    auto X = [&](float bund) { return xs - bx(bund); };
    // Korpus
    Path k; if (!el || m == 2) { const float a = xs - 172, o = 118 * gr, u = 150 * gr; k.startNewSubPath(a, cy - 40); k.cubicTo(a + 4, cy - o, a + 96, cy - o - 8, a + 128, cy - 92 * gr); k.cubicTo(a + 160, cy - 84 * gr, a + 178, cy - u, a + 262, cy - u); k.cubicTo(a + 366, cy - u, a + 372, cy + u, a + 262, cy + u); k.cubicTo(a + 178, cy + u, a + 160, cy + 84 * gr, a + 128, cy + 92 * gr); if (m == 2) { k.cubicTo(a + 100, cy + 96, a + 60, cy + 88, a + 66, cy + 44); k.lineTo(a, cy + 44); } else k.cubicTo(a + 96, cy + o + 8, a + 4, cy + o, a, cy + 40); k.closeSubPath(); }
    else { const float a = xs - 188; k.startNewSubPath(a + 30, cy - 42); k.cubicTo(a + 10, cy - 70, a - 40, cy - 118, a - 14, cy - 132); k.cubicTo(a + 40, cy - 146, a + 60, cy - 92, a + 120, cy - 100); k.cubicTo(a + 190, cy - 128, a + 330, cy - 150, a + 326, cy - 6); k.cubicTo(a + 324, cy + 140, a + 210, cy + 142, a + 130, cy + 108); k.cubicTo(a + 80, cy + 90, a + 62, cy + 124, a + 26, cy + 112); k.cubicTo(a + 6, cy + 102, a + 40, cy + 62, a + 34, cy + 42); k.closeSubPath(); }
    g.setColour(f.tief); g.fillPath(k); g.setColour(f.tinte); g.strokePath(k, juce::PathStrokeType(3));
    if (m < 2) { const float R = 40 * gr; const juce::Point<float> c(xs - 92, cy); g.fillEllipse(juce::Rectangle<float>(2 * R, 2 * R).withCentre(c)); g.setColour(f.tinte.withAlpha(.6f)); g.drawEllipse(juce::Rectangle<float>(2 * R + 16, 2 * R + 16).withCentre(c), 2); }
    else if (m == 2) for (float s : {-1.f, 1.f}) { Path q; q.startNewSubPath(xs - 20, cy + s * 62); q.cubicTo(xs - 44, cy + s * 70, xs + 6, cy + s * 96, xs - 20, cy + s * 108); g.setColour(f.tinte); g.strokePath(q, juce::PathStrokeType(6, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    // Hals und Buende
    const float halsEnde = m < 2 ? xs - 92 - 40 * gr - 10 : xs * (1 - .235f) - 18; g.setColour(f.tinte); g.fillRoundedRectangle(-8, cy - hoch / 2 - 9, halsEnde + 10, hoch + 18, 4); g.setColour(f.buehne.withAlpha(.45f)); for (int b = 1; b <= 22; ++b) if (X(float(b)) < halsEnde - 3) g.fillRect(X(float(b)) - 1, cy - hoch / 2 - 9, 2.f, hoch + 18);
    g.setColour(f.buehne.withAlpha(.5f)); for (int b : {3, 5, 7, 9, 15, 17}) g.fillEllipse(juce::Rectangle<float>(7, 7).withCentre({(X(float(b)) + X(float(b - 1))) / 2, cy})); for (float s : {-1.f, 1.f}) g.fillEllipse(juce::Rectangle<float>(7, 7).withCentre({(X(12) + X(11)) / 2, cy + s * spr}));
    if (el) { g.setColour(f.tinte); auto ta = [&](float lage, float br) { g.fillRoundedRectangle(juce::Rectangle<float>(br, hoch + 16).withCentre({xs * (1 - lage), cy}), 4); }; if (m == 2) ta(.235f, 24); else if (m == 3) { ta(.235f, 13); ta(.150f, 13); ta(.075f, 13); } else { ta(.235f, 26); ta(.095f, 26); } }
    g.setColour(f.tinte); g.fillRoundedRectangle(juce::Rectangle<float>(13, hoch + (el ? 14.f : 54.f)).withCentre({xs + 4, cy}), 3);
    // Saiten, tiefe E unten wie beim Blick auf die eigene Gitarre
    for (int s = 0; s < kSaiten; ++s) { const float y = cy + hoch / 2 - spr * float(s); const int bu = p.synth.bundAnzeige[s].load(); const float x0 = bu > 0 ? X(float(bu)) : 0, laut = stille < .5f ? p.synth.saitenLaut[s].load() : 0; blitz[s] += .5f * (std::min(1.f, 14 * laut) - blitz[s]); const float a = 5.5f * blitz[s];
        for (int d = -1; d <= 1; ++d) { if (d && a < .3f) continue; Path q; q.startNewSubPath(0, y); q.lineTo(x0, y); const float h = d == 0 ? a * .3f * std::sin(uhr * 70 + float(s)) : a * float(d); q.quadraticTo((x0 + xs) / 2, y + 2 * h, xs + 3, y); const bool aufHals = true; juce::ignoreUnused(aufHals); g.setColour((d ? cText.withAlpha(.4f) : cText)); g.strokePath(q, juce::PathStrokeType((d ? .8f : 1.f) * (2.9f - .32f * float(s)))); }
        if (bu > 0) { g.setColour(Colour(0xffff6a3d)); g.fillEllipse(juce::Rectangle<float>(15, 15).withCentre({(X(float(bu)) + X(float(bu - 1))) / 2, y})); } }
    juce::ignoreUnused(H);
}
void Buehne::wirke(const juce::MouseEvent& e) {
    if (engine == 1) { const float sp = klemm(e.position.x / float(getWidth()), 0, 1) * kSpalten - .5f, ze = (1 - klemm(e.position.y / float(getHeight()), 0, 1)) * kZeilen - .5f; auto& m = p.synth.material;
        if (e.mods.isRightButtonDown() || e.mods.isAltDown()) { for (int z = std::max(0, int(ze) - 4); z < std::min(kZeilen, int(ze) + 5); ++z) for (int s = std::max(0, int(sp) - 3); s < std::min(kSpalten, int(sp) + 4); ++s) m.setze(z, s, m.lies(z, s) * .6f); } else m.verletze(ze, sp, .3f, 1.7f, 1.1f); }
    else { const auto a = achsen(); auto s = [&](const char* id, float v) { p.apvts.getParameter(id)->setValueNotifyingHost(klemm(v, 0, 1)); }; s(a.first, engine == Klampfe ? (steg().x - e.position.x) / (steg().x * .5f) : (e.position.x - 16) / float(getWidth() - 32)); s(a.second, 1 - (e.position.y - 16) / float(getHeight() - 32)); }
    maus = e.position;
}
void Buehne::mouseDown(const juce::MouseEvent& e) { malt = true; if (engine != 1) { const auto a = achsen(); p.apvts.getParameter(a.first)->beginChangeGesture(); p.apvts.getParameter(a.second)->beginChangeGesture(); } wirke(e); }
void Buehne::mouseDrag(const juce::MouseEvent& e) { if (malt) wirke(e); }
void Buehne::mouseUp(const juce::MouseEvent&) { if (malt && engine != 1) { const auto a = achsen(); p.apvts.getParameter(a.first)->endChangeGesture(); p.apvts.getParameter(a.second)->endChangeGesture(); } malt = false; }
void Buehne::mouseMove(const juce::MouseEvent& e) { maus = e.position; }
void Buehne::mouseExit(const juce::MouseEvent&) { maus = {-1, -1}; }
void Buehne::filesDropped(const juce::StringArray& a, int, int) { zieht = false; if (a.size() > 0) p.ladeSample(juce::File(a[0])); }

// ================================================================ LFO
static void benenneZiele(juce::ComboBox& c, int engine) { const auto n = zielNamen(engine); const int s = c.getSelectedId(); for (int i = 1; i <= 6; ++i) c.changeItemText(i + 1, n[i]); if (s >= 2 && s <= 7) c.setText(n[s - 1], juce::dontSendNotification); }
LfoFeld::LfoFeld(ScopeProcessor& pr, Stil& st) : p(pr), stil(st) { neu.setClickingTogglesState(true); neu.setTooltip("Startet bei jeder Note von vorn"); addAndMakeVisible(neu); neu.setBounds(250, 5, 84, 20); }
void LfoFeld::leeren() { for (auto* k : kn) k->s.setLookAndFeel(nullptr); for (auto* a : au) a->c.setLookAndFeel(nullptr); neuB.reset(); kn.clear(); au.clear(); }
void LfoFeld::benenne(int e) { engine = e; for (auto* a : au) if (a->id.contains("ziel")) benenneZiele(a->c, e); repaint(); }
void LfoFeld::waehle(int i) {
    if (i == nr) return; leeren(); nr = i; const String l = "lfo" + String(i + 1); auto hi = [this](const String& s) { if (hilfe) hilfe(s); };
    const char* k[] = {"_tempo", "_tiefe", "_tiefe2"}; const int kx[] = {138, 302, 360}; for (int j = 0; j < 3; ++j) { auto* q = kn.add(new Knopf(p, stil, l + k[j], false)); if (j == 1) q->name = "Tiefe 1"; q->hilfe = hi; q->setBounds(kx[j], 28, 58, 74); addAndMakeVisible(q); }
    const char* a[] = {"_form", "_sync", "_ziel", "_ziel2"}; for (int j = 0; j < 4; ++j) { auto* q = au.add(new Auswahl(p, stil, l + a[j], {})); q->hilfe = hi; q->setBounds(j < 2 ? 198 : 426, j % 2 ? 67 : 32, j < 2 ? 102 : 156, 30); addAndMakeVisible(q); }
    neuB = std::make_unique<juce::ButtonParameterAttachment>(*p.apvts.getParameter(l + "_neu"), neu); benenne(engine);
}
void LfoFeld::takt() { repaint(bild().toNearestInt().expanded(4)); }
void LfoFeld::paint(Graphics& g) {
    const auto& f = farben(stil.engine); g.setColour(cFlaeche); g.fillRoundedRectangle(getLocalBounds().toFloat(), 8); g.setColour(f.akzent); g.setFont(stil.text(15, true)); g.drawText("LFO", 12, 4, 40, 22, Justification::centredLeft);
    auto w = [&](int i, const char* e) { return p.apvts.getRawParameterValue("lfo" + String(i + 1) + e)->load(); };
    for (int i = 0; i < kLfo; ++i) { const bool aktiv = (w(i, "_tiefe") != 0 && w(i, "_ziel") > .5f) || (w(i, "_tiefe2") != 0 && w(i, "_ziel2") > .5f); const auto r = tab(i); g.setColour(i == nr ? f.akzent : cRille); g.fillRoundedRectangle(r.toFloat(), 4); g.setColour(i == nr ? cGrund : aktiv ? f.akzent : cLeise); g.setFont(stil.text(15, i == nr || aktiv)); g.drawText(String(i + 1), r, Justification::centred); }
    const auto r = bild(); g.setColour(Colour(0xff17181c)); g.fillRoundedRectangle(r, 5); g.setColour(cRille); g.fillRect(r.getX() + 4, r.getCentreY(), r.getWidth() - 8, 1.f); const int form = int(w(nr, "_form") + .5f); const float hy = r.getHeight() * .40f; auto Y = [&](float v) { return r.getCentreY() - hy * v; };
    Path k; const int N = int(r.getWidth()) - 12; Zufall z; z.s = 12345; float a = z.bi(), b2 = z.bi(); int seg = -1; for (int i = 0; i <= N; ++i) { const float x = float(i) / float(N); float v; if (form == 4 || form == 5) { const float q = x * 5; if (int(q) != seg) { seg = int(q); a = b2; b2 = z.bi(); } const float t = q - std::floor(q); v = form == 4 ? b2 : a + t * t * (3 - 2 * t) * (b2 - a); } else v = lfoForm(form, std::min(x, .9999f), p.synth.kurve[nr].data()); const juce::Point<float> q(r.getX() + 6 + float(i), Y(v)); i ? k.lineTo(q) : k.startNewSubPath(q); }
    g.setColour(f.akzent); g.strokePath(k, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved)); const juce::Point<float> pt(r.getX() + 6 + float(N) * p.synth.lfoOrt[nr].load(), Y(p.synth.lfoAnzeige[nr].load())); g.setColour(cText); g.fillEllipse(juce::Rectangle<float>(8, 8).withCentre(pt));
}
void LfoFeld::zeichne(const juce::MouseEvent& e) { // Luecken bei schnellem Ziehen auffuellen
    const auto r = bild(); const int i = juce::jlimit(0, kKurve - 1, int((e.position.x - r.getX() - 6) / (r.getWidth() - 12) * kKurve)); const float v = klemm((r.getCentreY() - e.position.y) / (r.getHeight() * .40f), -1, 1); auto& k = p.synth.kurve[nr];
    const int von = letzter < 0 ? i : letzter; const float v0 = k[size_t(von)].load(); const int n = std::abs(i - von); for (int j = 0; j <= n; ++j) k[size_t(von + (i > von ? j : -j))].store(n ? mix(v0, v, float(j) / float(n)) : v); letzter = i; repaint();
}
void LfoFeld::mouseDown(const juce::MouseEvent& e) {
    for (int i = 0; i < kLfo; ++i) if (tab(i).contains(e.getPosition())) { waehle(i); repaint(); return; }
    if (bild().contains(e.position)) { const String id = "lfo" + String(nr + 1) + "_form"; const int form = int(p.apvts.getRawParameterValue(id)->load() + .5f); if (form != kFormen - 1) { if (form != 4 && form != 5) for (int i = 0; i < kKurve; ++i) p.synth.kurve[nr][size_t(i)].store(klemm(lfoForm(form, float(i) / kKurve, p.synth.kurve[nr].data()), -1, 1)); p.setze(id, float(kFormen - 1)); } zeichnet = true; letzter = -1; zeichne(e); }
}
void LfoFeld::mouseDrag(const juce::MouseEvent& e) { if (zeichnet) zeichne(e); }

// ================================================================ Editor
void ScopeEditor::Tab::paint(Graphics& g) {
    const auto& f = farben(nr); const bool an = e.engine == nr; auto r = getLocalBounds().toFloat(); g.setColour(an ? f.buehne : isMouseOver() ? Colour(0xff2d3038) : cFlaeche); g.fillRoundedRectangle(r, 8);
    const Colour t = an ? f.tinte : cText; const char* unter[] = {"Der Takt erzeugt den Ton", "Dein Spiel hinterlässt Spuren", "Aus Samples werden Körper", "Trommeln in fremden Räumen", "Alles kann singen", "Karplus-Strong, die weiterlebt", "Saiten, Holz, Tonabnehmer, Amp"};
    g.setColour(an ? f.tinte : f.akzent); const auto z = r.removeFromLeft(58).withSizeKeepingCentre(30, 30); const juce::PathStrokeType st(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    if (nr == 0) for (int i = 0; i < 4; ++i) { Path p; const float y = z.getY() + 3 + 8 * float(i), o = i == 2 ? 5.f : 0.f; for (int k = 0; k <= 20; ++k) { const float x = z.getX() + float(k) * 1.5f, yy = y + 2.6f * std::sin((float(k) + o) * .63f); k ? p.lineTo(x, yy) : p.startNewSubPath(x, yy); } g.strokePath(p, st); }
    else if (nr == 1) { Path p; p.startNewSubPath(z.getX(), z.getY() + 9); p.lineTo(z.getX() + 11, z.getY() + 9); p.lineTo(z.getX() + 15, z.getY() + 24); p.lineTo(z.getX() + 19, z.getY() + 4); p.lineTo(z.getX() + 22, z.getY() + 13); p.lineTo(z.getRight(), z.getY() + 13); g.strokePath(p, st); }
    else if (nr == 2) for (int i = 0; i < 3; ++i) { Path p; for (int k = 0; k <= 40; ++k) { const float a = 2 * kPi * float(k) / 40, R = (15 - 5 * float(i)) * (1 + .16f * std::sin(3 * a + .5f)); const juce::Point<float> q(z.getCentreX() + R * std::cos(a), z.getCentreY() + R * std::sin(a)); k ? p.lineTo(q) : p.startNewSubPath(q); } g.strokePath(p, st); }
    else if (nr == 4) { for (float x : {-8.f, 8.f}) g.fillEllipse(juce::Rectangle<float>(6, 6).withCentre({z.getCentreX() + x, z.getY() + 6})); g.fillRoundedRectangle(juce::Rectangle<float>(18, 13).withCentre({z.getCentreX(), z.getY() + 21}), 6.5f); }
    else if (nr == 5) { Path p; for (int k = 0; k <= 90; ++k) { const float a = 2 * kPi * float(k) / 90, R = 11.5f + 2.6f * std::sin(7 * a); const juce::Point<float> q(z.getCentreX() + R * std::cos(a), z.getCentreY() + R * std::sin(a)); k ? p.lineTo(q) : p.startNewSubPath(q); } p.closeSubPath(); g.strokePath(p, st); }
    else if (nr == 6) { Path p; p.addEllipse(z.getX(), z.getY() + 11, 18, 18); p.addEllipse(z.getX() + 10, z.getY() + 7, 13, 13); g.fillPath(p); g.drawLine(z.getX() + 16, z.getY() + 14, z.getRight() - 1, z.getY() + 1, 4); g.setColour(an ? f.buehne : cFlaeche); g.fillEllipse(z.getX() + 9, z.getY() + 13, 7, 7); }
    else { g.drawEllipse(z.reduced(1), 2.2f); for (int i = 1; i < 4; ++i) { const float R = 13.f * std::tanh(float(i) * .75f); for (int k = 0; k < 4 * i; ++k) { const float a = 2 * kPi * float(k) / float(4 * i) + float(i) * .4f, d = 2.6f - .5f * float(i); g.fillEllipse(z.getCentreX() + R * std::cos(a) - d, z.getCentreY() + R * std::sin(a) - d, 2 * d, 2 * d); } } }
    auto tx = r.withTrimmedRight(8).toNearestInt(); g.setColour(t); g.setFont(e.stil.gross(17)); g.drawText(engineNamen()[nr], tx.removeFromTop(getHeight() / 2 + 3).withTrimmedBottom(2), Justification::bottomLeft); g.setColour(an ? f.tinte.withAlpha(.9f) : cLeise); g.setFont(e.stil.text(14)); g.drawFittedText(U(unter[nr]), tx.withTrimmedTop(2), Justification::topLeft, 1, .8f);
}
void ScopeEditor::Tab::mouseDown(const juce::MouseEvent&) {
    const char* was[] = {"Halte eine Taste: Die hellen und dunklen Felder sind Wellen. Der Takt des Mediums lässt sie wachsen und bestimmt die Tonhöhe.",
        "Die weiße Linie ist deine Saite. Dunkle Stellen sind verschlissen. Mit der Maus kannst du das Material selbst verletzen.",
        "Der Umriss ist der klingende Körper, rechts stehen seine Teiltöne. Zieh ein eigenes Sample hierher, um einen neuen zu bauen.",
        "Die Punkte sind das Fell einer Trommel. Zieh nach oben für mehr Dimensionen, zur Seite für mehr Krümmung.",
        "Links der Rachen, rechts das Gesicht dazu. Zieh zur Seite für den Vokal, nach oben für einen Riesen, nach unten für ein Insekt.",
        "Der Ring ist eine Schwingung der Saite. Zieh nach oben für mehr Leben, zur Seite für anderes Material. Rechts schaltest du das Strumming ein.",
        "Zieh über die Saiten: nach links zum Hals klingt es weich, rechts am Steg scharf. Nach oben schlägst du härter an."};
    e.p.setze("engine", float(nr)); e.p.meldung = U(was[nr]); e.aktualisiere(0); }

juce::Rectangle<int> ScopeEditor::PresetFeld::artFeld(int i) const { const int b = (getWidth() - 12 * 6) / 13; return {i * (b + 6), 0, b, 32}; }
juce::Rectangle<int> ScopeEditor::PresetFeld::klangFeld(int i) const { const int b = (getWidth() - 3 * 8 - 14) / 4; return {(i % 4) * (b + 8), 42 + (i / 4) * 44 - int(weg), b, 38}; }
int ScopeEditor::PresetFeld::hoechstens() const { return std::max(0, (int(liste().size()) + 3) / 4 * 44 - 6 - (getHeight() - 42)); }
void ScopeEditor::PresetFeld::rolle(float w) { weg = klemm(w, 0, float(hoechstens())); repaint(); }
void ScopeEditor::PresetFeld::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& d) { rolle(weg - d.deltaY * 260); }
void ScopeEditor::PresetFeld::mouseDrag(const juce::MouseEvent& m) { if (amBalken) rolle((float(m.y) - 42) / float(getHeight() - 42) * float(hoechstens() + getHeight() - 42) - float(getHeight() - 42) / 2); }
std::vector<int> ScopeEditor::PresetFeld::liste() const { std::vector<int> v; for (int i = 0; i < kPresets; ++i) if (presets[i].art == art) v.push_back(i); return v; }
void ScopeEditor::PresetFeld::paint(Graphics& g) {
    const auto& fa = farben(e.engine); const auto name = e.p.holePreset();
    for (int i = 0; i < kKategorien; ++i) { const auto r = artFeld(i); const bool an = i == art; g.setColour(an ? fa.akzent : r.contains(unter) ? Colour(0xff464a56) : cRille); g.fillRoundedRectangle(r.toFloat(), 5); g.setColour(an ? cGrund : cText); g.setFont(e.stil.text(15.5f, an)); g.drawFittedText(U(kategorieNamen[i]), r.reduced(4, 0), Justification::centred, 1, .8f); }
    if (const int h = hoechstens(); h > 0) { const float H = float(getHeight() - 42), a = H * H / (H + float(h)); g.setColour(cRille); g.fillRoundedRectangle(float(getWidth()) - 7, 42, 7, H, 3.5f); g.setColour(cLeise); g.fillRoundedRectangle(float(getWidth()) - 7, 42 + (H - a) * weg / float(h), 7, a, 3.5f); }
    g.reduceClipRegion(0, 42, getWidth(), getHeight() - 42);
    const auto l = liste(); for (size_t k = 0; k < l.size(); ++k) { const auto r = klangFeld(int(k)); if (r.getBottom() < 42 || r.getY() > getHeight()) continue; const auto& pr = presets[l[k]]; const auto& f = farben(pr.engine); const bool an = name == U(pr.name);
        g.setColour(an ? f.buehne : r.contains(unter) ? Colour(0xff363943) : cFlaeche); g.fillRoundedRectangle(r.toFloat(), 6); g.setColour(an ? f.tinte : f.akzent); g.fillEllipse(float(r.getX()) + 14, float(r.getCentreY()) - 4.5f, 9, 9); g.setColour(an ? f.tinte : cText); g.setFont(e.stil.text(17, an)); g.drawFittedText(U(pr.name), r.withTrimmedLeft(34).withTrimmedRight(8), Justification::centredLeft, 1, .8f); }
}
void ScopeEditor::PresetFeld::mouseMove(const juce::MouseEvent& m) { unter = m.getPosition(); repaint(); }
void ScopeEditor::PresetFeld::mouseDown(const juce::MouseEvent& m) {
    for (int i = 0; i < kKategorien; ++i) if (artFeld(i).contains(m.getPosition())) { art = i; weg = 0; repaint(); return; }
    amBalken = hoechstens() > 0 && m.x > getWidth() - 14; if (amBalken) { mouseDrag(m); return; } if (m.y < 42) return;
    const auto l = liste(); for (size_t k = 0; k < l.size(); ++k) if (klangFeld(int(k)).contains(m.getPosition())) { e.p.ladePreset(l[k]); bekannt = l[k]; e.aktualisiere(0); repaint(); return; }
}

ScopeEditor::ScopeEditor(ScopeProcessor& pr) : AudioProcessorEditor(pr), p(pr), buehne(pr, stil), lfo(pr, stil), tasten(pr.tasten, juce::MidiKeyboardComponent::horizontalKeyboard) {
    setLookAndFeel(&stil); addAndMakeVisible(f);
    for (int i = 0; i < kEngines; ++i) f.addAndMakeVisible(tabs.add(new Tab(*this, i))); f.addAndMakeVisible(buehne);
    auto hi = [this](const String& s) { hilfeText = s; };
    for (auto* id : {"schlag", "haerte", "rauschen", "strich", "extern", "ort", "abkling", "hell", "env_a", "env_d", "env_s", "env_r", "cut", "reso", "filthuelle", "stimmen", "gleiten", "bend", "rad_tiefe", "strum_zeit", "drive", "delay", "delay_fb", "hall", "hall_groesse", "laut"}) { auto* k = klein.add(new Knopf(p, stil, id, false)); k->hilfe = hi; f.addAndMakeVisible(k); }
    const char* w[][2] = {{"rad_ziel", "Ziel"}, {"delay_zeit", "Echozeit"}, {"obja", "Körper A"}, {"objb", "Körper B"}, {"strum", "Strumming"}, {"strum_griff", "Griff"}, {"gitarre", "Modell"}};
    for (auto& x : w) { auto* a = wahl.add(new Auswahl(p, stil, x[0], U(x[1]))); a->hilfe = hi; f.addAndMakeVisible(a); }
    for (auto* id : {"m_charakter", "m_farbe", "m_laenge", "m_bewegung", "m_raum"}) { auto* k = makro.add(new Knopf(p, stil, id, true)); k->hilfe = hi; f.addAndMakeVisible(k); }
    f.addAndMakeVisible(presetFeld); f.addAndMakeVisible(lfo); lfo.hilfe = hi; lfo.waehle(0);
    for (auto* k : klein) if (zielNr(k->id, 0)) k->s.menue = [this, k] { modMenue(k->id); }; for (auto* k : makro) k->s.menue = [this, k] { modMenue(k->id); }; f.addAndMakeVisible(einfach); f.addAndMakeVisible(profi); einfach.onClick = [this] { p.profi = false; ansicht(); }; profi.onClick = [this] { p.profi = true; ansicht(); };
    for (auto* b : {&zurueck, &vor, &preset, &sichern, &frost, &altern, &neu, &sample}) f.addAndMakeVisible(b);
    for (auto* b : {&frost, &altern, &neu, &sample}) b->getProperties().set("buehne", true); preset.getProperties().set("links", true); zurueck.setTitle("Vorheriger Klang"); vor.setTitle(U("Nächster Klang"));
    zurueck.onClick = [this] { p.ladePreset(p.presetNr - 1); }; vor.onClick = [this] { p.ladePreset(p.presetNr + 1); }; preset.onClick = [this] { presetMenue(); }; sichern.onClick = [this] { speichern(); };
    frost.setClickingTogglesState(true); frostB = std::make_unique<juce::ButtonParameterAttachment>(*p.apvts.getParameter("frost"), frost);
    altern.onClick = [this] { p.synth.material.altern(uint32_t(juce::Random::getSystemRandom().nextInt()), .35f); }; neu.onClick = [this] { p.synth.material.neu(); };
    sample.onClick = [this] { wahlDatei = std::make_unique<juce::FileChooser>(U("Sample wählen"), juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3"); wahlDatei->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& c) { if (c.getResult().existsAsFile()) p.ladeSample(c.getResult()); }); };
    tasten.setAvailableRange(24, 108); tasten.setScrollButtonsVisible(false); tasten.setColour(juce::MidiKeyboardComponent::whiteNoteColourId, Colour(0xffe9e7e2)); tasten.setColour(juce::MidiKeyboardComponent::blackNoteColourId, cGrund); tasten.setColour(juce::MidiKeyboardComponent::keySeparatorLineColourId, Colour(0xff9a9890)); tasten.setColour(juce::MidiKeyboardComponent::shadowColourId, juce::Colours::transparentBlack); tasten.setColour(juce::MidiKeyboardComponent::textLabelColourId, Colour(0xff5c5b57)); f.addAndMakeVisible(tasten);
    ordne(); setzeEngine(int(p.apvts.getRawParameterValue("engine")->load() + .5f));
    setResizable(true, true); getConstrainer()->setFixedAspectRatio(double(BR) / HO); setResizeLimits(780, 780 * HO / BR, 2400, 2400 * HO / BR); const int b = int(p.fensterBreite); setSize(b, b * HO / BR); startTimerHz(40);
}
ScopeEditor::~ScopeEditor() { stopTimer(); for (auto* k : klein) k->s.setLookAndFeel(nullptr); for (auto* k : gross) k->s.setLookAndFeel(nullptr); for (auto* k : makro) k->s.setLookAndFeel(nullptr); for (auto* a : wahl) a->c.setLookAndFeel(nullptr); setLookAndFeel(nullptr); }

void ScopeEditor::ordne() {
    einfach.setBounds(204, 14, 76, 34); profi.setBounds(284, 14, 70, 34); for (int i = 0; i < 5; ++i) makro[i]->setBounds(16 + i * 1168 / 5 + 48, 412, 1168 / 5 - 96, 116); presetFeld.setBounds(16, 546, 1168, 212);
    zurueck.setBounds(372, 14, 34, 34); preset.setBounds(410, 14, 316, 34); vor.setBounds(730, 14, 34, 34); sichern.setBounds(774, 14, 104, 34);
    { constexpr int folge[kEngines] = {0, 6, 5, 4, 2, 3, 1}; for (int i = 0; i < kEngines; ++i) tabs[folge[i]]->setBounds(16, 64 + i * 328 / 7 + 0, 250, 42); } buehne.setBounds(276, 64, 908, 328);
    auto knopf = [&](const String& id) -> juce::Component* { for (auto* k : klein) if (k->id == id) return k; for (auto* a : wahl) if (a->id == id) return a; return nullptr; };
    gruppen.clear(); auto reihe = [&](int y, int h, std::initializer_list<std::pair<const char*, std::initializer_list<const char*>>> gs, int x0, int x1) {
        const int luft = 10; float eh = 0; for (auto& g : gs) for (auto* id : g.second) eh += dynamic_cast<Auswahl*>(knopf(id)) ? 1.5f : 1.f; const float br = (float(x1 - x0) - float(luft) * float(gs.size() - 1) - 12.f * float(gs.size())) / eh; float x = float(x0);
        for (auto& g : gs) { const float xs = x; x += 6; for (auto* id : g.second) { auto* k = knopf(id); const float w1 = br * (dynamic_cast<Auswahl*>(k) ? 1.5f : 1.f); k->setBounds(juce::Rectangle<float>(x + 3, float(y + 28), w1 - 6, float(h - 34)).toNearestInt()); x += w1; } x += 6; gruppen.push_back({U(g.first), juce::Rectangle<float>(xs, float(y), x - xs, float(h)).toNearestInt()}); x += float(luft); } };
    reihe(404, 122, {{"Anregung", {"schlag", "haerte", "rauschen", "strich", "extern", "ort"}}}, 736, 1184);
    reihe(536, 106, {{"Körper", {"abkling", "hell"}}, {"Hüllkurve", {"env_a", "env_d", "env_s", "env_r"}}, {"Filter", {"cut", "reso", "filthuelle"}}, {"Spiel", {"stimmen", "gleiten", "bend"}}}, 16, 1184);
    reihe(652, 106, {{"Modrad", {"rad_tiefe", "rad_ziel"}}, {"Effekte", {"drive", "delay", "delay_zeit", "delay_fb", "hall", "hall_groesse"}}}, 616, 1184); lfo.setBounds(16, 652, 590, 106);
    knopf("laut")->setBounds(1108, 2, 76, 58); knopf("strum")->setBounds(1026, 74, 148, 54); knopf("strum_griff")->setBounds(1026, 134, 148, 54); knopf("strum_zeit")->setBounds(1050, 194, 100, 74); knopf("gitarre")->setBounds(1026, 74, 148, 54);
    tasten.setBounds(16, 768, 1168, 66); tasten.setKeyWidth(1168.f / 50.f); // C1 bis C8: 50 weisse Tasten
    sample.setBounds(850, 74, 134, 32); frost.setBounds(828, 74, 110, 32); altern.setBounds(944, 74, 90, 32); neu.setBounds(1040, 74, 134, 32);
    knopf("obja")->setBounds(826, 330, 170, 54); knopf("objb")->setBounds(1002, 330, 170, 54); sample.setBounds(1040, 74, 134, 32);
}
void ScopeEditor::setzeEngine(int e) {
    if (e == engine) return; engine = e; stil.engine = e; gross.clear();
    for (int i = 0; i < 6; ++i) { auto* k = gross.add(new Knopf(p, stil, engineRegler[e][i].id, true)); k->hilfe = [this](const String& s) { hilfeText = s; }; k->s.menue = [this, k] { modMenue(k->id); }; k->setBounds(24 + i * 116, 412, 112, 108); f.addAndMakeVisible(k); }
    for (auto* b : {&frost, &altern, &neu}) b->setVisible(e == 1); sample.setVisible(e == 2 || e == 4); if (e == 4) sample.setBounds(860, 337, 134, 32); else sample.setBounds(1040, 74, 134, 32);
    lfo.benenne(e); for (auto* a : wahl) if (a->id == "rad_ziel") benenneZiele(a->c, e);
    ansicht(); tasten.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, e == Saite ? farben(e).tief : farben(e).akzent); tasten.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, farben(e).akzent.withAlpha(.35f)); f.repaint();
}
void ScopeEditor::ansicht() {
    const bool pf = p.profi; einfach.setToggleState(!pf, juce::dontSendNotification); profi.setToggleState(pf, juce::dontSendNotification);
    for (auto* k : klein) k->setVisible(k->id == "strum_zeit" ? engine == Saite || engine == Klampfe : pf || k->id == "laut"); for (auto* k : gross) k->setVisible(pf); for (auto* k : makro) k->setVisible(!pf); presetFeld.setVisible(!pf); lfo.setVisible(pf);
    for (auto* a : wahl) { a->setVisible(a->id == "gitarre" ? engine == Klampfe : a->id.startsWith("strum") ? engine == Saite || engine == Klampfe : a->id == "obja" ? engine == 2 || engine == 4 : a->id == "objb" ? engine == 2 : pf); if (a->id == "obja") a->setBounds(engine == 4 ? 1002 : 826, 330, 170, 54); if (a->id.startsWith("strum")) a->setTopLeftPosition(1026, (engine == Klampfe ? 130 : 74) + (a->id == "strum" ? 0 : 56)); } for (auto* k : klein) if (k->id == "strum_zeit") k->setTopLeftPosition(1050, engine == Klampfe ? 246 : 194); f.repaint();
}
void ScopeEditor::modMenue(const String& id) { // Rechtsklick: Regler mit einem LFO verbinden
    const int zi = zielNr(id, engine); if (zi <= 0) return; auto w = [this](const String& q) { return p.apvts.getRawParameterValue(q)->load(); }; juce::PopupMenu m; const auto n = zielNamen(engine); m.addSectionHeader(n[zi] + " bewegen mit"); bool ir = false;
    for (int i = 1; i <= kLfo; ++i) { const String l = "lfo" + String(i); const int a = int(w(l + "_ziel") + .5f), b = int(w(l + "_ziel2") + .5f); const bool fa = a > 0 && w(l + "_tiefe") != 0, fb = b > 0 && w(l + "_tiefe2") != 0, hier = (fa && a == zi) || (fb && b == zi); ir |= hier; String t = "LFO " + String(i); if (!hier && (fa || fb)) t << "  (" << (fa ? n[a] : String()) << (fa && fb ? ", " : "") << (fb ? n[b] : String()) << ")"; m.addItem(i, t, true, hier); }
    const bool rad = int(w("rad_ziel") + .5f) == zi && w("rad_tiefe") != 0; m.addItem(20, "Modrad", true, rad); m.addSeparator(); m.addItem(30, U("Alle Verbindungen lösen"), ir || rad); m.setLookAndFeel(&stil); juce::Component::SafePointer<ScopeEditor> s(this);
    m.showMenuAsync(juce::PopupMenu::Options().withMousePosition(), [s, zi, w](int r) { if (!s || r == 0) return; auto& q = s->p; auto loese = [&](const String& l) { for (auto* e : {"", "2"}) if (int(w(l + "_ziel" + e) + .5f) == zi) { q.setze(l + "_ziel" + e, 0); q.setze(l + "_tiefe" + e, 0); } };
        if (r <= kLfo) { const String l = "lfo" + String(r); const bool da = (int(w(l + "_ziel") + .5f) == zi && w(l + "_tiefe") != 0) || (int(w(l + "_ziel2") + .5f) == zi && w(l + "_tiefe2") != 0); if (da) loese(l); else { loese(l); const bool frei = w(l + "_tiefe") == 0 || w(l + "_ziel") < .5f; const String e = frei ? "" : "2"; q.setze(l + "_ziel" + e, float(zi)); q.setze(l + "_tiefe" + e, zi == 10 ? .12f : .4f); } s->lfo.waehle(r - 1); s->lfo.repaint(); }
        else if (r == 20) { q.setze("rad_ziel", float(zi)); q.setze("rad_tiefe", .5f); } else { for (int i = 1; i <= kLfo; ++i) loese("lfo" + String(i)); if (int(w("rad_ziel") + .5f) == zi) q.setze("rad_tiefe", 0); } });
}
void ScopeEditor::modAnzeige() {
    float summe[kZiele]{}; bool dran[kZiele]{}; auto w = [this](const String& q) { return p.apvts.getRawParameterValue(q)->load(); }; auto dazu = [&](float zi, float m, float tiefe) { const int i = int(zi + .5f); if (i > 0 && i < kZiele && tiefe != 0) { summe[i] += m * tiefe; dran[i] = true; } };
    for (int i = 0; i < kLfo; ++i) { const String l = "lfo" + String(i + 1); const float v = p.synth.lfoAnzeige[i].load(); dazu(w(l + "_ziel"), v, w(l + "_tiefe")); dazu(w(l + "_ziel2"), v, w(l + "_tiefe2")); } dazu(w("rad_ziel"), 2 * p.synth.rad, w("rad_tiefe"));
    auto zeig = [&](Knopf* k) { const int zi = zielNr(k->id, engine); if (zi <= 0 || !dran[zi]) { k->setzeMod(-1); return; } const float hub = zi <= 6 ? .5f : zi == 11 || zi >= 35 ? .5f : zielInfo(zi).lo < 0 ? .5f : zielInfo(zi).hub; k->setzeMod(klemm(float(k->s.valueToProportionOfLength(k->s.getValue())) + summe[zi] * hub, 0, 1)); };
    for (auto* k : gross) zeig(k); for (auto* k : klein) zeig(k); for (auto* k : makro) zeig(k); for (auto* k : lfo.kn) zeig(k);
}
void ScopeEditor::aktualisiere(float dt) {
    if (einfach.getToggleState() == p.profi) ansicht();
    if (presetFeld.bekannt != p.presetNr) { presetFeld.bekannt = p.presetNr; const bool andere = presetFeld.art != presets[p.presetNr].art; presetFeld.art = presets[p.presetNr].art; if (andere) presetFeld.weg = 0;
        const auto li = presetFeld.liste(); for (size_t i = 0; i < li.size(); ++i) if (li[i] == p.presetNr) { const auto f1 = presetFeld.klangFeld(int(i)); if (f1.getY() < 42) presetFeld.rolle(presetFeld.weg + float(f1.getY() - 42)); else if (f1.getBottom() > presetFeld.getHeight()) presetFeld.rolle(presetFeld.weg + float(f1.getBottom() - presetFeld.getHeight())); } presetFeld.repaint(); }
    setzeEngine(int(p.apvts.getRawParameterValue("engine")->load() + .5f)); buehne.takt(engine, dt); const auto n = p.holePreset(); if (preset.getButtonText() != n) preset.setButtonText(n);
    for (auto* a : wahl) if (a->id.startsWith("obj")) { const auto o = p.holeObjekt(); const String t = o.isEmpty() ? String("Eigenes") : o; if (a->c.getItemText(5) != t) { const int s = a->c.getSelectedId(); a->c.changeItemText(6, t); if (s == 6) a->c.setText(t, juce::dontSendNotification); } }
    if (p.profi) lfo.takt(); modAnzeige();
    pl = p.synth.pegelL.load(); pr = p.synth.pegelR.load(); f.repaint(880, 0, 230, 60); f.repaint(16, 394, 720, 10); if (p.meldung.isNotEmpty()) { letzteMeldung = p.meldung; p.meldung = {}; meldungRest = 7; } meldungRest -= dt; const String h = hilfeText.isNotEmpty() ? hilfeText : meldungRest > 0 ? letzteMeldung : String(); if (buehne.hinweis != h) { buehne.hinweis = h; f.repaint(); }
}
void ScopeEditor::male(Graphics& g) {
    g.fillAll(cGrund); const auto& fa = farben(engine);
    g.setColour(cText); g.setFont(stil.gross(25)); g.drawText("Scope Synth", 18, 12, 260, 38, Justification::centredLeft);
    for (int i = 0; i < 2; ++i) { const auto r = juce::Rectangle<float>(900, 24.f + 9.f * float(i), 200, 5); g.setColour(cRille); g.fillRoundedRectangle(r, 2.5f); const float db = 20 * std::log10(std::max(1e-4f, i ? pr : pl)), t = klemm((db + 54) / 54, 0, 1); if (t > .01f) { g.setColour(db > -2 ? Colour(0xffff6b5e) : fa.akzent); g.fillRoundedRectangle(r.withWidth(200 * t), 2.5f); } }
    if (!p.profi) { // fuenf Regler in Alltagssprache
        g.setColour(cFlaeche); g.fillRoundedRectangle(16, 404, 1168, 130, 8); const char* w[][2] = {{"vertraut", "fremd"}, {"dunkel", "hell"}, {"kurz", "lang"}, {"ruhig", "lebendig"}, {"trocken", "weit"}}; g.setFont(stil.text(15.5f)); g.setColour(cLeise);
        for (int i = 0; i < 5; ++i) { const int x = 16 + i * 1168 / 5, b = 1168 / 5; g.drawText(U(w[i][0]), x + 4, 478, 70, 22, Justification::centredRight); g.drawText(U(w[i][1]), x + b - 74, 478, 70, 22, Justification::centredLeft); }
        return; }
    g.setColour(cFlaeche); g.fillRoundedRectangle(16, 404, 710, 122, 8);
    for (auto& r : gruppen) { g.setColour(cFlaeche); g.fillRoundedRectangle(r.r.toFloat(), 8); g.setColour(fa.akzent); g.setFont(stil.text(15, true)); g.drawText(r.name, r.r.withHeight(26).withTrimmedLeft(12).withTrimmedTop(4), Justification::centredLeft); }
}
void ScopeEditor::paint(Graphics& g) { g.fillAll(cGrund); }
void ScopeEditor::resized() { f.setBounds(0, 0, BR, HO); f.setTransform(juce::AffineTransform::scale(float(getWidth()) / BR)); p.fensterBreite = float(getWidth()); }

static juce::File ordner() { return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
#if JUCE_MAC
    .getChildFile("Application Support")
#endif
    .getChildFile("SQNZ Music").getChildFile("Scope Synth").getChildFile("Presets"); }
void ScopeEditor::presetMenue() {
    juce::PopupMenu m; for (int e = 0; e < kKategorien; ++e) { juce::PopupMenu u; for (int i = 0; i < kPresets; ++i) if (presets[i].art == e) u.addItem(i + 1, U(presets[i].name), true, i == p.presetNr && p.holePreset() == U(presets[i].name)); m.addSubMenu(U(kategorieNamen[e]), u); }
    auto da = ordner().findChildFiles(juce::File::findFiles, false, "*.scope"); da.sort(); m.addSeparator(); if (da.isEmpty()) m.addItem(999, U("Noch keine eigenen Klänge"), false); else { juce::PopupMenu u; for (int i = 0; i < da.size(); ++i) u.addItem(1000 + i, da[i].getFileNameWithoutExtension()); m.addSubMenu(U("Eigene Klänge"), u); } m.addItem(998, U("Klang aus Datei laden …"));
    m.setLookAndFeel(&stil); juce::Component::SafePointer<ScopeEditor> s(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(preset), [s, da](int r) { if (!s || r == 0) return; auto lade = [s](const juce::File& d) { if (auto x = juce::parseXML(d)) { const float b = s->p.fensterBreite; s->p.ausXml(*x); s->p.fensterBreite = b; s->p.benenne(d.getFileNameWithoutExtension()); } };
        if (r <= kPresets) s->p.ladePreset(r - 1); else if (r >= 1000) lade(da[r - 1000]); else if (r == 998) { s->wahlDatei = std::make_unique<juce::FileChooser>("Klang laden", ordner(), "*.scope"); s->wahlDatei->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [s, lade](const juce::FileChooser& c) { if (s && c.getResult().existsAsFile()) lade(c.getResult()); }); } });
}
void ScopeEditor::speichern() {
    ordner().createDirectory(); wahlDatei = std::make_unique<juce::FileChooser>("Klang speichern", ordner().getChildFile(p.holePreset() + ".scope"), "*.scope"); juce::Component::SafePointer<ScopeEditor> s(this);
    wahlDatei->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [s](const juce::FileChooser& c) { if (!s || c.getResult() == juce::File()) return; const auto d = c.getResult().withFileExtension("scope"); s->p.benenne(d.getFileNameWithoutExtension()); if (!s->p.alsXml()->writeTo(d)) s->p.meldung = U("Speichern fehlgeschlagen: ") + d.getFullPathName(); });
}
