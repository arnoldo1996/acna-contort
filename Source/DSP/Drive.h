#pragma once

namespace contort::drive
{
/** Evaluate the static transfer curve of a drive circuit. */
float shape (int circuit, float x, float morph);

/** Antiderivative of shape(), used for first-order ADAA. */
float antiderivative (int circuit, float x, float morph);

/** Bitcrush is a staircase: ADAA cannot improve it meaningfully. */
bool usesADAA (int circuit);

/** Per-channel antiderivative anti-aliasing wrapper. */
class Shaper
{
public:
    void reset() noexcept
    {
        prevX = 0.0f;
        prevF = 0.0f;
        lastCircuit = -1;
    }

    float process (int circuit, float x, float morph) noexcept;

private:
    float prevX = 0.0f;
    float prevF = 0.0f;
    int   lastCircuit = -1;
};

} // namespace contort::drive
