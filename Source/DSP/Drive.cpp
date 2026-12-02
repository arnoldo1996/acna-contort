#include "DSP/Drive.h"
#include "Core/Params.h"

#include <cmath>

namespace contort::drive
{

namespace
{
inline float clampf (float x, float lo, float hi) noexcept
{
    return x < lo ? lo : (x > hi ? hi : x);
}

inline float logCosh (float x) noexcept
{
    const float a = std::abs (x);
    // |x| + log1p(exp(-2|x|)) - log(2), stable for large |x|.
    return a + std::log1p (std::exp (-2.0f * a)) - 0.6931471805599453f;
}

/** Integral of clamp(u, -1, 1) du, with the constant chosen so F(0) = 0. */
inline float clampIntegral (float u) noexcept
{
    const float a = std::abs (u);
    return a <= 1.0f ? 0.5f * u * u : a - 0.5f;
}

/** Integral of a hard-clipped ramp: clamp(u,-1,1), already scaled. */
inline float diodeIntegral (float d, float v, float a) noexcept
{
    // f(d) = d below the knee, exponential soft clip above it.
    if (d <= v)
        return 0.5f * d * d;

    return v * v * 0.5f + v * (d - v)
           + (d - v) / a - (1.0f - std::exp (-a * (d - v))) / (a * a);
}

inline float diodeShape (float d, float v, float a) noexcept
{
    return d <= v ? d : v + (1.0f - std::exp (-a * (d - v))) / a;
}

//==============================================================================
// Chebyshev polynomials on the clamped domain, with linear extension.
float cheby3Shape (float u) noexcept { return 4.0f * u * u * u - 3.0f * u; }
float cheby5Shape (float u) noexcept
{
    const float u2 = u * u;
    return u * (16.0f * u2 * u2 - 20.0f * u2 + 5.0f);
}

float cheby3Integral (float x) noexcept
{
    const float u = clampf (x, -1.0f, 1.0f);
    const float inside = u * u * u * u - 1.5f * u * u;
    if (x > 1.0f)  return -0.5f + (x - 1.0f);
    if (x < -1.0f) return -0.5f - (x + 1.0f);
    return inside;
}

float cheby5Integral (float x) noexcept
{
    const float u = clampf (x, -1.0f, 1.0f);
    const float u2 = u * u;
    const float inside = (8.0f / 3.0f) * u2 * u2 * u2 - 5.0f * u2 * u2 + 2.5f * u2;
    constexpr float atOne = 8.0f / 3.0f - 5.0f + 2.5f;
    if (x > 1.0f)  return atOne + (x - 1.0f);
    if (x < -1.0f) return atOne - (x + 1.0f);
    return inside;
}

//==============================================================================
float shapeImpl (int circuit, float x, float m)
{
    x = clampf (x, -8.0f, 8.0f);
    m = clampf (m, 0.0f, 1.0f);

    switch (circuit)
    {
        case cTriode:
        {
            const float k = 0.12f + 0.50f * m;
            return std::tanh (x + k) - std::tanh (k);
        }

        case cPentode:
            return std::tanh ((1.0f + 3.0f * m) * x);

        case cBjt:
        {
            const float a = 1.5f + 2.5f * m;
            const float xc = clampf (x, -5.0f, 5.0f);
            return (std::exp (a * xc) - 1.0f) / a;
        }

        case cFuzz:
        {
            const float h = 0.25f + 0.50f * m;
            return (1.0f - h) * std::tanh (2.0f * x)
                   + h * clampf (4.0f * x, -1.0f, 1.0f);
        }

        case cJ201:
        {
            const float a = 0.7f + 2.3f * m;
            return a * x / (1.0f + a * std::abs (x));
        }

        case cMosfet:
        {
            const float s = 1.0f + 0.8f * m;
            const float u = clampf (s * x, -1.6f, 1.6f);
            return u - u * u * u / 3.0f;
        }

        case cDiode:
            return diodeShape (std::abs (x), 0.30f + 0.10f * m, 5.0f + 5.0f * m)
                   * (x < 0.0f ? -1.0f : 1.0f);

        case cLed:
            return diodeShape (std::abs (x), 0.55f + 0.15f * m, 9.0f)
                   * (x < 0.0f ? -1.0f : 1.0f);

        case cOpAmp:
            return (1.0f - m) * std::tanh (4.0f * x)
                   + m * clampf (2.0f * x, -1.0f, 1.0f);

        case cFold:
        {
            const float c = 1.57079632679f * (1.0f + 3.0f * m);
            return std::sin (c * x);
        }

        case cRectify:
            return (1.0f - m) * x + m * (1.2f * std::abs (x) - 0.5f);

        case cCheby:
        {
            const float u = clampf (x, -1.0f, 1.0f);
            return (cheby3Shape (u) + m * cheby5Shape (u)) / (1.0f + m);
        }

        case cCrush:
        {
            const float bits = 10.0f - 6.0f * m;
            const float levels = std::pow (2.0f, bits);
            return clampf (std::floor (x * levels + 0.5f) / levels, -1.0f, 1.0f);
        }

        case cWarp:
        {
            const float p = 1.0f / (1.0f + 3.0f * m);
            const float ax = std::abs (x);
            const float s = x < 0.0f ? -1.0f : 1.0f;
            return ax <= 1.0f ? s * std::pow (ax, p) : s;
        }

        case cChua:
        {
            constexpr float m0 = 1.143f, m1 = 0.714f;
            const float xc = clampf (x, -2.5f, 2.5f);
            return 0.62f * (m1 * xc + 0.5f * (m0 - m1)
                            * (std::abs (xc + 1.0f) - std::abs (xc - 1.0f)));
        }

        case cArc:
        {
            const float k = 1.0f + 14.0f * m;
            return std::atan (k * x) / std::atan (k);
        }

        default:
            return std::tanh (x);
    }
}

//==============================================================================
float integralImpl (int circuit, float x, float m)
{
    x = clampf (x, -8.0f, 8.0f);
    m = clampf (m, 0.0f, 1.0f);

    switch (circuit)
    {
        case cTriode:
        {
            const float k = 0.12f + 0.50f * m;
            return logCosh (x + k) - logCosh (k) - std::tanh (k) * x;
        }

        case cPentode:
        {
            const float a = 1.0f + 3.0f * m;
            return logCosh (a * x) / a;
        }

        case cBjt:
        {
            const float a = 1.5f + 2.5f * m;
            const float xc = clampf (x, -5.0f, 5.0f);
            const float fxc = (std::exp (a * xc) - 1.0f) / a;
            const float base = (std::exp (a * xc) - 1.0f - a * xc) / (a * a);
            return base + fxc * (x - xc);
        }

        case cFuzz:
        {
            const float h = 0.25f + 0.50f * m;
            return (1.0f - h) * logCosh (2.0f * x) * 0.5f
                   + h * clampIntegral (4.0f * x) * 0.25f;
        }

        case cJ201:
        {
            const float a = 0.7f + 2.3f * m;
            const float ax = a * std::abs (x);
            return (ax - std::log1p (ax)) / a;
        }

        case cMosfet:
        {
            const float s = 1.0f + 0.8f * m;
            const float u = clampf (s * x, -1.6f, 1.6f);
            const float inside = 0.5f * u * u - u * u * u * u / 12.0f;
            const float atEdge = 0.5f * 2.56f - 2.56f * 2.56f / 12.0f;
            const float fEdge = 1.6f - 1.6f * 1.6f * 1.6f / 3.0f;
            const float base = std::abs (s * x) > 1.6f
                                 ? atEdge + fEdge * (std::abs (s * x) - 1.6f)
                                 : inside;
            return base / s;
        }

        case cDiode:
        {
            const float v = 0.30f + 0.10f * m;
            const float a = 5.0f + 5.0f * m;
            return diodeIntegral (std::abs (x), v, a);
        }

        case cLed:
        {
            const float v = 0.55f + 0.15f * m;
            return diodeIntegral (std::abs (x), v, 9.0f);
        }

        case cOpAmp:
            return (1.0f - m) * logCosh (4.0f * x) * 0.25f
                   + m * clampIntegral (2.0f * x) * 0.5f;

        case cFold:
        {
            const float c = 1.57079632679f * (1.0f + 3.0f * m);
            return (1.0f - std::cos (c * x)) / c;
        }

        case cRectify:
            return (1.0f - m) * 0.5f * x * x
                   + m * (0.6f * x * std::abs (x) - 0.5f * x);

        case cCheby:
            return (cheby3Integral (x) + m * cheby5Integral (x)) / (1.0f + m);

        case cCrush:
            return 0.0f;

        case cWarp:
        {
            const float p = 1.0f / (1.0f + 3.0f * m);
            const float ax = std::abs (x);
            const float inside = std::pow (juce::jmin (ax, 1.0f), p + 1.0f) / (p + 1.0f);
            return inside + juce::jmax (0.0f, ax - 1.0f);
        }

        case cChua:
        {
            constexpr float m0 = 1.143f, m1 = 0.714f;
            const float xc = clampf (x, -2.5f, 2.5f);
            const float base = 0.62f * (0.5f * m1 * xc * xc
                                        + 0.25f * (m0 - m1)
                                          * ((xc + 1.0f) * std::abs (xc + 1.0f)
                                             - (xc - 1.0f) * std::abs (xc - 1.0f)));
            const float fxc = shapeImpl (cChua, xc, m);
            return base + fxc * (x - xc);
        }

        case cArc:
        {
            const float k = 1.0f + 14.0f * m;
            return (k * x * std::atan (k * x)
                    - 0.5f * std::log1p (k * k * x * x)) / (k * std::atan (k));
        }

        default:
            return logCosh (x);
    }
}

} // namespace

//==============================================================================
float shape (int circuit, float x, float morph)
{
    return shapeImpl (circuit, x, morph);
}

float antiderivative (int circuit, float x, float morph)
{
    return integralImpl (circuit, x, morph);
}

bool usesADAA (int circuit)
{
    return circuit != cCrush && circuit != cBjt;
}

//==============================================================================
float Shaper::process (int circuit, float x, float morph) noexcept
{
    x = clampf (x, -8.0f, 8.0f);

    if (circuit != lastCircuit)
    {
        prevX = x;
        prevF = antiderivative (circuit, x, morph);
        lastCircuit = circuit;
    }

    if (! usesADAA (circuit))
    {
        prevX = x;
        return clampf (shapeImpl (circuit, x, morph), -4.0f, 4.0f);
    }

    // A DC offset can make the antiderivative grow without bound; restart the
    // ADAA state rather than divide two very large, nearly equal numbers.
    const float f = antiderivative (circuit, x, morph);
    const float dx = x - prevX;
    float y;

    if (std::abs (f) > 1.0e7f || std::abs (prevF) > 1.0e7f)
    {
        y = shapeImpl (circuit, x, morph);
    }
    else if (std::abs (dx) > 1.0e-4f)
    {
        y = (f - prevF) / dx;
    }
    else
    {
        y = shapeImpl (circuit, 0.5f * (x + prevX), morph);
    }

    prevX = x;
    prevF = f;

    if (! std::isfinite (y))
        y = 0.0f;

    return clampf (y, -4.0f, 4.0f);
}

} // namespace contort::drive
