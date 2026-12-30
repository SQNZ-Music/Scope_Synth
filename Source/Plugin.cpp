#include "Plugin.h"
#include "Oberflaeche.h"
using namespace scope;
using juce::String;

// In welcher Ausbaustufe ein Regler dazukam (Audio Unit braucht das, damit alte Projekte ihre Automation behalten)
static int version(const String& id) { return id.startsWith("git") ? 6 : id.startsWith("strum") ? 5 : id.startsWith("m_") || id == "trim" ? 2 : id.startsWith("stim") ? 3 : id.startsWith("ks") || (id.startsWith("lfo") && (id[3] > '2' || id.endsWith("2") || id.endsWith("sync") || id.endsWith("neu"))) ? 4 : 1; }
juce::AudioProcessorValueTreeState::ParameterLayout ScopeProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto wahl = [](const char* id, const String& n, const juce::StringArray& a, int d) { return std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{id, 1}, n, a, d); };
    auto regler = [](const Regler& r, const String& vor) {
        const String id(r.id);
        return std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id, version(id)}, vor + U(r.name), juce::NormalisableRange<float>(r.bipolar ? -1.f : 0.f, 1.f), r.vorgabe,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction([id](float v, int) { return text(id, v); })
                // Eingaben sind Prozent des Reglerwegs; Anzeigen mit Einheit lassen sich nicht eindeutig zuruecklesen
                .withValueFromStringFunction([](const String& t) { return t.replaceCharacter(',', '.').getFloatValue() / 100.f; }));
    };
    l.add(wahl("engine", "Engine", engineNamen(), 0));
    const auto en = engineNamen();
    for (int e = 0; e < kEngines; ++e) { auto g = std::make_unique<juce::AudioProcessorParameterGroup>("g" + String(e), en[e], " | "); for (auto& r : engineRegler[e]) g->addChild(regler(r, en[e] + " ")); l.add(std::move(g)); }
    l.add(wahl("obja", U("Körper A"), objektNamen(), 0), wahl("objb", U("Körper B"), objektNamen(), 1));
    l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"frost", 1}, "Material einfrieren", false));
    for (auto& r : allgemein) { const String id(r.id); l.add(regler(r, id.startsWith("lfo") ? "LFO " + id.substring(3, 4) + " " : id.startsWith("rad") ? "Modrad " : "")); }
    for (int i = 1; i <= kLfo; ++i) { const String p = "lfo" + String(i), n = "LFO " + String(i) + " "; auto w2 = [&](const char* e, const char* na, const juce::StringArray& a, int d) { const String id = p + e; l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{id, version(id)}, n + na, a, d)); };
        w2("_ziel", "Ziel", zielNamen(), i == 1 ? 1 : i == 2 ? 7 : 0); w2("_form", "Form", formNamen(), 0); w2("_ziel2", "Ziel 2", zielNamen(), 0); w2("_sync", "Takt", syncNamen(), 0); const String id = p + "_neu"; l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id, version(id)}, n + "Neustart", false)); }
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"strum", 5}, "Strumming", strumNamen(), 0), std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"strum_griff", 5}, "Strum Griff", juce::StringArray{"Wie gespielt", "Gitarre", "Powerchord"}, 1));
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"gitarre", 6}, "Gitarre Modell", gitarrenNamen(), 1));
    l.add(wahl("rad_ziel", "Modrad Ziel", zielNamen(), 1), wahl("delay_zeit", "Echozeit", delayNamen(), 5));
    l.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"stimmen", 1}, "Stimmen", 1, 16, 8), std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"bend", 1}, "Pitchbend", 0, 24, 2));
    return l;
}

ScopeProcessor::ScopeProcessor()
    : AudioProcessor(BusesProperties().withInput("Sidechain", juce::AudioChannelSet::stereo(), false).withOutput("Ausgang", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "ScopeSynth", layout()) {
    formate.registerBasicFormats();
    auto p = [&](const char* id) { auto* v = apvts.getRawParameterValue(id); jassert(v != nullptr); return v; };
    for (int e = 0; e < kEngines; ++e) for (int i = 0; i < 6; ++i) z.r[e][i] = p(engineRegler[e][i].id);
    z.engine = p("engine"); z.objA = p("obja"); z.objB = p("objb"); z.frost = p("frost"); z.schlag = p("schlag"); z.haerte = p("haerte"); z.rauschen = p("rauschen"); z.strich = p("strich"); z.ext = p("extern"); z.ort = p("ort");
    z.abkling = p("abkling"); z.hell = p("hell"); z.a = p("env_a"); z.d = p("env_d"); z.s = p("env_s"); z.rel = p("env_r"); z.cut = p("cut"); z.reso = p("reso"); z.fh = p("filthuelle");
    for (int i = 0; i < kLfo; ++i) { const char* e[] = {"_tempo", "_tiefe", "_tiefe2", "_ziel", "_ziel2", "_form", "_sync", "_neu"}; for (int k = 0; k < 8; ++k) z.lfo[i][k] = p(("lfo" + String(i + 1) + e[k]).toRawUTF8()); }
    z.rz = p("rad_ziel"); z.rt = p("rad_tiefe"); z.gl = p("gleiten"); z.st = p("stimmen"); z.bend = p("bend"); z.drive = p("drive"); z.delay = p("delay"); z.dfb = p("delay_fb"); z.dz = p("delay_zeit"); z.hall = p("hall"); z.hg = p("hall_groesse"); z.laut = p("laut"); z.modell = p("gitarre"); z.strum = p("strum"); z.strumGriff = p("strum_griff"); z.strumZeit = p("strum_zeit"); { const char* m[] = {"m_charakter", "m_farbe", "m_laenge", "m_bewegung", "m_raum", "trim"}; for (int i = 0; i < 6; ++i) z.makro[i] = p(m[i]); }
    ladePreset(0);
}
ScopeProcessor::~ScopeProcessor() { pool.removeAllJobs(true, 10000); cancelPendingUpdate(); }

bool ScopeProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    const auto o = l.getMainOutputChannelSet(), i = l.getMainInputChannelSet();
    return o == juce::AudioChannelSet::stereo() && (i.isDisabled() || i == juce::AudioChannelSet::mono() || i == juce::AudioChannelSet::stereo());
}
void ScopeProcessor::prepareToPlay(double sr, int block) { lies(); synth.bereit(float(sr)); ext.assign(size_t(std::max(block, 64)), 0.f); }

void ScopeProcessor::lies() {
    auto& w = synth.roh; auto f = [](std::atomic<float>* a) { return a->load(std::memory_order_relaxed); }; auto n = [&](std::atomic<float>* a) { return int(f(a) + .5f); };
    for (int e = 0; e < kEngines; ++e) for (int i = 0; i < 6; ++i) w.r[e][i] = f(z.r[e][i]);
    w.engine = n(z.engine); w.objA = n(z.objA); w.objB = n(z.objB); w.frost = f(z.frost) > .5f; w.schlag = f(z.schlag); w.haerte = f(z.haerte); w.rauschen = f(z.rauschen); w.strich = f(z.strich); w.extern_ = f(z.ext); w.ort = f(z.ort);
    w.abkling = f(z.abkling); w.hell = f(z.hell); w.a = f(z.a); w.d = f(z.d); w.s = f(z.s); w.rel = f(z.rel); w.cut = f(z.cut); w.reso = f(z.reso); w.filtHuelle = f(z.fh);
    for (int i = 0; i < kLfo; ++i) { auto& x = w.lfo[i]; const auto& q = z.lfo[i]; x.tempo = f(q[0]); x.tiefe = f(q[1]); x.tiefe2 = f(q[2]); x.ziel = n(q[3]); x.ziel2 = n(q[4]); x.form = n(q[5]); x.sync = n(q[6]); x.neu = f(q[7]) > .5f; }
    w.radZiel = n(z.rz); w.radTiefe = f(z.rt); w.gleiten = f(z.gl); w.stimmen = n(z.st); w.bend = f(z.bend); w.drive = f(z.drive); w.delay = f(z.delay); w.delayFb = f(z.dfb); w.delayZeit = n(z.dz); w.hall = f(z.hall); w.hallGroesse = f(z.hg); w.laut = f(z.laut); w.modell = n(z.modell); w.strum = n(z.strum); w.strumGriff = n(z.strumGriff); w.strumZeit = f(z.strumZeit);
    w.charakter = f(z.makro[0]); w.farbe = f(z.makro[1]); w.laenge = f(z.makro[2]); w.bewegung = f(z.makro[3]); w.raum = f(z.makro[4]); w.trim = f(z.makro[5]);
}

void ScopeProcessor::midi(const juce::MidiMessage& m) {
    if (m.isNoteOn()) { synth.takten(false); synth.tasteAn(m.getNoteNumber(), m.getFloatVelocity()); }
    else if (m.isNoteOff()) synth.tasteAb(m.getNoteNumber());
    else if (m.isPitchWheel()) synth.bend = klemm(float(m.getPitchWheelValue() - 8192) / 8191.f, -1.f, 1.f);
    else if (m.isController() && m.getControllerNumber() == 1) synth.rad = float(m.getControllerValue()) / 127.f;
    else if (m.isChannelPressure()) synth.rad = float(m.getChannelPressureValue()) / 127.f;
    else if (m.isController() && m.getControllerNumber() == 64) synth.setzePedal(m.getControllerValue() >= 64);
    else if (m.isAllSoundOff()) synth.alleAus(true);
    else if (m.isAllNotesOff()) synth.alleAus(false);
}

void ScopeProcessor::processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer& mb) {
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(); if (n == 0 || b.getNumChannels() < 2) { b.clear(); return; }
    lies();
    if (neuesObjekt.load(std::memory_order_acquire)) { const juce::SpinLock::ScopedTryLockType t(sperre); if (t.isLocked()) { synth.objekt[kObjekte - 1] = wartend; neuesObjekt.store(false); } }
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { if (auto t = pos->getBpm()) synth.roh.bpm = *t; if (pos->getIsPlaying()) if (auto q = pos->getPpqPosition()) synth.lied(*q); }
    tasten.processNextMidiBuffer(mb, 0, n, true);
    // Sidechain sichern, bevor der Ausgang dieselben Kanaele ueberschreibt
    const float* e = nullptr; const int ein = getBusCount(true) > 0 && getBus(true, 0)->isEnabled() ? getMainBusNumInputChannels() : 0;
    if (ein > 0 && synth.roh.extern_ > 0 && int(ext.size()) >= n) { for (int i = 0; i < n; ++i) { float s = 0; for (int c = 0; c < ein; ++c) s += b.getSample(c, i); ext[size_t(i)] = s / float(ein); } e = ext.data(); }
    auto *L = b.getWritePointer(0), *R = b.getWritePointer(1); int t = 0;
    for (const auto m : mb) { const int p = juce::jlimit(t, n, m.samplePosition); if (p > t) { synth.rechne(L + t, R + t, e ? e + t : nullptr, p - t); t = p; } midi(m.getMessage()); }
    if (t < n) synth.rechne(L + t, R + t, e ? e + t : nullptr, n - t);
    for (int c = 2; c < b.getNumChannels(); ++c) b.clear(c, 0, n);
}

// ---------------------------------------------------------------- Zustand
String ScopeProcessor::holePreset() { const juce::ScopedLock l(ergebnisSperre); return presetName; }
String ScopeProcessor::holeObjekt() { const juce::ScopedLock l(ergebnisSperre); return objektName; }
void ScopeProcessor::setze(const String& id, float v) {
    if (auto* p = apvts.getParameter(id)) { p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1(v)); p->endChangeGesture(); }
}
void ScopeProcessor::ladePreset(int nr) {
    presetNr = (nr + kPresets) % kPresets; const auto& pr = presets[presetNr]; const float laut = apvts.getRawParameterValue("laut")->load();
    juce::StringPairArray w; for (const auto& t : juce::StringArray::fromTokens(String(pr.werte), " ", "")) w.set(t.upToFirstOccurrenceOf("=", false, false), t.fromFirstOccurrenceOf("=", false, false));
    for (auto* p : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(p)) {
        const auto id = r->getParameterID(); float v = r->convertFrom0to1(r->getDefaultValue());
        if (id == "engine") v = float(pr.engine); else if (id == "laut") v = laut; else if (id == "bend") continue; else if (id == "trim") v = pr.trim; else if (w.containsKey(id)) v = w[id].getFloatValue();
        r->setValueNotifyingHost(r->convertTo0to1(v));
    }
    synth.kurvenNeu(); synth.material.neu(); if (pr.narben > 0) synth.material.altern(pr.narbenKeim, pr.narben);
    const juce::ScopedLock l(ergebnisSperre); presetName = U(pr.name);
}
std::unique_ptr<juce::XmlElement> ScopeProcessor::alsXml() {
    auto x = apvts.copyState().createXml(); const juce::ScopedLock l(ergebnisSperre); x->setAttribute("preset", presetName); x->setAttribute("presetNr", presetNr); x->setAttribute("breite", double(fensterBreite)); x->setAttribute("profi", profi);
    juce::MemoryBlock m(size_t(kZeilen * kSpalten)); bool was = false; for (int i = 0; i < kZeilen * kSpalten; ++i) { const int v = juce::roundToInt(synth.material.zelle[size_t(i)].load() * 255.f); m[i] = char(v); was |= v > 0; }
    { String k; for (auto& c : synth.kurve) for (auto& v : c) k << juce::roundToInt(v.load() * 1000) << " "; x->setAttribute("kurven", k.trim()); }
    if (was) x->setAttribute("material", m.toBase64Encoding());
    if (hatEigenes) {   // 16 Bit reichen fuer den Anschlagrest
        juce::MemoryOutputStream o; o.writeInt(eigenes.n); o.writeFloat(eigenes.grund); o.writeFloat(eigenes.da); o.writeFloat(eigenes.db); o.writeFloat(eigenes.restRate); o.writeInt(eigenes.restLen);
        for (int i = 0; i < eigenes.n; ++i) { o.writeFloat(eigenes.f[i]); o.writeFloat(eigenes.sigma[i]); o.writeFloat(eigenes.amp[i]); }
        float s = 1e-6f; for (int i = 0; i < eigenes.restLen; ++i) s = std::max(s, std::abs(eigenes.rest[i])); o.writeFloat(s); for (int i = 0; i < eigenes.restLen; ++i) o.writeShort(short(juce::roundToInt(eigenes.rest[i] / s * 32767.f)));
        x->setAttribute("objekt", o.getMemoryBlock().toBase64Encoding()); x->setAttribute("objektName", objektName);
    }
    return x;
}
void ScopeProcessor::ausXml(const juce::XmlElement& x) {
    if (!x.hasTagName(apvts.state.getType())) return;
    auto baum = juce::ValueTree::fromXml(x); for (auto* a : {"material", "objekt", "objektName", "preset", "presetNr", "breite", "profi", "kurven"}) baum.removeProperty(a, nullptr); // gehoert nicht zu den Reglern
    apvts.replaceState(baum); { const juce::ScopedLock l(ergebnisSperre); presetName = x.getStringAttribute("preset", "Eigener Klang"); } presetNr = juce::jlimit(0, kPresets - 1, x.getIntAttribute("presetNr")); fensterBreite = juce::jlimit(780.f, 2400.f, float(x.getDoubleAttribute("breite", 1020))); profi = x.getBoolAttribute("profi", false);
    synth.kurvenNeu(); if (const auto k = juce::StringArray::fromTokens(x.getStringAttribute("kurven"), " ", ""); k.size() == kLfo * kKurve) for (int i = 0; i < k.size(); ++i) synth.kurve[i / kKurve][size_t(i % kKurve)].store(klemm(float(k[i].getIntValue()) / 1000.f, -1.f, 1.f));
    synth.material.neu(); juce::MemoryBlock m; if (m.fromBase64Encoding(x.getStringAttribute("material")) && m.getSize() == size_t(kZeilen * kSpalten)) for (int i = 0; i < kZeilen * kSpalten; ++i) synth.material.zelle[size_t(i)].store(float(juce::uint8(m[i])) / 255.f);
    juce::MemoryBlock o; if (x.hasAttribute("objekt") && o.fromBase64Encoding(x.getStringAttribute("objekt")) && o.getSize() > 28) {
        juce::MemoryInputStream s(o, false); auto neu = std::make_unique<ObjektModell>(); bool gut = true; auto fl = [&] { const float v = s.readFloat(); if (!std::isfinite(v)) gut = false; return v; };
        neu->n = juce::jlimit(0, kObjModen, s.readInt()); neu->grund = std::max(10.f, fl()); neu->da = std::max(1e-3f, fl()); neu->db = std::max(1e-12f, fl()); neu->restRate = juce::jlimit(8000.f, 384000.f, fl()); neu->restLen = juce::jlimit(0, kRestLen, s.readInt());
        for (int i = 0; i < neu->n; ++i) { neu->f[i] = std::max(1.f, fl()); neu->sigma[i] = std::max(.01f, fl()); neu->amp[i] = juce::jlimit(-2.f, 2.f, fl()); }
        const float sk = fl(); for (int i = 0; i < neu->restLen; ++i) neu->rest[i] = float(s.readShort()) / 32767.f * sk;
        if (gut && neu->n > 0) { { const juce::ScopedLock l(ergebnisSperre); eigenes = *neu; hatEigenes = true; objektName = x.getStringAttribute("objektName", "Sample"); } uebergib(*neu); }
    }
}
void ScopeProcessor::getStateInformation(juce::MemoryBlock& d) { copyXmlToBinary(*alsXml(), d); }
void ScopeProcessor::setStateInformation(const void* d, int n) { if (auto x = getXmlFromBinary(d, n)) ausXml(*x); }

// ---------------------------------------------------------------- Sample -> Objekt
void ScopeProcessor::uebergib(const ObjektModell& o) { const juce::SpinLock::ScopedLockType l(sperre); wartend = o; neuesObjekt.store(true, std::memory_order_release); }
void ScopeProcessor::ladeSample(const juce::File& f) {
    if (rechnet.exchange(true)) return; fortschritt.store(0); meldung = {};
    pool.addJob([this, f] {
        auto neu = std::make_unique<ObjektModell>(); int art = 2;
        if (std::unique_ptr<juce::AudioFormatReader> r{formate.createReaderFor(f)}) {
            if (r->sampleRate > 7000 && r->numChannels > 0) {
                const int n = int(std::min<juce::int64>(r->lengthInSamples, juce::int64(r->sampleRate * 5))); juce::AudioBuffer<float> b(int(std::min(2u, r->numChannels)), n); b.clear(); r->read(&b, 0, n, 0, true, true);
                std::vector<float> m(static_cast<size_t>(n)); for (int i = 0; i < n; ++i) m[size_t(i)] = b.getNumChannels() > 1 ? .5f * (b.getSample(0, i) + b.getSample(1, i)) : b.getSample(0, i);
                art = analysiere(m.data(), n, float(r->sampleRate), *neu, &fortschritt) ? 1 : 3;
            }
        }
        { const juce::ScopedLock l(ergebnisSperre); ergebnis = *neu; ergebnisArt = art; ergebnisName = f.getFileNameWithoutExtension(); }
        triggerAsyncUpdate();
    });
}
void ScopeProcessor::handleAsyncUpdate() {
    auto neu = std::make_unique<ObjektModell>(); int art; { const juce::ScopedLock l(ergebnisSperre); art = ergebnisArt; if (art == 1) { eigenes = ergebnis; hatEigenes = true; objektName = ergebnisName; *neu = ergebnis; } }
    if (art == 1) { uebergib(*neu); setze("obja", float(kObjekte - 1)); if (apvts.getRawParameterValue("engine")->load() != 4.f) setze("engine", 2); else setze("stim6", 1.f); meldung = objektName + ": " + String(neu->n) + U(" Schwingungen gefunden, Grundton ") + String(juce::roundToInt(neu->grund)) + " Hz"; }
    else meldung = art == 2 ? U("Diese Datei lässt sich nicht lesen. Bitte WAV, AIFF, FLAC, OGG oder MP3 verwenden.") : U("In dieser Aufnahme schwingt nichts Erkennbares. Kurze Schläge auf Gegenstände eignen sich am besten.");
    rechnet.store(false);
}

juce::AudioProcessorEditor* ScopeProcessor::createEditor() { return new ScopeEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ScopeProcessor(); }
