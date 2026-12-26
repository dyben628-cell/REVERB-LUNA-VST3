#include "ReverbAlgorithms.h"
#include <algorithm>

namespace luna
{
static const ModeSpec modes[kNumModes] = {
 // ROOM
 { "Room",       {17.3f,19.9f,23.7f,27.1f,29.9f,33.1f,37.3f,41.9f}, {4.3f,7.9f,11.7f,15.1f,19.3f,23.9f,29.3f,34.7f}, 1.0f, 0.9f,  {1.3f,2.9f,4.1f,6.7f}, 5000, 0.6f, 0.15f, 6, 0 },
 // SMALL ROOM
 { "Small Room", {7.9f,9.7f,11.3f,13.1f,14.9f,16.7f,18.3f,20.9f},   {1.7f,3.1f,4.9f,6.7f,8.3f,10.1f,12.7f,15.3f},    1.3f, 0.7f,  {0.7f,1.1f,1.9f,2.7f}, 6000, 0.4f, 0.08f, 1, 0 },
 // LARGE ROOM
 { "Large Room", {29.3f,33.7f,39.1f,43.3f,47.9f,53.1f,59.3f,64.7f}, {8.9f,14.3f,19.7f,26.9f,33.1f,41.3f,48.7f,57.1f},0.95f,0.95f, {2.3f,4.7f,7.1f,9.7f}, 4800, 0.5f, 0.20f, 12, 0 },
 // HALL
 { "Hall",       {43.7f,49.9f,55.3f,61.7f,68.9f,73.3f,79.9f,89.1f}, {15.1f,22.3f,31.7f,39.9f,47.3f,58.1f,69.7f,81.3f},0.6f,1.05f, {4.3f,6.9f,10.3f,13.7f}, 4200, 0.35f, 0.45f, 22, 0 },
 // LARGE HALL
 { "Large Hall", {61.3f,71.9f,79.3f,88.7f,97.1f,107.9f,116.3f,127.7f},{23.9f,37.1f,49.3f,63.7f,77.9f,91.3f,108.7f,124.1f},0.5f,1.1f,{5.9f,9.1f,13.9f,18.7f},3600,0.28f,0.65f, 38, 0 },
 // PLATE
 { "Plate",      {13.7f,17.9f,22.3f,26.9f,31.3f,36.7f,41.1f,47.3f}, {1.1f,2.3f,3.7f,5.3f,6.9f,8.7f,10.9f,13.3f},    0.35f,1.15f, {1.9f,3.3f,5.1f,7.9f}, 9000, 0.9f, 0.30f, 0, 0 },
 // SPRING
 { "Spring",     {33.1f,37.9f,41.3f,44.7f,66.3f,75.1f,82.9f,88.3f}, {12.0f,24.0f,37.0f,50.0f,66.0f,81.0f,99.0f,121.0f},0.45f,0.95f,{0.9f,1.7f,2.3f,3.1f}, 2800, 1.7f, 0.35f, 4, 80 },
 // CHAMBER
 { "Chamber",    {23.1f,26.9f,31.9f,35.3f,39.7f,45.1f,49.9f,55.7f}, {5.9f,9.7f,13.1f,18.9f,24.7f,30.1f,37.9f,45.3f},  0.8f, 1.0f,  {3.1f,5.3f,8.9f,11.3f}, 3800, 0.5f, 0.25f, 9, 0 },
 // AMBIENCE
 { "Ambience",   {9.1f,12.3f,15.7f,18.1f,21.9f,25.3f,28.7f,31.1f},  {2.9f,6.1f,10.3f,14.9f,21.7f,28.3f,36.1f,44.9f},  1.6f, 0.4f,  {1.1f,2.1f,3.7f,5.9f}, 7000, 0.7f, 0.12f, 0, 0 },
 // CATHEDRAL
 { "Cathedral",  {89.3f,101.9f,113.7f,127.3f,139.9f,151.1f,167.9f,181.3f},{31.0f,53.0f,71.0f,97.0f,119.0f,143.0f,167.0f,193.0f},0.4f,1.15f,{8.3f,12.7f,19.1f,27.3f},3000,0.18f,0.90f, 55, 0 }
};

const ModeSpec& getMode (int i) { return modes[std::clamp (i, 0, kNumModes - 1)]; }

void DelayLine::prepare (int maxSamples)
{
    int n = 1;
    while (n < maxSamples + 4) n <<= 1;
    buf.assign ((size_t) n, 0.0f);
    mask = n - 1;
    w = 0;
}

void DelayLine::clear() { std::fill (buf.begin(), buf.end(), 0.0f); }

float DelayLine::readFrac (float d) const
{
    const int i = (int) d;
    const float f = d - (float) i;
    const float y0 = read (i - 1), y1 = read (i), y2 = read (i + 1), y3 = read (i + 2);
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * f + c2) * f + c1) * f + y1;
}
}
