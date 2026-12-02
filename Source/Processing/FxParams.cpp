#include "FxParams.h"

namespace mhat
{

// ===== EqParams =====
juce::String EqParams::toString() const
{
    juce::MemoryOutputStream mos;
    mos.writeBool(enabled);
    mos.writeFloat(lowFreq);
    mos.writeFloat(lowGainDb);
    mos.writeFloat(midFreq);
    mos.writeFloat(midGainDb);
    mos.writeFloat(midQ);
    mos.writeFloat(highFreq);
    mos.writeFloat(highGainDb);
    return mos.toString();
}

EqParams EqParams::fromString(const juce::String& s)
{
    EqParams p;
    juce::MemoryInputStream mis(s.getCharPointer(), s.getNumBytesAsUTF8(), false);
    p.enabled = mis.readBool();
    p.lowFreq = mis.readFloat();
    p.lowGainDb = mis.readFloat();
    p.midFreq = mis.readFloat();
    p.midGainDb = mis.readFloat();
    p.midQ = mis.readFloat();
    p.highFreq = mis.readFloat();
    p.highGainDb = mis.readFloat();
    return p;
}

// ===== CompParams =====
juce::String CompParams::toString() const
{
    juce::MemoryOutputStream mos;
    mos.writeBool(enabled);
    mos.writeBool(bypass);
    mos.writeFloat(thresholdDb);
    mos.writeFloat(ratio);
    mos.writeFloat(attackMs);
    mos.writeFloat(releaseMs);
    mos.writeFloat(kneeDb);
    mos.writeFloat(makeupDb);
    return mos.toString();
}

CompParams CompParams::fromString(const juce::String& s)
{
    CompParams p;
    juce::MemoryInputStream mis(s.getCharPointer(), s.getNumBytesAsUTF8(), false);
    p.enabled = mis.readBool();
    p.bypass = mis.readBool();
    p.thresholdDb = mis.readFloat();
    p.ratio = mis.readFloat();
    p.attackMs = mis.readFloat();
    p.releaseMs = mis.readFloat();
    p.kneeDb = mis.readFloat();
    p.makeupDb = mis.readFloat();
    return p;
}

// ===== SatParams =====
juce::String SatParams::toString() const
{
    juce::MemoryOutputStream mos;
    mos.writeBool(enabled);
    mos.writeFloat(driveDb);
    mos.writeFloat(mix);
    return mos.toString();
}

SatParams SatParams::fromString(const juce::String& s)
{
    SatParams p;
    juce::MemoryInputStream mis(s.getCharPointer(), s.getNumBytesAsUTF8(), false);
    p.enabled = mis.readBool();
    p.driveDb = mis.readFloat();
    p.mix = mis.readFloat();
    return p;
}

// ===== TransParams =====
juce::String TransParams::toString() const
{
    juce::MemoryOutputStream mos;
    mos.writeBool(enabled);
    mos.writeFloat(attackPct);
    mos.writeFloat(sustainPct);
    return mos.toString();
}

TransParams TransParams::fromString(const juce::String& s)
{
    TransParams p;
    juce::MemoryInputStream mis(s.getCharPointer(), s.getNumBytesAsUTF8(), false);
    p.enabled = mis.readBool();
    p.attackPct = mis.readFloat();
    p.sustainPct = mis.readFloat();
    return p;
}

// ===== RevParams =====
juce::String RevParams::toString() const
{
    juce::MemoryOutputStream mos;
    mos.writeBool(enabled);
    mos.writeFloat(size);
    mos.writeFloat(damp);
    mos.writeFloat(mix);
    return mos.toString();
}

RevParams RevParams::fromString(const juce::String& s)
{
    RevParams p;
    juce::MemoryInputStream mis(s.getCharPointer(), s.getNumBytesAsUTF8(), false);
    p.enabled = mis.readBool();
    p.size = mis.readFloat();
    p.damp = mis.readFloat();
    p.mix = mis.readFloat();
    return p;
}

// ===== DelayParams =====
juce::String DelayParams::toString() const
{
    juce::MemoryOutputStream mos;
    mos.writeBool(enabled);
    mos.writeBool(sync);
    mos.writeInt(syncNote);
    mos.writeFloat(timeMs);
    mos.writeFloat(feedback);
    mos.writeFloat(mix);
    mos.writeFloat(damp);
    return mos.toString();
}

DelayParams DelayParams::fromString(const juce::String& s)
{
    DelayParams p;
    juce::MemoryInputStream mis(s.getCharPointer(), s.getNumBytesAsUTF8(), false);
    p.enabled = mis.readBool();
    p.sync = mis.readBool();
    p.syncNote = mis.readInt();
    p.timeMs = mis.readFloat();
    p.feedback = mis.readFloat();
    p.mix = mis.readFloat();
    p.damp = mis.readFloat();
    return p;
}

float DelayParams::getTimeMs(float bpm) const
{
    if (!sync) return timeMs;
    static const float mult[6] = {
        1.0f,      // 1/4
        0.5f,      // 1/8
        0.25f,     // 1/16
        0.5f * 2.0f / 3.0f,   // 1/8 triplet
        0.25f * 2.0f / 3.0f,  // 1/16 triplet
        0.5f * 1.5f           // 1/8 dotted
    };
    int idx = std::clamp(syncNote, 0, 5);
    float beatMs = 60000.0f / bpm;
    return beatMs * mult[idx];
}

// ===== FxParams =====
juce::String FxParams::toString() const
{
    juce::MemoryOutputStream mos;
    mos << eq.toString() << "|";
    mos << comp.toString() << "|";
    mos << sat.toString() << "|";
    mos << trans.toString() << "|";
    mos << rev.toString() << "|";
    mos << delay.toString() << "|";
    mos.writeBool(bypassAll);
    return mos.toString();
}

FxParams FxParams::fromString(const juce::String& s)
{
    FxParams p;
    juce::StringArray parts;
    parts.addTokens(s, "|", "");
    if (parts.size() >= 7)
    {
        p.eq = EqParams::fromString(parts[0]);
        p.comp = CompParams::fromString(parts[1]);
        p.sat = SatParams::fromString(parts[2]);
        p.trans = TransParams::fromString(parts[3]);
        p.rev = RevParams::fromString(parts[4]);
        p.delay = DelayParams::fromString(parts[5]);
        juce::MemoryInputStream mis(parts[6].getCharPointer(), parts[6].getNumBytesAsUTF8(), false);
        p.bypassAll = mis.readBool();
    }
    return p;
}

} // namespace mhat