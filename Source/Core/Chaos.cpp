#include "Core/Chaos.h"

#include <juce_core/juce_core.h>
#include <cmath>

namespace contort
{

namespace
{
inline float clampf (float x, float lo, float hi) noexcept
{
    return x < lo ? lo : (x > hi ? hi : x);
}

inline bool isMap (int system) noexcept
{
    return system == 4 || system == 5 || system == 6 || system == 7;
}

inline float normalise (float v, float scale) noexcept
{
    return std::tanh (v / scale);
}
} // namespace

//==============================================================================
void ChaosEngine::prepare (double sr)
{
    sampleRate = sr > 0.0 ? sr : 48000.0;
    reset (1);
}

void ChaosEngine::reset (int seed)
{
    const float s = (float) (seed % 97) / 97.0f;

    sx = 0.10f + 0.13f * s;
    sy = 0.02f + 0.07f * s;
    sz = 0.20f + 0.11f * s;
    simTime = 0.0f;

    mapPrevX = 0.30f + 0.21f * s;
    mapPrevY = 0.20f + 0.17f * s;
    mapCurX = mapPrevX;
    mapCurY = mapPrevY;
    mapPhase = 0.0f;
    mapSeeded = false;

    outX = outY = outZ = 0.0f;
}

void ChaosEngine::setSystem (int newSystem)
{
    newSystem = juce::jlimit (0, 7, newSystem);
    if (newSystem == system)
        return;

    system = newSystem;
    reset (1 + newSystem * 13);
}

void ChaosEngine::setRate (float hz)
{
    rate = clampf (hz, 0.02f, 30.0f);
}

//==============================================================================
void ChaosEngine::applyDerivative (const float* s, float* d) const
{
    switch (system)
    {
        case 0: // Lorenz
        {
            constexpr float sigma = 10.0f, rho = 28.0f, beta = 8.0f / 3.0f;
            d[0] = sigma * (s[1] - s[0]);
            d[1] = s[0] * (rho - s[2]) - s[1];
            d[2] = s[0] * s[1] - beta * s[2];
            break;
        }
        case 1: // Rossler
        {
            constexpr float a = 0.2f, b = 0.2f, c = 5.7f;
            d[0] = -s[1] - s[2];
            d[1] = s[0] + a * s[1];
            d[2] = b + s[2] * (s[0] - c);
            break;
        }
        case 2: // Chua
        {
            constexpr float alpha = 15.6f, beta = 28.0f;
            constexpr float m0 = -1.143f, m1 = -0.714f;
            const float fx = m1 * s[0] + 0.5f * (m0 - m1)
                             * (std::abs (s[0] + 1.0f) - std::abs (s[0] - 1.0f));
            d[0] = alpha * (s[1] - s[0] - fx);
            d[1] = s[0] - s[1] + s[2];
            d[2] = -beta * s[1];
            break;
        }
        case 3: // Duffing
        {
            constexpr float delta = 0.16f, alpha = 1.0f, beta = 1.0f;
            constexpr float gamma = 0.36f, omega = 1.18f;
            d[0] = s[1];
            d[1] = -delta * s[1] - alpha * s[0] - beta * s[0] * s[0] * s[0]
                   + gamma * std::cos (omega * s[2]);
            d[2] = 1.0f;
            break;
        }
        default:
            d[0] = d[1] = d[2] = 0.0f;
            break;
    }
}

void ChaosEngine::integrateFlow (float dt, float maxStep)
{
    // Clamp step for stability, then subdivide. Stiff systems (Chua) need a
    // smaller integration step than Lorenz to stay on the attractor.
    const int substeps = juce::jlimit (1, 48, (int) std::ceil (dt / maxStep));
    const float h = dt / (float) substeps;

    float s[3] { sx, sy, sz };
    float k1[3], k2[3], k3[3], k4[3], tmp[3];

    for (int step = 0; step < substeps; ++step)
    {
        applyDerivative (s, k1);
        for (int i = 0; i < 3; ++i) tmp[i] = s[i] + 0.5f * h * k1[i];
        applyDerivative (tmp, k2);
        for (int i = 0; i < 3; ++i) tmp[i] = s[i] + 0.5f * h * k2[i];
        applyDerivative (tmp, k3);
        for (int i = 0; i < 3; ++i) tmp[i] = s[i] + h * k3[i];
        applyDerivative (tmp, k4);

        for (int i = 0; i < 3; ++i)
            s[i] += (h / 6.0f) * (k1[i] + 2.0f * k2[i] + 2.0f * k3[i] + k4[i]);

        // Keep the integrator in a sane basin. These limits are far outside the
        // attractors but stop a bad preset or a denormal from running away.
        s[0] = clampf (s[0], -80.0f, 80.0f);
        s[1] = clampf (s[1], -80.0f, 80.0f);
        s[2] = clampf (s[2], -80.0f, 80.0f);
    }

    if (! std::isfinite (s[0]) || ! std::isfinite (s[1]) || ! std::isfinite (s[2]))
    {
        reset (3);
        return;
    }

    sx = s[0];
    sy = s[1];
    sz = s[2];
}

void ChaosEngine::integrateMap()
{
    switch (system)
    {
        case 4: // Logistic
        {
            const float r = 3.995f;
            mapCurX = r * mapCurX * (1.0f - mapCurX);
            mapCurY = mapCurX;
            break;
        }
        case 5: // Henon
        {
            const float nx = 1.0f - 1.4f * mapCurX * mapCurX + mapCurY;
            const float ny = 0.3f * mapCurX;
            mapCurX = nx;
            mapCurY = ny;
            break;
        }
        case 6: // Ikeda
        {
            const float t = 0.4f - 6.0f / (1.0f + mapCurX * mapCurX + mapCurY * mapCurY);
            const float nx = 1.0f + 0.9f * (mapCurX * std::cos (t) - mapCurY * std::sin (t));
            const float ny = 0.9f * (mapCurX * std::sin (t) + mapCurY * std::cos (t));
            mapCurX = nx;
            mapCurY = ny;
            break;
        }
        case 7: // Tent
        {
            const float x = mapCurX;
            mapCurX = 1.9999f * (x < 0.5f ? x : 1.0f - x);
            mapCurY = mapCurX;
            break;
        }
        default:
            break;
    }

    mapCurX = clampf (mapCurX, -2.0f, 2.0f);
    mapCurY = clampf (mapCurY, -2.0f, 2.0f);

    if (! std::isfinite (mapCurX) || ! std::isfinite (mapCurY))
    {
        reset (5);
    }
}

void ChaosEngine::refreshOutputs()
{
    switch (system)
    {
        case 0:
            outX = normalise (sx, 18.0f);
            outY = normalise (sy, 24.0f);
            outZ = normalise (sz, 40.0f);
            break;
        case 1:
            outX = normalise (sx, 12.0f);
            outY = normalise (sy, 12.0f);
            outZ = normalise (sz, 24.0f);
            break;
        case 2:
            outX = normalise (sx, 3.2f);
            outY = normalise (sy, 3.2f);
            outZ = normalise (sz, 6.5f);
            break;
        case 3:
            outX = normalise (sx, 2.2f);
            outY = normalise (sy, 2.2f);
            outZ = normalise (sz * 0.15f, 1.0f);
            break;
        case 4:
            outX = 2.0f * mapCurX - 1.0f;
            outY = outX;
            outZ = 2.0f * mapCurX * (1.0f - mapCurX) - 0.5f;
            break;
        case 5:
            outX = normalise (mapCurX, 1.4f);
            outY = normalise (mapCurY, 0.45f);
            outZ = normalise (mapCurX * mapCurY, 0.4f);
            break;
        case 6:
            outX = normalise (mapCurX, 1.6f);
            outY = normalise (mapCurY, 1.6f);
            outZ = normalise (mapCurX + mapCurY, 2.0f);
            break;
        case 7:
            outX = 2.0f * mapCurX - 1.0f;
            outY = outX;
            outZ = outX;
            break;
        default:
            break;
    }

    outX = clampf (outX, -1.0f, 1.0f);
    outY = clampf (outY, -1.0f, 1.0f);
    outZ = clampf (outZ, -1.0f, 1.0f);
}

//==============================================================================
void ChaosEngine::advance (float dtSeconds)
{
    dtSeconds = clampf (dtSeconds, 0.0f, 0.25f);

    if (isMap (system))
    {
        if (! mapSeeded)
        {
            mapPhase = 0.0f;
            mapSeeded = true;
        }

        // Interpolate successive iterates so slow rates evolve smoothly.
        mapPhase += rate * 12.0f * dtSeconds;
        int guard = 0;
        while (mapPhase >= 1.0f && guard++ < 32)
        {
            mapPrevX = mapCurX;
            mapPrevY = mapCurY;
            integrateMap();
            mapPhase -= 1.0f;
        }

        const float t = clampf (mapPhase, 0.0f, 1.0f);
        const float px = mapPrevX + (mapCurX - mapPrevX) * t;
        const float py = mapPrevY + (mapCurY - mapPrevY) * t;

        switch (system)
        {
            case 4: outX = 2.0f * px - 1.0f; outY = outX; outZ = 2.0f * px * (1.0f - px) - 0.5f; break;
            case 5: outX = normalise (px, 1.4f); outY = normalise (py, 0.45f); outZ = normalise (px * py, 0.4f); break;
            case 6: outX = normalise (px, 1.6f); outY = normalise (py, 1.6f); outZ = normalise (px + py, 2.0f); break;
            case 7: outX = 2.0f * px - 1.0f; outY = outX; outZ = outX; break;
            default: break;
        }

        outX = clampf (outX, -1.0f, 1.0f);
        outY = clampf (outY, -1.0f, 1.0f);
        outZ = clampf (outZ, -1.0f, 1.0f);
        return;
    }

    // dt is scaled so that rate 1.0 reads as a comfortable, musical orbit speed
    // independent of the host sample rate and control-tick size.
    const float dt = 0.0030f * rate * (dtSeconds * 3000.0f);
    const float clamped = juce::jlimit (1.0e-5f, 0.02f, dt);

    const float maxStep = system == 2 ? 0.0020f      // Chua
                          : (system == 3 ? 0.0040f   // Duffing
                                         : 0.0080f);

    integrateFlow (clamped, maxStep);
    refreshOutputs();
}

} // namespace contort
