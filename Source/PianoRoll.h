#pragma once
namespace ui
{
    const juce::Colour ink (0xff070811), panel (0xff0e1022), raised (0xff171a35), line (0xff262a52),
                       violet (0xff8b6cff), cyan (0xff35d6ff), text (0xffe6e8ff), dim (0xff848ab8);
    inline juce::String T (const char* s) { return juce::String::fromUTF8 (s); }
}
class PianoRoll : public juce::Component
{
public:
    explicit PianoRoll (Project& p) : project (p) {}
    int layer = 0;
    void paint (juce::Graphics& g) override
    {
        using namespace ui;
        g.fillAll (ink);
        const int w = getWidth(), gridBottom = getHeight() - velH;
        { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (keyW, rulerH, w - keyW, gridBottom - rulerH);
          for (int p = topPitch; p >= 0 && yOf (p) < gridBottom; --p)
          { g.setColour (isBlack (p) ? ink : panel); g.fillRect (keyW, yOf (p), w, rowH);
            g.setColour (line.withAlpha (p % 12 == 0 ? 1.0f : 0.35f)); g.fillRect (keyW, yOf (p) + rowH - 1, w, 1); } }
        for (int i = 0; i <= bars * 16; ++i)
        { const float x = xOf (i * 0.25); if (x < keyW || x > w) continue;
          g.setColour (i % 16 == 0 ? violet.withAlpha (0.65f) : line.withAlpha (i % 4 == 0 ? 1.0f : 0.4f));
          g.fillRect (x, (float) rulerH, 1.0f, (float) getHeight());
          if (i % 16 == 0) { g.setColour (dim); g.drawText (juce::String (i / 16 + 1), (int) x + 5, 0, 30, rulerH, juce::Justification::centredLeft); } }
        { const juce::ScopedLock l (project.lock); for (auto& n : project.notes)
          { if (n.layer != layer) continue; auto r = rect (n);
            { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (keyW, rulerH, w - keyW, gridBottom - rulerH);
              g.setColour (violet.withAlpha (0.22f)); g.fillRoundedRectangle (r.expanded (3), 5);
              g.setGradientFill ({ cyan, r.getX(), 0, violet, r.getRight() + 30, 0, false });
              g.setOpacity (0.45f + 0.55f * n.velocity); g.fillRoundedRectangle (r.reduced (0.5f), 3); }
            if (r.getX() >= keyW && r.getX() < w) { g.setColour (cyan); g.fillRect (r.getX(), getHeight() - n.velocity * (velH - 8), 3.0f, n.velocity * (velH - 8)); } } }
        g.setColour (line); g.fillRect (0, gridBottom, w, 1); g.fillRect (0, rulerH - 1, w, 1);
        g.setColour (dim); g.drawText ("Velocity", 0, gridBottom, keyW, velH, juce::Justification::centred);
        juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (0, rulerH, keyW, gridBottom - rulerH);
        for (int p = topPitch; p >= 0 && yOf (p) < gridBottom; --p)
        { g.setColour (isBlack (p) ? raised : text); g.fillRect (0, yOf (p), keyW - 1, rowH - 1);
          if (p % 12 == 0) { g.setColour (ink); g.drawText (name (p), 0, yOf (p), keyW - 6, rowH, juce::Justification::centredRight); } }
    }
    void addNote()
    {
        const juce::ScopedLock l (project.lock);
        const double start = std::floor (scrollBeat * 4.0) / 4.0;
        const int pitch = juce::jlimit (0, 127, topPitch - 5);
        project.notes.push_back ({ layer, pitch, start, 1.0, 0.8f });
        repaint();
    }
    void mouseDown (const juce::MouseEvent& e) override
    { const juce::ScopedLock l (project.lock); velocityDrag = e.y >= getHeight() - velH; drag = find (e.position, velocityDrag);
      if (drag < 0) return; if (e.mods.isPopupMenu()) { project.notes.erase (project.notes.begin() + drag); drag = -1; repaint(); return; }
      original = project.notes[(size_t) drag]; resizing = e.position.x > rect (original).getRight() - 7; }
    void mouseDrag (const juce::MouseEvent& e) override
    { const juce::ScopedLock l (project.lock); if (drag < 0 || drag >= (int) project.notes.size() || e.mods.isPopupMenu()) return;
      auto& n = project.notes[(size_t) drag]; const double delta = snap (e.getDistanceFromDragStartX() / beatW);
      if (velocityDrag) n.velocity = juce::jlimit (0.05f, 1.0f, (getHeight() - e.position.y) / (velH - 8));
      else if (resizing) n.length = juce::jlimit (0.25, bars * 4.0 - n.start, original.length + delta);
      else { n.start = juce::jlimit (0.0, bars * 4.0 - n.length, original.start + delta);
        n.pitch = juce::jlimit (0, 127, original.pitch - juce::roundToInt ((float) e.getDistanceFromDragStartY() / rowH)); } repaint(); }
    void mouseDoubleClick (const juce::MouseEvent& e) override
    { if (e.mods.isPopupMenu() || e.x < keyW || e.y < rulerH || e.y >= getHeight() - velH) return;
      const juce::ScopedLock l (project.lock); if (find (e.position, false) >= 0) return;
      const double start = std::floor (beatAt (e.position.x) * 4.0) / 4.0; if (start < 0 || start > bars * 4 - 1) return;
      project.notes.push_back ({ layer, juce::jlimit (0, 127, topPitch - (e.y - rulerH) / rowH), start, 1.0, 0.8f }); repaint(); }
    void mouseMove (const juce::MouseEvent& e) override
    { const juce::ScopedLock l (project.lock); const int i = find (e.position, false);
      if (i < 0) info = {}; else { auto& n = project.notes[(size_t) i];
        info = name (n.pitch) + ui::T ("   ölçü ") + juce::String ((int) (n.start / 4) + 1) + ", vuruş " +
          juce::String (std::fmod (n.start, 4.0) + 1, 2) + ui::T ("   süre ") + juce::String (n.length, 2) + " vuruş"; }
      if (onHover) onHover (info); }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& d) override
    { const float step = d.deltaY + d.deltaX;
      if (e.mods.isCommandDown()) beatW = juce::jlimit (20.0f, 160.0f, beatW * (step > 0 ? 1.15f : 0.87f));
      else if (e.mods.isShiftDown()) scrollBeat = juce::jlimit (0.0, bars * 4.0 - 4, scrollBeat - step * 8);
      else topPitch = juce::jlimit (24, 127, topPitch + (step > 0 ? 2 : -2)); repaint(); }
    std::function<void (const juce::String&)> onHover;
private:
    static constexpr int keyW = 58, rulerH = 22, rowH = 16, velH = 70, bars = 16;
    Project& project; float beatW = 44; double scrollBeat = 0; int topPitch = 84, drag = -1;
    bool resizing = false, velocityDrag = false; Note original {}; juce::String info;
    static bool isBlack (int p) { return juce::MidiMessage::isMidiNoteBlack (p); }
    static juce::String name (int p) { return juce::MidiMessage::getMidiNoteName (p, true, true, 5); }
    static double snap (double b) { return std::round (b * 4.0) / 4.0; }
    float xOf (double b) const { return keyW + (float) (b - scrollBeat) * beatW; }
    double beatAt (float x) const { return scrollBeat + (x - keyW) / beatW; }
    int yOf (int p) const { return rulerH + (topPitch - p) * rowH; }
    juce::Rectangle<float> rect (const Note& n) const { return { xOf (n.start), (float) yOf (n.pitch) + 1, (float) n.length * beatW, rowH - 2.0f }; }
    int find (juce::Point<float> p, bool velocity) const
    { if (p.x < keyW || p.y < rulerH) return -1; for (int i = (int) project.notes.size(); --i >= 0;)
      { auto& n = project.notes[(size_t) i]; if (n.layer != layer) continue;
        if (velocity ? std::abs (p.x - xOf (n.start)) < 6 : rect (n).contains (p)) return i; } return -1; }
};
