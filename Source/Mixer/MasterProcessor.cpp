#include "MasterProcessor.h"

namespace mhat
{

juce::String MasterParams::toString() const
{
    juce::MemoryOutputStream mos;
    mos.writeFloat(masterVolumeDb);
    mos.writeBool(eqEnabled);
    mos.writeFloat(eqLowFreq); mos.writeFloat(eqLowGainDb);
    mos.writeFloat(eqMidFreq); mos.writeFloat(eqMidGainDb); mos.writeFloat(eqMidQ);
    mos.writeFloat(eqHighFreq); mos.writeFloat(eqHighGainDb);
    mos.writeBool(compEnabled);
    mos.writeFloat(compThresholdDb); mos.writeFloat(compRatio);
    mos.writeFloat(compAttackMs); mos.writeFloat(compReleaseMs);
    mos.writeFloat(compKneeDb); mos.writeFloat(compMakeupDb);
    mos.writeBool(satEnabled);
    mos.writeFloat(satDriveDb); mos.writeFloat(satMix);
    mos.writeBool(limiterEnabled);
    mos.writeFloat(limiterCeilingDb); mos.writeFloat(limiterReleaseMs);
    return mos.toString();
}

MasterParams MasterParams::fromString(const juce::String& s)
{
    MasterParams p;
    juce::MemoryInputStream mis(s.getCharPointer(), s.getNumBytesAsUTF8(), false);
    p.masterVolumeDb = mis.readFloat();
    p.eqEnabled = mis.readBool();
    p.eqLowFreq = mis.readFloat(); p.eqLowGainDb = mis.readFloat();
    p.eqMidFreq = mis.readFloat(); p.eqMidGainDb = mis.readFloat(); p.eqMidQ = mis.readFloat();
    p.eqHighFreq = mis.readFloat(); p.eqHighGainDb = mis.readFloat();
    p.compEnabled = mis.readBool();
    p.compThresholdDb = mis.readFloat(); p.compRatio = mis.readFloat();
    p.compAttackMs = mis.readFloat(); p.compReleaseMs = mis.readFloat();
    p.compKneeDb = mis.readFloat(); p.compMakeupDb = mis.readFloat();
    p.satEnabled = mis.readBool();
    p.satDriveDb = mis.readFloat(); p.satMix = mis.readFloat();
    p.limiterEnabled = mis.readBool();
    p.limiterCeilingDb = mis.readFloat(); p.limiterReleaseMs = mis.readFloat();
    return p;
}

} // namespace mhat