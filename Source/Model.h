#pragma once
struct Note { int layer, pitch; double start, length; float velocity; };
struct Project
{
    juce::CriticalSection lock;
    std::vector<Note> notes;
    int tab = 2, leftW = 210, rightW = 250;
    juce::ValueTree save()
    {
        const juce::ScopedLock l (lock);
        juce::ValueTree t ("AIMP", { {"version", 1}, {"tab", tab}, {"left", leftW}, {"right", rightW} });
        for (auto& n : notes)
            t.appendChild ({ "N", { {"c", n.layer}, {"p", n.pitch}, {"s", n.start}, {"l", n.length}, {"v", n.velocity} } }, nullptr);
        return t;
    }
    void load (const juce::ValueTree& t)
    {
        if (! t.hasType ("AIMP")) return;
        const juce::ScopedLock l (lock);
        tab = juce::jlimit (0, 6, (int) t["tab"]);
        leftW = juce::jlimit (170, 320, (int) t["left"]);
        rightW = juce::jlimit (200, 360, (int) t["right"]);
        notes.clear();
        for (auto c : t)
            notes.push_back ({ c["c"], c["p"], c["s"], c["l"], (float) c["v"] });
    }
};
