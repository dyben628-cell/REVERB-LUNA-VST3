#include "../Source/ReverbEngine.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <random>
#include <vector>
using namespace luna;

static bool counting = false; static int allocations = 0;
void* operator new (std::size_t n) { if (counting) ++allocations; if (void* p = std::malloc (n)) return p; throw std::bad_alloc(); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }

static int fails = 0;
static void check (bool ok, const char* what) { if (! ok) { ++fails; std::printf ("FALLO: %s\n", what); } }

struct St { std::vector<float> l, r; };

static St impulse (ReverbEngine& e, double sr, float seconds)
{
    St s; s.l.assign ((size_t) (sr * seconds), 0); s.r = s.l; s.l[0] = s.r[0] = 1;
    counting = true;
    for (size_t i = 0; i < s.l.size(); i += 256)
        e.process (&s.l[i], &s.r[i], (int) std::min<size_t> (256, s.l.size() - i));
    counting = false;
    return s;
}

static double rt60 (const std::vector<float>& x, double sr)   // Schroeder, T20
{
    std::vector<double> c (x.size()); double a = 0;
    for (size_t i = x.size(); i-- > 0;) { a += (double) x[i] * x[i]; c[i] = a; }
    double t5 = -1, t25 = -1;
    for (size_t i = 0; i < x.size(); ++i)
    {
        const double db = 10 * std::log10 (c[i] / a + 1e-30);
        if (t5 < 0 && db <= -5) t5 = i / sr;
        if (db <= -25) { t25 = i / sr; break; }
    }
    return 3 * (t25 - t5);
}

int main()
{
    const double rates[] = { 44100, 48000, 88200, 96000 };
    std::printf ("Modo          RT60 medido (pedido 2.0 s)\n");
    std::vector<St> irs;
    for (int m = 0; m < kNumModes; ++m)
    {
        ReverbEngine e; Params p; p.mode = m; p.mix = 1; p.decay = 2; p.damping = 0; p.early = 0;
        p.modulation = 0; p.preDelayMs = 0; p.lowCut = 20; p.highCut = 20000; p.inLowCut = 20; p.inHighCut = 20000;
        e.setParams (p); e.prepare (48000);
        auto s = impulse (e, 48000, 4);
        const double t = rt60 (s.l, 48000);
        std::printf ("%-12s  %.2f s\n", getMode (m).name, t);
        check (t > 1.5 && t < 2.6, "RT60 fuera de margen");
        irs.push_back (s);
    }
    double maxCorr = 0;
    for (int a = 0; a < kNumModes; ++a)
        for (int b = a + 1; b < kNumModes; ++b)
        {
            double ab = 0, aa = 0, bb = 0;
            for (size_t i = 0; i < irs[a].l.size(); ++i)
            { ab += irs[a].l[i] * irs[b].l[i]; aa += irs[a].l[i] * irs[a].l[i]; bb += irs[b].l[i] * irs[b].l[i]; }
            maxCorr = std::max (maxCorr, std::fabs (ab) / std::sqrt (aa * bb));
        }
    std::printf ("Correlacion maxima entre modos: %.2f\n", maxCorr);
    check (maxCorr < 0.6, "modos demasiado parecidos");

    // Estrés: extremos, todos los modos y frecuencias, bloques irregulares
    std::mt19937 rng (7); std::uniform_real_distribution<float> u (-1, 1);
    for (double sr : rates)
        for (int m = 0; m < kNumModes; ++m)
        {
            ReverbEngine e; Params p; p.mode = m; p.mix = 1; p.decay = 20; p.size = 1; p.diffusion = 1;
            p.modulation = 1; p.damping = 0; p.levelDb = 12; p.width = 2; e.setParams (p); e.prepare (sr);
            std::vector<float> l (1111), r (1111); bool ok = true;
            for (int b = 0; b < (int) (sr * 3) / 1111; ++b)
            {
                for (size_t i = 0; i < l.size(); ++i) { l[i] = u (rng); r[i] = u (rng); }
                counting = true; e.process (l.data(), r.data(), 1 + (int) (rng() % 1111)); counting = false;
                for (size_t i = 0; i < l.size(); ++i) ok = ok && std::isfinite (l[i]) && std::fabs (l[i]) <= 1.0f;
            }
            check (ok, "inestable o satura con protección");
        }

    { // Freeze mantiene la cola
        ReverbEngine e; Params p; p.mix = 1; p.decay = 1; e.setParams (p); e.prepare (48000);
        impulse (e, 48000, 0.5f); p.freeze = true; e.setParams (p);
        auto rms = [&] { std::vector<float> l (48000, 0), r (l); e.process (l.data(), r.data(), 48000);
                         double s = 0; for (float v : l) s += v * v; return std::sqrt (s / 48000); };
        rms(); const double a = rms(); for (int i = 0; i < 20; ++i) rms(); const double b = rms();
        std::printf ("Freeze: cambio de nivel tras 21 s = %.2f dB\n", 20 * std::log10 (b / a));
        check (a > 1e-5 && std::fabs (20 * std::log10 (b / a)) < 1.5, "freeze");
    }
    { // Bypass idéntico a la entrada
        ReverbEngine e; Params p; p.bypass = true; e.setParams (p); e.prepare (44100);
        std::vector<float> l (4096), r (4096); for (auto& v : l) v = u (rng); r = l; auto ref = l;
        e.process (l.data(), r.data(), 4096); check (l == ref && r == ref, "bypass no transparente");
    }
    { // Sin clics al cambiar modo y controles con una senoidal
        ReverbEngine e; Params p; p.mix = 0.5f; e.setParams (p); e.prepare (48000);
        float prev = 0, maxStep = 0; double ph = 0;
        for (int b = 0; b < 600; ++b)
        {
            if (b > 100 && b % 40 == 0)
            { p.mode = (int) (rng() % 10); p.mix = (u (rng) + 1) / 2; p.size = (u (rng) + 1) / 2;
              p.preDelayMs = (u (rng) + 1) * 100; p.bypass = rng() % 4 == 0; e.setParams (p); }
            float l[256], r[256];
            for (int i = 0; i < 256; ++i) { l[i] = r[i] = 0.2f * (float) std::sin (ph); ph += 2 * 3.14159265 * 220 / 48000; }
            e.process (l, r, 256);
            for (float v : l) { maxStep = std::max (maxStep, std::fabs (v - prev)); prev = v; }
        }
        std::printf ("Salto maximo entre muestras al automatizar: %.4f\n", maxStep);
        check (maxStep < 0.08f, "posible clic");
    }
    { // Mono y entrada no finita
        ReverbEngine e; e.prepare (48000); std::vector<float> l (4800, 0.1f); l[10] = NAN; l[11] = INFINITY;
        e.process (l.data(), nullptr, 4800); bool ok = true; for (float v : l) ok = ok && std::isfinite (v);
        check (ok, "mono / NaN");
    }
    std::printf ("Reservas de memoria en process(): %d\n", allocations);
    check (allocations == 0, "reserva en el hilo de audio");
    std::printf (fails ? "%d FALLOS\n" : "TODAS LAS PRUEBAS OK\n", fails);
    return fails != 0;
}
