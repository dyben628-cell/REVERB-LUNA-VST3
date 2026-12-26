#pragma once
#include <vector>

namespace luna
{
constexpr int kNumModes = 10;
constexpr int kLines = 8;
constexpr int kTaps = 8;
constexpr int kDiffusers = 4;

struct ModeSpec
{
    const char* name;
    float lineMs[kLines];      // retardos de la FDN (tamaño 50 %)
    float erMs[kTaps];         // primeras reflexiones
    float erGain;              // peso de las primeras reflexiones
    float lateGain;            // peso de la cola
    float diffMs[kDiffusers];  // difusores de entrada
    float dampHz;              // cruce de amortiguación
    float modRateHz;
    float modMs;
    float lateDelayMs;         // separación entre reflexiones y cola
    int dispersionStages;      // > 0 solo en SPRING
};

const ModeSpec& getMode (int index);

/** Línea de retardo circular. Solo reserva memoria en prepare(). */
class DelayLine
{
public:
    void prepare (int maxSamples);
    void clear();
    void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
    float read (int d) const { return buf[(size_t) ((w - d) & mask)]; }   // d >= 1
    float readFrac (float d) const;                                       // cúbica, d >= 2
private:
    std::vector<float> buf;
    int mask = 0, w = 0;
};

class Allpass
{
public:
    void prepare (int maxSamples) { line.prepare (maxSamples); }
    void clear() { line.clear(); }
    float process (float x, int delay, float g)
    {
        const float d = line.read (delay);
        const float v = x + g * d;
        line.push (v);
        return d - g * v;
    }
private:
    DelayLine line;
};
}
