#pragma once
#include <string>
#include <vector>

namespace hhm
{
// Un golpe de hi-hat dentro de un compás. Las posiciones se miden en pasos de 1/16 (16 por compás).
struct Event
{
    float pos = 0.f;   // posición dentro del compás, en pasos de 1/16
    float v = 1.f;     // velocity 0..1
    float sp = 1.f;    // separación hasta el siguiente golpe, en pasos
    int rj = -1;       // índice dentro de un roll (-1 si no es de un roll)
    int rn = 0;        // cantidad de golpes del roll
    bool open = false; // hat abierto
    int i = 0;         // índice del golpe en el compás
};

struct Pattern
{
    std::string name;
    int bars = 1;
    int tempo = 140;
    std::vector<std::vector<Event>> loop; // un vector de golpes por compás
};

// library()[carpeta][patrón]. Carpetas: 0 = Trap, 1 = Drill, 2 = Rap.
const std::vector<std::vector<Pattern>>& library();
const char* folderName (int folder);
const std::vector<std::string>& movementNames();

// Paneo (-1..1) del movimiento elegido para un golpe, en el compás absoluto "bar".
float movementPan (int movement, const Event& e, int bar);
}
