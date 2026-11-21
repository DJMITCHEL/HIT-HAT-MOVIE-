#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

juce::AudioProcessorValueTreeState::ParameterLayout HitHatProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "tone", 1 }, "Tono",
                                                        NormalisableRange<float> (-12.f, 12.f, 0.1f), 0.f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "fall", 1 }, "Caída en rolls",
                                                        NormalisableRange<float> (-12.f, 12.f, 0.1f), -4.f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "pan", 1 }, "Paneo",
                                                        NormalisableRange<float> (0.f, 1.5f, 0.01f), 1.f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "vol", 1 }, "Volumen",
                                                        NormalisableRange<float> (0.f, 1.5f, 0.01f), 0.8f));

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "folder", 1 }, "Carpeta",
                                                         StringArray { "Trap", "Drill", "Rap" }, 0));
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "pattern", 1 }, "Patrón", 0, 9, 0));

    StringArray moves;
    for (const auto& s : hhm::movementNames())
        moves.add (String::fromUTF8 (s.c_str()));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "move", 1 }, "Movimiento", moves, 1));

    return { p.begin(), p.end() };
}

HitHatProcessor::HitHatProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

void HitHatProcessor::prepareToPlay (double, int)
{
    for (auto& v : voices)
        v.active = false;
}

bool HitHatProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

float HitHatProcessor::getParam (const char* id) const
{
    return apvts.getRawParameterValue (id)->load();
}

int HitHatProcessor::getFolder() const
{
    return juce::jlimit (0, 2, (int) std::lround (getParam ("folder")));
}

int HitHatProcessor::getPattern() const
{
    const auto& lib = hhm::library()[(size_t) getFolder()];
    return juce::jlimit (0, (int) lib.size() - 1, (int) std::lround (getParam ("pattern")));
}

void HitHatProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    const int n = buffer.getNumSamples();
    const double sr = getSampleRate();
    if (n <= 0 || sr <= 0.0 || buffer.getNumChannels() < 1)
        return;

    // Muestra cargada (si el candado está ocupado, se sigue con la anterior)
    {
        const juce::SpinLock::ScopedTryLockType l (lock);
        if (l.isLocked() && sample != active && sample != nullptr)
        {
            active = sample;
            for (auto& v : voices)
                v.active = false;
        }
    }

    // Posición y tempo del host
    double ppq = 0.0, bpm = 120.0;
    bool isPlaying = false, havePpq = false;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            isPlaying = pos->getIsPlaying();
            if (auto b = pos->getBpm())
                bpm = *b;
            if (auto p = pos->getPpqPosition())
            {
                ppq = *p;
                havePpq = true;
            }
        }
    }
    hostPlaying.store (isPlaying && havePpq);
    if (havePpq)
        stepPos.store (ppq * 4.0);

    struct Trig { int off; float gl, gr; double rate; };
    std::array<Trig, 128> trigs;
    int nt = 0;

    if (isPlaying && havePpq && active != nullptr && ! active->mono.empty() && bpm > 1.0)
    {
        const float tone = getParam ("tone"), fall = getParam ("fall");
        const float panAmt = getParam ("pan"), vol = getParam ("vol");
        const int mv = juce::jlimit (0, 9, (int) std::lround (getParam ("move")));
        const auto& pat = hhm::library()[(size_t) getFolder()][(size_t) getPattern()];

        const double stepsPerSample = bpm / 60.0 * 4.0 / sr;
        const double s0 = ppq * 4.0;
        const double s1 = s0 + (double) n * stepsPerSample;
        const double srRatio = active->sr / sr;

        for (int b = (int) std::floor (s0 / 16.0); b <= (int) std::floor (s1 / 16.0); ++b)
        {
            const int pb = ((b % pat.bars) + pat.bars) % pat.bars;
            for (const auto& e : pat.loop[(size_t) pb])
            {
                const double a = (double) b * 16.0 + (double) e.pos;
                if (a < s0 || a >= s1 || nt >= (int) trigs.size())
                    continue;

                const float p = juce::jlimit (-1.f, 1.f, hhm::movementPan (mv, e, b) * panAmt);
                const float th = (p + 1.f) * juce::MathConstants<float>::pi * 0.25f;
                const float g = e.v * vol * 1.4142f;
                const float semis = tone + ((e.rj >= 0 && e.rn > 1) ? fall * (float) e.rj / (float) (e.rn - 1) : 0.f);

                Trig t;
                t.off = juce::jlimit (0, n - 1, (int) ((a - s0) / stepsPerSample));
                t.gl = std::cos (th) * g;
                t.gr = std::sin (th) * g;
                t.rate = std::pow (2.0, (double) semis / 12.0) * srRatio;

                int k = nt++;
                while (k > 0 && trigs[(size_t) k - 1].off > t.off)
                {
                    trigs[(size_t) k] = trigs[(size_t) k - 1];
                    --k;
                }
                trigs[(size_t) k] = t;
            }
        }
    }

    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    const float* d = active != nullptr ? active->mono.data() : nullptr;
    const int len = active != nullptr ? (int) active->mono.size() : 0;

    int ti = 0;
    for (int i = 0; i < n; ++i)
    {
        while (ti < nt && trigs[(size_t) ti].off <= i)
        {
            auto& v = voices[(size_t) nextVoice];
            nextVoice = (nextVoice + 1) % (int) voices.size();
            v.active = true;
            v.pos = 0.0;
            v.rate = trigs[(size_t) ti].rate;
            v.gl = trigs[(size_t) ti].gl;
            v.gr = trigs[(size_t) ti].gr;
            ++ti;
        }

        float l = 0.f, r = 0.f;
        if (d != nullptr)
        {
            for (auto& v : voices)
            {
                if (! v.active)
                    continue;
                const int idx = (int) v.pos;
                if (idx + 1 >= len)
                {
                    v.active = false;
                    continue;
                }
                const float fr = (float) (v.pos - (double) idx);
                const float s = d[idx] + (d[idx + 1] - d[idx]) * fr;
                l += s * v.gl;
                r += s * v.gr;
                v.pos += v.rate;
            }
        }
        L[i] = l;
        if (R != nullptr)
            R[i] = r;
    }
}

bool HitHatProcessor::loadSample (const juce::File& file)
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (file));
    if (rd == nullptr || rd->lengthInSamples <= 0 || rd->numChannels < 1)
        return false;
    if ((double) rd->lengthInSamples > rd->sampleRate * 10.0)
        return false; // un hi-hat no debería durar más de 10 s

    const int len = (int) rd->lengthInSamples;
    const int chans = (int) rd->numChannels;
    juce::AudioBuffer<float> tmp (chans, len);
    rd->read (&tmp, 0, len, 0, true, chans > 1);

    auto sd = std::make_shared<SampleData>();
    sd->sr = rd->sampleRate;
    sd->name = file.getFileName();
    sd->mono.assign ((size_t) len, 0.f);
    for (int c = 0; c < juce::jmin (chans, tmp.getNumChannels()); ++c)
    {
        const float* src = tmp.getReadPointer (c);
        for (int i = 0; i < len; ++i)
            sd->mono[(size_t) i] += src[i] / (float) chans;
    }

    {
        const juce::SpinLock::ScopedLockType l (lock);
        sample = sd;
    }
    samplePath = file.getFullPathName();
    return true;
}

juce::String HitHatProcessor::getSampleName() const
{
    const juce::SpinLock::ScopedLockType l (lock);
    return sample != nullptr ? sample->name : juce::String();
}

std::vector<float> HitHatProcessor::getPeaks (int bins) const
{
    std::shared_ptr<const SampleData> s;
    {
        const juce::SpinLock::ScopedLockType l (lock);
        s = sample;
    }
    std::vector<float> out;
    if (s == nullptr || s->mono.empty() || bins <= 0)
        return out;

    out.assign ((size_t) bins, 0.f);
    const size_t n = s->mono.size();
    for (size_t i = 0; i < n; ++i)
    {
        const size_t bi = std::min ((size_t) bins - 1, i * (size_t) bins / n);
        out[bi] = std::max (out[bi], std::abs (s->mono[i]));
    }
    const float mx = *std::max_element (out.begin(), out.end());
    if (mx > 0.f)
        for (auto& v : out)
            v /= mx;
    return out;
}

bool HitHatProcessor::exportMidi (const juce::File& dest) const
{
    const auto& pat = hhm::library()[(size_t) getFolder()][(size_t) getPattern()];

    struct N { int tick, vel, dur; };
    std::vector<N> notes;
    for (int b = 0; b < pat.bars; ++b)
        for (const auto& e : pat.loop[(size_t) b])
        {
            N nn;
            nn.tick = b * 1920 + (int) std::lround (e.pos * 120.f);
            nn.vel = juce::jlimit (1, 127, (int) std::lround (e.v * 127.f));
            const float durSteps = e.open ? 1.8f : (e.rj >= 0 ? e.sp * 0.8f : 0.45f);
            nn.dur = std::max (10, (int) std::lround (durSteps * 120.f));
            notes.push_back (nn);
        }
    std::sort (notes.begin(), notes.end(), [] (const N& a, const N& b) { return a.tick < b.tick; });

    const int end = pat.bars * 1920;
    for (size_t i = 0; i < notes.size(); ++i)
    {
        const int lim = i + 1 < notes.size() ? notes[i + 1].tick - notes[i].tick - 1 : end - notes[i].tick;
        notes[i].dur = std::max (5, std::min (notes[i].dur, lim));
    }

    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::tempoMetaEvent (60000000 / pat.tempo), 0.0);
    seq.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0.0);
    for (const auto& nn : notes)
    {
        seq.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) nn.vel), (double) nn.tick);
        seq.addEvent (juce::MidiMessage::noteOff (1, 60, (juce::uint8) 0), (double) (nn.tick + nn.dur));
    }
    seq.updateMatchedPairs();

    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (480);
    mf.addTrack (seq);

    dest.deleteFile();
    juce::FileOutputStream os (dest);
    if (! os.openedOk())
        return false;
    return mf.writeTo (os);
}

void HitHatProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("samplePath", samplePath, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void HitHatProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto vt = juce::ValueTree::fromXml (*xml);
        if (vt.isValid())
        {
            apvts.replaceState (vt);
            const auto path = vt.getProperty ("samplePath").toString();
            if (path.isNotEmpty())
            {
                juce::File f (path);
                if (f.existsAsFile())
                    loadSample (f);
            }
        }
    }
}

juce::AudioProcessorEditor* HitHatProcessor::createEditor()
{
    return new HitHatEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HitHatProcessor();
}
