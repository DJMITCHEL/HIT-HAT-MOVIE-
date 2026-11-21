#include "Patterns.h"
#include <algorithm>
#include <cmath>

namespace hhm
{
namespace
{
constexpr float TAU = 6.2831853f;

double hsh (double k)
{
    const double x = std::sin (k * 127.1) * 43758.5453;
    return x - std::floor (x);
}
float rnd (double k) { return (float) (hsh (k) * 2.0 - 1.0); }
float sg (int i) { return (i % 2 != 0) ? 1.f : -1.f; }
float tri (float x) { x -= std::floor (x); return x < .5f ? x * 4.f - 1.f : 3.f - x * 4.f; }
float saw (float x) { x -= std::floor (x); return x * 2.f - 1.f; }

struct Roll { float at, span; int n; float v0, v1; int bar; }; // bar = -1: todos los compases
struct OpenHat { float pos, v; int bar; };

struct Def
{
    std::string name;
    int bars = 1;
    int tempo = 140;
    std::vector<std::vector<float>> v; // un vector (igual para todos) o uno por compás
    std::vector<float> trip;
    float swing = 0.f, jit = 0.f;
    std::vector<Roll> rolls;
    std::vector<OpenHat> opens;
};

using V = std::vector<float>;

const V A16 { 1, .55f, .85f, .55f, .95f, .55f, .85f, .55f, 1, .55f, .85f, .55f, .95f, .55f, .85f, .6f };
const V H8 { .95f, 0, .7f, 0, .9f, 0, .7f, 0, .95f, 0, .7f, 0, .9f, 0, .7f, 0 };
const V TIGHT { .9f, .45f, .7f, .45f, .85f, .45f, .7f, .45f, .9f, .45f, .7f, .45f, .85f, .45f, .7f, .5f };
const V SYN { 1, 0, 0, .7f, 0, .8f, 0, .6f, 1, 0, .7f, 0, 0, .8f, 0, .6f };
const V GHOST { 1, .4f, .85f, .45f, .95f, .4f, .85f, .45f, 1, .4f, .85f, .45f, .95f, .4f, 0, 0 };
const V BB { .9f, 0, .65f, 0, .85f, 0, .65f, 0, .9f, 0, .65f, 0, .85f, 0, .65f, 0 };

Def mk (const char* name, int bars, int tempo, std::vector<V> v)
{
    Def d;
    d.name = name;
    d.bars = bars;
    d.tempo = tempo;
    d.v = std::move (v);
    return d;
}

Def mkTrip (const char* name, int bars, int tempo, V trip)
{
    Def d;
    d.name = name;
    d.bars = bars;
    d.tempo = tempo;
    d.trip = std::move (trip);
    return d;
}

std::vector<std::vector<Def>> buildDefs()
{
    std::vector<Def> trap, drill, rap;
    const Roll RO8 { 12, 4, 8, .5f, 1.f, 3 };

    { auto d = mk ("Clásico 16avos", 2, 140, { A16 }); trap.push_back (d); }
    { auto d = mk ("Rolls fin de compás", 4, 140, { A16 }); d.rolls = { RO8 }; trap.push_back (d); }
    { auto d = mk ("Corcheas + roll 1/32", 2, 140, { H8 }); d.rolls = { { 6, 1.5f, 3, .6f, .9f, -1 } }; trap.push_back (d); }
    { auto d = mkTrip ("Tresillo trap", 2, 140, { 1.f, .5f, .7f }); trap.push_back (d); }
    { auto d = mk ("Tight y preciso", 2, 140, { TIGHT }); d.rolls = { { 14, 2, 3, .5f, .8f, 1 } }; trap.push_back (d); }
    { auto d = mk ("Agresivo con rolls", 2, 140, { A16 }); d.rolls = { { 6, 2, 4, .6f, 1.f, -1 }, { 14, 2, 6, .5f, 1.f, -1 } }; trap.push_back (d); }
    { auto d = mk ("Fantasma + open hat", 2, 140, { GHOST }); d.opens = { { 14, .7f, -1 } }; trap.push_back (d); }
    { auto d = mk ("Roll que baja", 2, 140, { A16 }); d.rolls = { { 12, 3, 6, 1.f, .4f, 1 } }; trap.push_back (d); }
    { auto d = mk ("Swing humano", 2, 140, { A16 }); d.swing = .18f; d.jit = .15f; trap.push_back (d); }
    { auto d = mk ("Build doble roll", 4, 140, { A16 }); d.rolls = { { 6, 2, 4, .6f, .9f, 1 }, RO8 }; trap.push_back (d); }

    { auto d = mk ("Sincopado tresillo", 2, 142, { SYN }); d.rolls = { { 12, 4, 6, .5f, .9f, 1 } }; drill.push_back (d); }
    { auto d = mk ("Corcheas + roll tresillo", 2, 142, { H8 }); d.rolls = { { 12, 4, 6, .5f, .9f, 1 } }; drill.push_back (d); }
    { auto d = mk ("16avos con huecos", 2, 142, { { 1, .5f, .8f, 0, .9f, .5f, .8f, .5f, 1, .5f, 0, .5f, .9f, .5f, .8f, .6f } }); drill.push_back (d); }
    { auto d = mkTrip ("Deslizante tresillo", 2, 142, { 1.f, .45f, .7f }); drill.push_back (d); }
    { auto d = mk ("Medio tiempo Chicago", 2, 142, { { 1, 0, .6f, 0, .9f, 0, .6f, 0, 1, 0, .6f, 0, .9f, 0, .6f, .5f } }); d.rolls = { { 14, 2, 3, .5f, .8f, 1 } }; drill.push_back (d); }
    { auto d = mk ("Rolls rápidos", 2, 142, { A16 }); d.rolls = { { 6, 2, 6, .5f, .9f, 0 }, { 14, 2, 6, .5f, 1.f, 1 } }; drill.push_back (d); }
    { auto d = mk ("Fantasma drill", 2, 142, { { 1, .35f, .7f, .35f, .9f, .35f, .7f, .35f, 1, .35f, .7f, .35f, .9f, .35f, .7f, .4f } }); d.opens = { { 15, .6f, 1 } }; drill.push_back (d); }
    { auto d = mk ("Mixto Brooklyn", 4, 142, { H8, SYN, H8, A16 }); d.rolls = { { 12, 4, 6, .5f, .9f, 3 } }; drill.push_back (d); }

    { auto d = mk ("Boom bap corcheas", 2, 90, { BB }); d.swing = .1f; rap.push_back (d); }
    { auto d = mk ("Boom bap 16avos swing", 2, 90, { { .9f, .5f, .75f, .5f, .85f, .5f, .75f, .5f, .9f, .5f, .75f, .5f, .85f, .5f, .75f, .55f } }); d.swing = .2f; rap.push_back (d); }
    { auto d = mk ("Clásico con open", 2, 90, { BB }); d.opens = { { 14, .75f, -1 } }; rap.push_back (d); }
    { auto d = mkTrip ("Shuffle tresillo", 2, 90, { 1.f, 0.f, .6f }); rap.push_back (d); }
    { auto d = mk ("Cuartos con pickup", 2, 90, { { .9f, 0, 0, 0, .8f, 0, 0, 0, .9f, 0, 0, 0, .8f, 0, 0, .5f } }); rap.push_back (d); }
    { auto d = mk ("Ghost suave", 2, 90, { { .85f, .3f, .6f, .3f, .8f, .3f, .6f, .3f, .85f, .3f, .6f, .3f, .8f, .3f, .6f, .35f } }); rap.push_back (d); }
    { auto d = mk ("Humano rap", 2, 90, { A16 }); d.jit = .18f; d.swing = .12f; rap.push_back (d); }
    { auto d = mk ("Fill final", 4, 90, { H8 }); d.rolls = { { 12, 4, 4, .5f, .9f, 3 } }; rap.push_back (d); }

    return { trap, drill, rap };
}

std::vector<Event> genBar (const Def& d, int pb)
{
    std::vector<Event> ev;

    if (! d.trip.empty())
    {
        for (int j = 0; j < 12; ++j)
        {
            const float v = d.trip[(size_t) (j % 3)];
            if (v > 0.f)
            {
                Event e;
                e.pos = (float) j * 4.f / 3.f;
                e.v = v;
                e.sp = 4.f / 3.f;
                ev.push_back (e);
            }
        }
    }
    else
    {
        const auto& vl = d.v.size() > 1 ? d.v[(size_t) pb] : d.v[0];
        for (int s = 0; s < 16; ++s)
        {
            const float v = vl[(size_t) s];
            if (v > 0.f)
            {
                Event e;
                e.pos = (float) s + ((d.swing > 0.f && (s % 2) != 0) ? d.swing : 0.f);
                e.v = v;
                e.sp = 1.f;
                ev.push_back (e);
            }
        }
    }

    for (const auto& r : d.rolls)
    {
        if (r.bar >= 0 && r.bar != pb)
            continue;
        ev.erase (std::remove_if (ev.begin(), ev.end(), [&] (const Event& e)
                                  { return e.pos >= r.at - 1e-6f && e.pos < r.at + r.span - 1e-6f; }),
                  ev.end());
        for (int j = 0; j < r.n; ++j)
        {
            Event e;
            e.pos = r.at + (float) j * r.span / (float) r.n;
            e.v = r.n > 1 ? r.v0 + (r.v1 - r.v0) * (float) j / (float) (r.n - 1) : r.v0;
            e.sp = r.span / (float) r.n;
            e.rj = j;
            e.rn = r.n;
            ev.push_back (e);
        }
    }

    for (const auto& o : d.opens)
    {
        if (o.bar >= 0 && o.bar != pb)
            continue;
        ev.erase (std::remove_if (ev.begin(), ev.end(), [&] (const Event& e)
                                  { return std::fabs (e.pos - o.pos) <= 1e-6f; }),
                  ev.end());
        Event e;
        e.pos = o.pos;
        e.v = o.v;
        e.sp = 2.f;
        e.open = true;
        ev.push_back (e);
    }

    std::sort (ev.begin(), ev.end(), [] (const Event& a, const Event& b) { return a.pos < b.pos; });

    for (size_t i = 0; i < ev.size(); ++i)
    {
        ev[i].i = (int) i;
        if (d.jit > 0.f)
            ev[i].v = std::clamp (ev[i].v * (1.f + d.jit * rnd (pb * 77 + (int) i * 3 + 1)), 0.2f, 1.f);
    }
    return ev;
}
} // namespace

const std::vector<std::vector<Pattern>>& library()
{
    static const std::vector<std::vector<Pattern>> lib = []
    {
        std::vector<std::vector<Pattern>> out;
        for (const auto& folder : buildDefs())
        {
            std::vector<Pattern> pats;
            for (const auto& d : folder)
            {
                Pattern p;
                p.name = d.name;
                p.bars = d.bars;
                p.tempo = d.tempo;
                for (int b = 0; b < d.bars; ++b)
                    p.loop.push_back (genBar (d, b));
                pats.push_back (std::move (p));
            }
            out.push_back (std::move (pats));
        }
        return out;
    }();
    return lib;
}

const char* folderName (int folder)
{
    static const char* names[] = { "Trap", "Drill", "Rap" };
    return names[std::clamp (folder, 0, 2)];
}

const std::vector<std::string>& movementNames()
{
    static const std::vector<std::string> n {
        "Centro", "Vaivén suave", "Ping-pong 1/16", "Ping-pong 1/8", "Zigzag",
        "Humano", "Roll que se abre", "Péndulo", "Barrido a la derecha", "Esquinas"
    };
    return n;
}

float movementPan (int m, const Event& e, int bar)
{
    static const float Z[8] = { -1.f, 1.f, 0.f, .6f, -.6f, 1.f, -1.f, 0.f };
    switch (m)
    {
        case 1: return .6f * std::sin (TAU * e.pos / 16.f);
        case 2: return .5f * sg ((int) std::floor (e.pos));
        case 3: return .55f * sg ((int) std::floor (e.pos / 2.f));
        case 4: return .8f * Z[e.i % 8];
        case 5: return .8f * rnd ((double) bar * 50.0 + e.i);
        case 6: return e.rj >= 0 ? .9f * (float) (e.rj + 1) / (float) e.rn * sg (bar) : .15f * std::sin (e.pos);
        case 7: { const int b2 = ((bar % 2) + 2) % 2; return .8f * tri (((float) b2 * 16.f + e.pos) / 32.f); }
        case 8: return .8f * saw (e.pos / 16.f);
        case 9: return std::fmod (e.pos, 4.f) == 0.f ? .95f * sg ((int) std::floor (e.pos / 4.f) + bar) : .1f * sg (e.i);
        default: return 0.f;
    }
}
} // namespace hhm
