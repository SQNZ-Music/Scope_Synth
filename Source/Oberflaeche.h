#pragma once
#include "Plugin.h"

struct Farben { juce::Colour buehne, tinte, tief, akzent; };
const Farben& farben(int engine);

struct Stil : juce::LookAndFeel_V4 {
    Stil();
    juce::Typeface::Ptr normal, fett, titel; int engine = 0;
    juce::Font text(float h, bool f = false) const { return juce::Font(juce::FontOptions(f ? fett : normal).withHeight(h)); }
    juce::Font gross(float h) const { return juce::Font(juce::FontOptions(titel).withHeight(h)); }
    juce::Typeface::Ptr getTypefaceForFont(const juce::Font&) override { return normal; }
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override { return text(15); }
    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
    void drawPopupMenuBackground(juce::Graphics&, int, int) override;
    juce::Font getPopupMenuFont() override { return text(16); }
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override;
};

struct Dreher : juce::Slider { std::function<void()> menue; bool rechts = false;
    void mouseDown(const juce::MouseEvent& e) override { rechts = e.mods.isPopupMenu(); if (rechts) { if (menue) menue(); } else juce::Slider::mouseDown(e); }
    void mouseDrag(const juce::MouseEvent& e) override { if (!rechts) juce::Slider::mouseDrag(e); }
    void mouseUp(const juce::MouseEvent& e) override { if (!rechts) juce::Slider::mouseUp(e); } };

// Drehregler mit Name; beim Bedienen erscheint der Wert an Stelle des Namens
struct Knopf : juce::Component {
    Knopf(ScopeProcessor&, Stil&, const juce::String& id, bool gross);
    void paint(juce::Graphics&) override; void resized() override;
    void mouseEnter(const juce::MouseEvent&) override; void mouseExit(const juce::MouseEvent&) override;
    juce::String id, name; bool gross; Stil& stil; Dreher s; float mod = -1; void paintOverChildren(juce::Graphics&) override; void setzeMod(float); std::function<void(const juce::String&)> hilfe;
    std::unique_ptr<juce::SliderParameterAttachment> bindung; bool drauf = false;
};
struct Auswahl : juce::Component {
    Auswahl(ScopeProcessor&, Stil&, const juce::String& id, const juce::String& name);
    void paint(juce::Graphics&) override; void resized() override;
    void mouseEnter(const juce::MouseEvent&) override; void mouseExit(const juce::MouseEvent&) override;
    juce::String id, name; Stil& stil; juce::ComboBox c; std::function<void(const juce::String&)> hilfe; std::unique_ptr<juce::ComboBoxParameterAttachment> bindung;
};

// Die Buehne zeigt den wirklichen Zustand der Simulation
struct Buehne : juce::Component, juce::FileDragAndDropTarget {
    Buehne(ScopeProcessor&, Stil&);
    void paint(juce::Graphics&) override; void resized() override;
    void takt(int engine, float dt);
    void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override; void mouseUp(const juce::MouseEvent&) override; void mouseMove(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override;
    bool isInterestedInFileDrag(const juce::StringArray&) override { return true; }
    void fileDragEnter(const juce::StringArray&, int, int) override { zieht = true; repaint(); }
    void fileDragExit(const juce::StringArray&) override { zieht = false; repaint(); }
    void filesDropped(const juce::StringArray&, int, int) override;
    juce::String hinweis;
private:
    void malZeit(juce::Graphics&); void malMaterial(juce::Graphics&); void malObjekt(juce::Graphics&); void malRaum(juce::Graphics&); void malStimme(juce::Graphics&); void malSaite(juce::Graphics&); void malGitarre(juce::Graphics&); juce::Point<float> steg() const { return {(float) getWidth() * .615f, (float) getHeight() * .5f}; } void griff(juce::Graphics&);
    void wirke(const juce::MouseEvent&); std::pair<const char*, const char*> achsen() const; void zeile(const scope::Bild&);
    float wertVon(const char* id) const;
    ScopeProcessor& p; Stil& stil; int engine = 0; scope::Bild b; juce::Image zeit, karte; int zeitPos = 0; float stille = 1, dreh = 0, uhr = 0; bool zieht = false, malt = false; juce::Point<float> maus{-1, -1}; float blitz[scope::kSaiten]{}; float glatt[scope::kModen]{};
    std::vector<float> sinTab;
};

// Ein Feld fuer alle sechs LFOs. In die Kurve kann man zeichnen.
struct LfoFeld : juce::Component {
    LfoFeld(ScopeProcessor&, Stil&); ~LfoFeld() override { leeren(); }
    void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override; void mouseUp(const juce::MouseEvent&) override { zeichnet = false; }
    void waehle(int); void benenne(int engine); void takt(); void leeren();
    std::function<void(const juce::String&)> hilfe; int nr = -1;
    ScopeProcessor& p; Stil& stil; int engine = 0; bool zeichnet = false; int letzter = -1; juce::OwnedArray<Knopf> kn; juce::OwnedArray<Auswahl> au; juce::TextButton neu{"Bei Note"}; std::unique_ptr<juce::ButtonParameterAttachment> neuB;
    juce::Rectangle<int> tab(int i) const { return {48 + i * 32, 5, 28, 20}; } juce::Rectangle<float> bild() const { return {10, 31, 122, 66}; } void zeichne(const juce::MouseEvent&);
};

struct ScopeEditor : juce::AudioProcessorEditor, private juce::Timer {
    explicit ScopeEditor(ScopeProcessor&); ~ScopeEditor() override;
    void paint(juce::Graphics&) override; void resized() override;
    void aktualisiere(float dt);          // auch fuer Bildschirmfotos im Test
    void hilf(const juce::String& s) { hilfeText = s; aktualisiere(0); }
private:
    struct Flaeche : juce::Component { ScopeEditor& e; explicit Flaeche(ScopeEditor& x) : e(x) {} void paint(juce::Graphics& g) override { e.male(g); } };
    struct Tab : juce::Component { Tab(ScopeEditor& x, int n) : e(x), nr(n) {} void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override; void mouseEnter(const juce::MouseEvent&) override { repaint(); } void mouseExit(const juce::MouseEvent&) override { repaint(); } ScopeEditor& e; int nr; };
    // Einfache Ansicht: Klaenge nach Art sortiert, ein Klick laedt
    struct PresetFeld : juce::Component { explicit PresetFeld(ScopeEditor& x) : e(x) {} void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override; void mouseMove(const juce::MouseEvent&) override; void mouseExit(const juce::MouseEvent&) override { unter = {-1, -1}; repaint(); }
        juce::Rectangle<int> artFeld(int) const, klangFeld(int) const; std::vector<int> liste() const; void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void mouseDrag(const juce::MouseEvent&) override; int hoechstens() const; void rolle(float); float weg = 0; bool amBalken = false; ScopeEditor& e; int art = 0, bekannt = -1; juce::Point<int> unter{-1, -1}; };
    void timerCallback() override { aktualisiere(1.f / 40.f); }
    void male(juce::Graphics&); void setzeEngine(int); void presetMenue(); void speichern(); void ordne(); void ansicht(); void modMenue(const juce::String&); void modAnzeige();
    ScopeProcessor& p; Stil stil; Flaeche f{*this}; int engine = -1; juce::String hilfeText, letzteMeldung; float meldungRest = 0;
    juce::OwnedArray<Tab> tabs; juce::OwnedArray<Knopf> gross, klein, makro; PresetFeld presetFeld{*this}; LfoFeld lfo; juce::TextButton einfach{"Einfach"}, profi{"Profi"}; juce::OwnedArray<Auswahl> wahl; Buehne buehne;
    juce::TextButton zurueck{"<"}, vor{">"}, preset, sichern{"Speichern"}, frost{"Einfrieren"}, altern{"Altern"}, neu{"Neues Material"}, sample{"Sample laden"}; std::unique_ptr<juce::ButtonParameterAttachment> frostB;
    juce::MidiKeyboardComponent tasten; std::unique_ptr<juce::FileChooser> wahlDatei; float pl = 0, pr = 0;
    struct Gruppe { juce::String name; juce::Rectangle<int> r; }; std::vector<Gruppe> gruppen;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ScopeEditor)
};
