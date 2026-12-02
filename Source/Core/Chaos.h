#pragma once

namespace contort
{

/**
    A small library of chaotic systems used as modulation sources.

    Continuous flows are integrated with RK4 at control rate; discrete maps are
    interpolated so they can be sampled at audio block rate without stepping.
    Every output is normalised to roughly -1..1 and guarded against divergence.
*/
class ChaosEngine
{
public:
    ChaosEngine() = default;

    void prepare (double sampleRate);
    void reset (int seed = 1);

    void setSystem (int newSystem);
    void setRate (float hz);

    /** Advance by a wall-clock interval (the control tick). */
    void advance (float dtSeconds);

    float x() const noexcept { return outX; }
    float y() const noexcept { return outY; }
    float z() const noexcept { return outZ; }
    int   getSystem() const noexcept { return system; }

    /** For the attractor display: recent normalised positions. */
    float plotX() const noexcept { return outX; }
    float plotY() const noexcept { return outY; }

private:
    void integrateFlow (float dt, float maxStep);
    void integrateMap();
    void refreshOutputs();
    void applyDerivative (const float* s, float* d) const;

    double sampleRate = 48000.0;
    int    system = 0;
    float  rate = 0.4f;

    // Continuous state
    float sx = 0.10f, sy = 0.0f, sz = 0.0f;
    float simTime = 0.0f;

    // Discrete map state and interpolation
    float mapPrevX = 0.30f, mapPrevY = 0.20f;
    float mapCurX  = 0.30f, mapCurY  = 0.20f;
    float mapPhase = 0.0f;
    bool  mapSeeded = false;

    float outX = 0.0f, outY = 0.0f, outZ = 0.0f;
};

} // namespace contort
