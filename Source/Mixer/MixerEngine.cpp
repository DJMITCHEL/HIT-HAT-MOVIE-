#include "MixerEngine.h"

namespace mhat
{

juce::String MixerChannelParams::toString() const
{
    juce::MemoryOutputStream mos;
    mos.writeFloat(volumeDb);
    mos.writeFloat(pan);
    mos.writeFloat(pitchSemis);
    mos.writeFloat(fineCents);
    mos.writeBool(mute);
    mos.writeBool(solo);
    return mos.toString();
}

MixerChannelParams MixerChannelParams::fromString(const juce::String& s)
{
    MixerChannelParams p;
    juce::MemoryInputStream mis(s.getCharPointer(), s.getNumBytesAsUTF8(), false);
    p.volumeDb = mis.readFloat();
    p.pan = mis.readFloat();
    p.pitchSemis = mis.readFloat();
    p.fineCents = mis.readFloat();
    p.mute = mis.readBool();
    p.solo = mis.readBool();
    return p;
}

} // namespace mhat