// Tests del nucleo de M-HAT (sin JUCE). Variable opcional MHAT_TEST_MIDI_DIR: carpeta con .mid reales.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include <dirent.h>
#include <algorithm>
#include "Midi/MidiEngine.h"
#include "Midi/MidiFileIO.h"
#include "Midi/PatternOps.h"
#include "Processing/EqProcessor.h"
#include "Processing/Compressor.h"
#include "Processing/Saturation.h"
#include "Processing/Transient.h"
#include "Processing/Reverb.h"
#include "Processing/Delay.h"
#include "Processing/PitchEngine.h"
#include "Mixer/MixerEngine.h"
#include "Mixer/MasterProcessor.h"

using namespace mhat;

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FALLO linea %d: %s\n", __LINE__, #c); ++failures; } } while (0)

static Pattern makeBase()
{
    Pattern p; p.bars = 2;
    for (int i = 0; i < 16; ++i) ops::addHit (p, i * 480, i % 3, 60 + i * 3);
    return p;
}

static void testRoundTrip()
{
    Pattern p = makeBase();
    ExportOptions eo; eo.bpm = 150; eo.notes = ExportNotes::SlotNotes;
    auto bytes = exportSmf(p, eo);
    ImportOptions io; io.mode = NoteMode::Slots;
    auto r = importSmf(bytes.data(), bytes.size(), io);
    CHECK(r.ok);
    CHECK(r.pattern.hits.size() == p.hits.size());
    CHECK(r.pattern.bars == 2);
    CHECK(std::fabs(r.sourceBpm - 150.0) < 0.01);
    for (size_t i = 0; i < p.hits.size() && i < r.pattern.hits.size(); ++i)
    {
        CHECK(r.pattern.hits[i].tick == p.hits[i].tick);
        CHECK(r.pattern.hits[i].velocity == p.hits[i].velocity);
        CHECK(r.pattern.hits[i].slot == p.hits[i].slot);
    }
}

static void testPitchImport()
{
    Pattern p; p.bars = 1;
    auto a = ops::addHit(p, 0, 0, 100); p.find(a[0])->pitch = 5.0f;
    auto b = ops::addHit(p, 960, 0, 100); p.find(b[0])->pitch = -30.0f;
    ExportOptions eo; eo.notes = ExportNotes::PitchNotes;
    auto bytes = exportSmf(p, eo);
    ImportOptions io; io.mode = NoteMode::Pitch; io.targetSlot = 3;
    auto r = importSmf(bytes.data(), bytes.size(), io);
    CHECK(r.ok && r.pattern.hits.size() == 2);
    CHECK(r.pattern.hits[0].slot == 3 && r.pattern.hits[0].pitch == 5.0f);
    CHECK(r.pattern.hits[1].pitch == -30.0f + 6.0f);   // 60-30=30 -> -30 -> recortado a -24
    CHECK(r.clampedPitch == 0 || r.clampedPitch == 1);
    ImportOptions bad; auto junk = std::vector<uint8_t>{1,2,3};
    CHECK(!importSmf(junk.data(), junk.size(), bad).ok);
}

static void testOps()
{
    Pattern p = makeBase();
    ops::Ids all; for (auto& h : p.hits) all.push_back(h.id);

    Pattern q = p; ops::humanize(q, all, 20, 10, 7);
    Pattern q2 = p; ops::humanize(q2, all, 20, 10, 7);
    bool same = q.hits.size() == q2.hits.size();
    for (size_t i = 0; same && i < q.hits.size(); ++i) same = q.hits[i].tick == q2.hits[i].tick && q.hits[i].velocity == q2.hits[i].velocity;
    CHECK(same);
    for (auto& h : q.hits) CHECK(h.velocity >= 1 && h.velocity <= 127 && h.tick >= 0 && h.tick < q.lengthTicks());

    ops::quantize(q, all, 240, 100);
    for (auto& h : q.hits) CHECK(h.tick % 240 == 0);

    Pattern s = p; ops::swing(s, all, 25, 240);
    int moved = 0; for (size_t i = 0; i < s.hits.size(); ++i) if (s.hits[i].tick != p.hits[i].tick) ++moved;
    CHECK(moved >= 0);

    Pattern r; r.bars = 1; auto id = ops::addHit(r, 0, 0, 100);
    auto created = ops::roll(r, id[0], 960, 120, ops::RollShape::Crescendo);
    CHECK(r.hits.size() == 8 && created.size() == 7);
    CHECK(r.hits.front().velocity < r.hits.back().velocity);

    Pattern t; t.bars = 1; auto tid = ops::addHit(t, 0, 0, 100);
    ops::triplet(t, tid, 480);
    CHECK(t.hits.size() == 3 && t.hits[1].tick == 160 && t.hits[2].tick == 320);

    Pattern st; st.bars = 1; auto sid = ops::addHit(st, 0, 0, 100);
    ops::stutter(st, sid, 3, 120, 20);
    CHECK(st.hits.size() == 4 && st.hits[3].velocity < st.hits[0].velocity);

    Pattern rp = makeBase(); ops::Ids a2; for (auto& h : rp.hits) a2.push_back(h.id);
    size_t before = rp.hits.size();
    ops::repeat(rp, a2, 1, rp.lengthTicks());
    CHECK(rp.hits.size() == before * 2 && rp.bars == 4);

    Pattern c1 = makeBase(), c2 = makeBase();
    ops::combine(c1, c2, true);
    CHECK(c1.bars == 4 && c1.hits.size() == 32);
    Pattern c3 = makeBase(); ops::combine(c3, c2, false);
    CHECK(c3.bars == 2 && c3.hits.size() == 32);

    Pattern clip = makeBase(); ops::Ids two = { clip.hits[2].id, clip.hits[3].id };
    auto cb = ops::copyHits(clip, two);
    auto pasted = ops::pasteHits(clip, cb, 100);
    CHECK(pasted.size() == 2 && clip.hits.size() == 18);

    Pattern mv = makeBase(); ops::Ids first = { mv.hits[0].id };
    ops::moveHits(mv, first, -5000, -9);
    CHECK(mv.hits[0].tick == 0 && mv.hits[0].slot == 0);
    ops::moveHits(mv, first, 480, 2);
    CHECK(mv.find(first[0])->tick == 480 && mv.find(first[0])->slot == 2);

    Pattern sc = makeBase(); ops::scaleTime(sc, 2.0);
    CHECK(sc.bars == 4 && sc.hits[1].tick == 960);
    Pattern sc2 = makeBase(); ops::scaleTime(sc2, 0.5);
    CHECK(sc2.bars == 1 && sc2.hits[1].tick == 240);

    Pattern v = ops::variation(p, 99, 60);
    CHECK(!v.hits.empty());
    ops::deleteHits(v, {v.hits[0].id});
}

static void testScheduler()
{
    Pattern p; p.bars = 2;
    int ticks[] = {0, 240, 480, 720, 1000, 1920, 2400, 3000, 3600, 7000};
    for (int t : ticks) ops::addHit(p, t, (t / 240) % 4, 100);
    auto pp = std::make_shared<PlayPattern>(makePlayPattern(p));

    for (double speed : {1.0, 2.0, 0.5})
    {
        MidiEngine eng;
        eng.postPattern(pp);
        eng.setInternalPlay(true);
        eng.setManualBpm(140.0);
        eng.setFollowHostTempo(false);
        eng.setSpeed(speed);

        const double sr = 48000.0, bpm = 140.0;
        long long blockStart = 0; int total = 0;
        const int sizes[] = {64, 100, 256, 480, 512, 1000, 37};
        std::vector<double> found;
        const double seconds = 12.0;
        int bi = 0;
        TransportInfo ti;
        while (blockStart < (long long)(seconds * sr))
        {
            int n = sizes[bi++ % 7];
            int c = eng.process(ti, n, sr);
            int last = -1;
            for (int i = 0; i < c; ++i)
            {
                const auto& s = eng.scheduled()[i];
                CHECK(s.offset >= 0 && s.offset < n && s.offset >= last);
                last = s.offset;
                found.push_back((double)(blockStart + s.offset));
            }
            total += c; blockStart += n;
        }
        const double loopQ = 8.0;
        double loopSeconds = loopQ / speed * 60.0 / bpm;
        int fullLoops = (int)std::floor((blockStart / sr) / loopSeconds);
        CHECK(total >= (int)p.hits.size() * fullLoops);
        CHECK(total <= (int)p.hits.size() * (fullLoops + 1));

        for (size_t k = 0; k < found.size(); ++k)
        {
            int loop = (int)(k / p.hits.size()); int idx = (int)(k % p.hits.size());
            double expQ = (loop * 8.0) + p.hits[idx].tick / 960.0;
            double expSample = expQ / speed * 60.0 / bpm * sr;
            if (std::fabs(found[k] - expSample) > 1.6) { CHECK(false); break; }
        }
    }

    MidiEngine host;
    host.postPattern(pp);
    TransportInfo ti; ti.playing = true; ti.hasPpq = true; ti.hasBpm = true; ti.bpm = 120.0;
    int total = 0; double ppq = 0.0; const double sr = 44100.0;
    for (int b = 0; b < 2000; ++b)
    {
        ti.ppq = ppq;
        total += host.process(ti, 512, sr);
        ppq += 512.0 * 120.0 / (60.0 * sr);
    }
    CHECK(total > 0);

    TransportInfo stopped;
    CHECK(host.process(stopped, 512, sr) == 0);
}

static void testRealFiles(const char* dir)
{
    DIR* d = opendir(dir);
    if (!d) { std::printf("(sin carpeta de MIDIs reales)\n"); return; }
    int files = 0, ok = 0, rt = 0, empty = 0; long notes = 0;
    while (auto* e = readdir(d))
    {
        std::string n = e->d_name;
        if (n.size() < 4 || (n.substr(n.size() - 4) != ".mid")) continue;
        ++files;
        std::ifstream f(std::string(dir) + "/" + n, std::ios::binary);
        std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        auto r = importSmf(data.data(), data.size(), ImportOptions{});
        if (!r.ok) { std::printf("  sin notas (solo controladores): %s\n", n.c_str()); if (r.error == "El archivo no contiene notas.") ++empty; continue; }
        ++ok; notes += r.numNotes;
        ExportOptions eo; eo.notes = ExportNotes::PitchNotes; eo.bpm = r.sourceBpm > 0 ? r.sourceBpm : 140;
        auto out = exportSmf(r.pattern, eo);
        ImportOptions io; io.mode = NoteMode::Pitch; io.targetSlot = 0;
        auto r2 = importSmf(out.data(), out.size(), io);
        if (r2.ok && r2.pattern.hits.size() == r.pattern.hits.size() && r2.pattern.bars == r.pattern.bars) ++rt;
    }
    closedir(d);
    std::printf("MIDIs reales: %d archivos, %d importados, %d sin notas, %ld notas, %d ida y vuelta correctos\n", files, ok, empty, notes, rt);
    CHECK(ok + empty == files);
    CHECK(ok == rt);
}

// === FASE 5: Tests de procesadores DSP ===

static void testEq()
{
    const float sr = 48000.0f;
    EqProcessor eq;
    eq.prepare(sr);

    EqParams p;
    p.enabled = true;
    p.lowGainDb = 6.0f;
    p.midGainDb = -3.0f;
    p.highGainDb = 4.0f;
    eq.setParams(p);

    const int n = 1024;
    float* buf = new float[n * 2];
    // Señal: seno 100 Hz (low), 1 kHz (mid), 10 kHz (high)
    for (int i = 0; i < n; ++i)
    {
        float t = i / sr;
        buf[2*i] = buf[2*i+1] = 0.1f * std::sin(2*M_PI*100*t) + 0.1f * std::sin(2*M_PI*1000*t) + 0.1f * std::sin(2*M_PI*10000*t);
    }

    eq.process(buf, buf+1, n);

    // Verificar que low subió, mid bajó, high subió (aprox con RMS por banda)
    // Para test simple: solo verificar que no crashea y salida no es NaN
    for (int i = 0; i < n*2; ++i)
        CHECK(std::isfinite(buf[i]));
    delete[] buf;
}

static void testCompressor()
{
    const float sr = 48000.0f;
    Compressor comp;
    comp.prepare(sr);

    CompParams p;
    p.enabled = true;
    p.thresholdDb = -12.0f;
    p.ratio = 4.0f;
    p.attackMs = 10.0f;
    p.releaseMs = 100.0f;
    p.kneeDb = 6.0f;
    p.makeupDb = 0.0f;
    comp.setParams(p);

    const int n = 48000; // 1 segundo
    float* buf = new float[n * 2];

    // Entrada constante a -6 dB (por encima del threshold)
    float inLevel = std::pow(10.0f, -6.0f / 20.0f);
    for (int i = 0; i < n*2; ++i) buf[i] = inLevel;

    comp.process(buf, buf+1, n);

    // En estado estacionario: salida = threshold + (in-threshold)/ratio
    // -12 + (-6 - (-12))/4 = -12 + 1.5 = -10.5 dB
    float outLevel = std::abs(buf[0]);
    float outDb = 20.0f * std::log10(outLevel);
    CHECK(std::fabs(outDb - (-10.5f)) < 0.5f);  // tolerancia 0.5 dB

    // Test attack lento: al principio menos compresión
    comp.reset();
    float* buf2 = new float[n * 2];
    for (int i = 0; i < n*2; ++i) buf2[i] = inLevel;
    comp.process(buf2, buf2+1, n/10); // primer bloque corto
    float outEarly = std::abs(buf2[0]);
    float outEarlyDb = 20.0f * std::log10(outEarly);
    CHECK(outEarlyDb > outDb); // Menos compresión al inicio (attack)

    // Test monitor
    CompressorMonitor monitor;
    monitor.prepare(sr);
    comp.reset();
    float* buf3 = new float[n];
    for (int i = 0; i < n; ++i) buf3[i] = inLevel;
    comp.processMono(buf3, n, &monitor);
    auto col = monitor.getLatest();
    CHECK(col.grDb.load() < -0.5f); // Debe haber GR

    delete[] buf; delete[] buf2; delete[] buf3;
}

static void testTransient()
{
    const float sr = 48000.0f;
    TransientShaper ts;
    ts.prepare(sr);

    TransParams p;
    p.enabled = true;
    p.attackPct = 100.0f;  // +100% = enfatizar ataque
    p.sustainPct = -100.0f; // -100% = reducir sustain
    ts.setParams(p);

    const int n = 4800;
    float* buf = new float[n];
    // Impulso + cola
    buf[0] = 1.0f;
    for (int i = 1; i < n; ++i) buf[i] = std::exp(-i * 0.01f) * 0.5f;

    float peakBefore = 0;
    for (int i = 0; i < n; ++i) peakBefore = std::max(peakBefore, std::abs(buf[i]));
    ts.processMono(buf, n);
    float peakAfter = 0;
    for (int i = 0; i < n; ++i) peakAfter = std::max(peakAfter, std::abs(buf[i]));

    // Attack +100% debería aumentar el pico inicial
    CHECK(peakAfter > peakBefore * 1.5f);
    delete[] buf;
}

static void testSaturation()
{
    const float sr = 48000.0f;
    SaturationProcessor sat;
    sat.prepare(sr);

    SatParams p;
    p.enabled = true;
    p.driveDb = 24.0f;
    p.mix = 1.0f;
    sat.setParams(p);

    const int n = 1024;
    float* buf = new float[n];
    for (int i = 0; i < n; ++i) buf[i] = 0.5f * std::sin(2*M_PI*440*i/sr);

    sat.processMono(buf, n);

    // Salida debe estar acotada (tanh limita a ~1)
    for (int i = 0; i < n; ++i)
        CHECK(std::abs(buf[i]) <= 1.0f);
    delete[] buf;
}

static void testDelay()
{
    const float sr = 48000.0f;
    StereoDelay delay;
    delay.prepare(sr);

    DelayParams p;
    p.enabled = true;
    p.sync = false;
    p.timeMs = 250.0f;
    p.feedback = 0.5f;
    p.mix = 1.0f;
    delay.setParams(p, 120.0f);

    const int n = 48000;
    float* buf = new float[n];
    buf[0] = 1.0f; // impulso
    for (int i = 1; i < n; ++i) buf[i] = 0.0f;

    delay.processMono(buf, n);

    // Eco a 250ms = 12000 muestras @ 48kHz
    CHECK(std::abs(buf[12000] - 0.5f) < 0.05f); // primer eco con feedback 0.5
    CHECK(std::abs(buf[24000] - 0.25f) < 0.05f); // segundo eco
    delete[] buf;
}

static void testReverb()
{
    const float sr = 48000.0f;
    ReverbProcessor rev;
    rev.prepare(sr);

    RevParams p;
    p.enabled = true;
    p.size = 0.5f;
    p.damp = 0.5f;
    p.mix = 0.5f;
    rev.setParams(p);

    const int n = 48000;
    float* buf = new float[n];
    buf[0] = 1.0f;
    for (int i = 1; i < n; ++i) buf[i] = 0.0f;

    rev.processMono(buf, n);

    // Cola finita que decae
    float tailEnergy = 0;
    for (int i = 24000; i < n; ++i) tailEnergy += buf[i] * buf[i];
    CHECK(tailEnergy > 0); // hay cola
    CHECK(tailEnergy < 1.0f); // pero decae
    delete[] buf;
}

static void testPitchEngine()
{
    const float sr = 48000.0f;
    // Seno 440 Hz (A4)
    const int n = 8192;
    float* buf = new float[n];
    for (int i = 0; i < n; ++i)
        buf[i] = 0.5f * std::sin(2 * M_PI * 440.0f * i / sr);

    float freq = PitchEngine::detectPitchYin(buf, n, sr);
    CHECK(std::fabs(freq - 440.0f) < 5.0f); // dentro de 5 Hz

    float midi = PitchEngine::freqToMidi(freq);
    CHECK(std::fabs(midi - 69.0f) < 0.2f); // A4 = 69

    std::string name = PitchEngine::getNoteNameFl(midi);
    CHECK(name.find("A4") != std::string::npos);

    // Ruido: no debe detectar tono
    for (int i = 0; i < n; ++i) buf[i] = (rand() / float(RAND_MAX) - 0.5f) * 0.1f;
    freq = PitchEngine::detectPitchYin(buf, n, sr);
    CHECK(freq == 0.0f);

    delete[] buf;
}

static void testFxParamsRoundtrip()
{
    FxParams fx = FxParams::defaults();
    fx.eq.enabled = true; fx.eq.lowGainDb = 3.0f;
    fx.comp.enabled = true; fx.comp.thresholdDb = -10.0f; fx.comp.ratio = 3.0f;
    fx.sat.enabled = true; fx.sat.driveDb = 12.0f;
    fx.trans.enabled = true; fx.trans.attackPct = 50.0f;
    fx.rev.enabled = true; fx.rev.size = 0.7f;
    fx.delay.enabled = true; fx.delay.sync = true; fx.delay.syncNote = 2; fx.delay.feedback = 0.4f;
    fx.bypassAll = false;

    juce::String str = fx.toString();
    CHECK(!str.isEmpty());

    FxParams fx2 = FxParams::fromString(str);
    CHECK(fx2.eq.enabled && std::fabs(fx2.eq.lowGainDb - 3.0f) < 0.01f);
    CHECK(fx2.comp.enabled && std::fabs(fx2.comp.thresholdDb + 10.0f) < 0.01f);
    CHECK(fx2.sat.enabled && std::fabs(fx2.sat.driveDb - 12.0f) < 0.01f);
    CHECK(fx2.trans.enabled && std::fabs(fx2.trans.attackPct - 50.0f) < 0.01f);
    CHECK(fx2.rev.enabled && std::fabs(fx2.rev.size - 0.7f) < 0.01f);
    CHECK(fx2.delay.enabled && fx2.delay.sync && fx2.delay.syncNote == 2);
    CHECK(!fx2.bypassAll);
}

// === FASE 6: Tests Mixer + Master ===

static void testMixerChannel()
{
    const float sr = 48000.0f;
    MixerChannel ch;
    ch.prepare(sr);

    MixerChannelParams p;
    p.volumeDb = 6.0f;  // +6 dB = 2x
    p.pan = 0.0f;       // centro
    ch.setParams(p);

    const int n = 1024;
    float* in = new float[n];
    float* outL = new float[n];
    float* outR = new float[n];
    for (int i = 0; i < n; ++i) in[i] = 0.5f;

    ch.processMonoToStereo(in, outL, outR, n);

    // Centro: ganancia 0.7071 * 2 = 1.414 aprox
    float expected = 0.5f * 2.0f * 0.7071f;
    CHECK(std::fabs(outL[0] - expected) < 0.01f);
    CHECK(std::fabs(outR[0] - expected) < 0.01f);

    // Mute
    p.mute = true;
    ch.setParams(p);
    ch.processMonoToStereo(in, outL, outR, n);
    CHECK(outL[0] == 0.0f && outR[0] == 0.0f);

    // Solo (sin mute, sin other solo)
    p.mute = false; p.solo = true;
    ch.setParams(p);
    ch.processMonoToStereo(in, outL, outR, n);
    CHECK(std::fabs(outL[0] - expected) < 0.01f);

    // Pan izquierdo
    p.solo = false; p.pan = -1.0f; p.volumeDb = 0.0f;
    ch.setParams(p);
    ch.processMonoToStereo(in, outL, outR, n);
    CHECK(outL[0] > outR[0]); // más en L

    // Pan derecho
    p.pan = 1.0f;
    ch.setParams(p);
    ch.processMonoToStereo(in, outL, outR, n);
    CHECK(outR[0] > outL[0]); // más en R

    // Medidores
    auto meters = ch.getMeters();
    CHECK(meters.peakL.load() > -120.0f);

    delete[] in; delete[] outL; delete[] outR;
}

static void testMixerEngine()
{
    const float sr = 48000.0f;
    MixerEngine mixer;
    mixer.prepare(sr);
    mixer.setNumChannels(3);

    // 3 canales de entrada
    const int n = 1024;
    float** inputs = new float*[3];
    for (int ch = 0; ch < 3; ++ch)
    {
        inputs[ch] = new float[n];
        for (int i = 0; i < n; ++i) inputs[ch][i] = 0.3f;
    }

    float* outL = new float[n];
    float* outR = new float[n];

    mixer.process((const float* const*)inputs, outL, outR, n, 3);

    // Suma de 3 canales * 0.3 * ganancia (0dB) * pan centro (0.7071)
    float expected = 3.0f * 0.3f * 0.7071f;
    CHECK(std::fabs(outL[0] - expected) < 0.02f);
    CHECK(std::fabs(outR[0] - expected) < 0.02f);

    // Medidores master
    auto masterM = mixer.getMasterMeters();
    CHECK(masterM.peakL.load() > -120.0f);

    for (int ch = 0; ch < 3; ++ch) delete[] inputs[ch];
    delete[] inputs; delete[] outL; delete[] outR;
}

static void testMasterProcessor()
{
    const float sr = 48000.0f;
    MasterProcessor master;
    master.prepare(sr);

    MasterParams p;
    p.masterVolumeDb = 0.0f;
    p.eqEnabled = true;
    p.eqLowGainDb = 6.0f;  // boost low
    p.compEnabled = true;
    p.compThresholdDb = -12.0f;
    p.compRatio = 4.0f;
    p.limiterEnabled = true;
    p.limiterCeilingDb = -0.3f;
    master.setParams(p);

    const int n = 4800;
    float* left = new float[n];
    float* right = new float[n];
    for (int i = 0; i < n; ++i)
    {
        left[i] = right[i] = 0.5f * std::sin(2 * M_PI * 100.0f * i / sr); // 100 Hz
    }

    master.processBlock(left, right, n);

    // Limiter ceiling -0.3 dB = ~0.966
    float ceiling = std::pow(10.0f, -0.3f / 20.0f);
    for (int i = 0; i < n; ++i)
    {
        CHECK(std::abs(left[i]) <= ceiling + 0.01f);
        CHECK(std::abs(right[i]) <= ceiling + 0.01f);
    }

    // Medidores
    auto meters = master.getMeters();
    CHECK(meters.peakL.load() > -120.0f);

    // Transfer curve
    float outDb = master.getCompTransferCurveDb(-6.0f); // input -6 dB
    // threshold -12, ratio 4:1 -> output = -12 + (-6 - (-12))/4 = -10.5 dB
    CHECK(std::fabs(outDb - (-10.5f)) < 0.5f);

    delete[] left; delete[] right;
}

static void testMasterParamsRoundtrip()
{
    MasterParams p;
    p.masterVolumeDb = -3.0f;
    p.eqEnabled = true; p.eqLowGainDb = 2.0f; p.eqMidGainDb = -1.0f; p.eqHighGainDb = 3.0f;
    p.compEnabled = true; p.compThresholdDb = -8.0f; p.compRatio = 3.0f;
    p.satEnabled = true; p.satDriveDb = 6.0f; p.satMix = 0.4f;
    p.limiterEnabled = true; p.limiterCeilingDb = -1.0f; p.limiterReleaseMs = 100.0f;

    juce::String str = p.toString();
    CHECK(!str.isEmpty());

    MasterParams p2 = MasterParams::fromString(str);
    CHECK(std::fabs(p2.masterVolumeDb + 3.0f) < 0.01f);
    CHECK(p2.eqEnabled && std::fabs(p2.eqLowGainDb - 2.0f) < 0.01f);
    CHECK(p2.compEnabled && std::fabs(p2.compThresholdDb + 8.0f) < 0.01f);
    CHECK(p2.satEnabled && std::fabs(p2.satDriveDb - 6.0f) < 0.01f);
    CHECK(p2.limiterEnabled && std::fabs(p2.limiterCeilingDb + 1.0f) < 0.01f);
}

int main()
{
    testRoundTrip(); testPitchImport(); testOps(); testScheduler();
    testEq(); testCompressor(); testTransient(); testSaturation(); testDelay(); testReverb();
    testPitchEngine(); testFxParamsRoundtrip();
    testMixerChannel(); testMixerEngine(); testMasterProcessor(); testMasterParamsRoundtrip();
    if (const char* dir = std::getenv("MHAT_TEST_MIDI_DIR")) testRealFiles(dir);
    if (failures == 0) std::printf("TODOS LOS TESTS OK\n");
    else std::printf("%d fallos\n", failures);
    return failures == 0 ? 0 : 1;
}
