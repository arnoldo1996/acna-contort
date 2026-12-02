#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "AcnaBrandTheme.h"

namespace contort::theme
{

// ---------------------------------------------------------------------------
// ACNA CONTORT palette. Brand System V1 surfaces plus four accent families.
// ---------------------------------------------------------------------------
inline juce::Colour bg          { acna::brandtheme::palette().background };
inline juce::Colour panel       { acna::brandtheme::palette().surface };
inline juce::Colour panelAlt    { acna::brandtheme::palette().surfaceAlt };
inline juce::Colour inset       { acna::brandtheme::palette().inset };
inline juce::Colour line        { acna::brandtheme::palette().border };
inline juce::Colour lineStrong  { acna::brandtheme::palette().borderStrong };
inline juce::Colour text        { acna::brandtheme::palette().text };
inline juce::Colour textDim     { acna::brandtheme::palette().textMuted };
inline juce::Colour textOff     { acna::brandtheme::palette().textFaint };
inline juce::Colour ink         { acna::brandtheme::palette().ink };

inline juce::Colour accent     { acna::brandtheme::palette().accent };
inline juce::Colour accentDim  { acna::brandtheme::palette().accentDim };
inline juce::Colour accentSoft { acna::brandtheme::palette().accentSoft };
inline juce::Colour chaos      { acna::brandtheme::palette().secondary };
inline juce::Colour chaosDim   { acna::brandtheme::palette().secondaryDim };
inline juce::Colour cool       { acna::brandtheme::palette().secondarySoft };

inline juce::Colour ok     { acna::brandtheme::palette().success };
inline juce::Colour warn   { acna::brandtheme::palette().warning };
inline juce::Colour danger { acna::brandtheme::palette().danger };

inline void refreshBrandPalette()
{
    const auto& p = acna::brandtheme::palette();
    bg = p.background;
    panel = p.surface;
    panelAlt = p.surfaceAlt;
    inset = p.inset;
    line = p.border;
    lineStrong = p.borderStrong;
    text = p.text;
    textDim = p.textMuted;
    textOff = p.textFaint;
    ink = p.ink;
    ok = p.success;
    warn = p.warning;
    danger = p.danger;
}

inline struct BrandThemeInit
{
    BrandThemeInit()
    {
        acna::brandtheme::initProduct (acna::brandtheme::Product::Contort);
        refreshBrandPalette();
        acna::brandtheme::addListener ([] { refreshBrandPalette(); });
    }
} brandThemeInit;

struct AccentChoice
{
    const char* name;
    juce::uint32 accent;
    juce::uint32 chaos;
    juce::uint32 cool;
};

inline const AccentChoice kThemes[] = {
    { "Copper", 0xffa3501e, 0xff9e4a3a, 0xff2e7d74 },
    { "Volt",   0xffc9ff3d, 0xff3ddcff, 0xffff7ad9 },
    { "Vapour", 0xffa98bff, 0xff64e6c4, 0xffffc46b },
    { "Ember",  0xffffc247, 0xffff5c6c, 0xff7ad7ff }
};

constexpr int kNumThemes = (int) (sizeof (kThemes) / sizeof (kThemes[0]));

inline int themeIndex = 0;

inline void setTheme (int index)
{
    themeIndex = juce::jlimit (0, kNumThemes - 1, index);
    const auto& t = kThemes[(size_t) themeIndex];

    accent = juce::Colour (t.accent);
    accentDim = accent.darker (0.55f);
    accentSoft = accent.brighter (0.45f);
    chaos = juce::Colour (t.chaos);
    chaosDim = chaos.darker (0.55f);
    cool = juce::Colour (t.cool);
}

inline juce::String themeName (int index)
{
    return kThemes[(size_t) juce::jlimit (0, kNumThemes - 1, index)].name;
}

inline juce::Font font (float size, bool bold = false)
{
    return juce::Font (juce::FontOptions ("Bahnschrift", size,
                                          bold ? juce::Font::bold : juce::Font::plain));
}

inline juce::Font titleFont (float size)
{
    auto f = font (size, true);
    f.setExtraKerningFactor (0.13f);
    return f;
}

inline juce::Font mono (float size)
{
    return juce::Font (juce::FontOptions ("Consolas", size, juce::Font::plain));
}

/** Chamfered plate used for every panel and button. */
void drawPlate (juce::Graphics&, juce::Rectangle<float> bounds,
                juce::Colour fill, juce::Colour outline, float cut = 9.0f);

void drawPanel (juce::Graphics&, juce::Rectangle<float> bounds,
                const juce::String& title = {}, const juce::String& right = {},
                bool accentEdge = false);

void drawHeader (juce::Graphics&, juce::Rectangle<int> bounds, const juce::String& title,
                 const juce::String& right = {});

void drawChip (juce::Graphics&, juce::Rectangle<int> bounds, const juce::String& label,
               juce::Colour colour, bool filled = false);

/** Faint engineering grid, used behind analysers. */
void drawGrid (juce::Graphics&, juce::Rectangle<float> bounds, int cols, int rows,
               juce::Colour colour, float alpha = 0.5f);

//==============================================================================
class Lnf : public juce::LookAndFeel_V4
{
public:
    Lnf();

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>&,
                            bool isSeparator, bool isActive, bool isHighlighted,
                            bool isTicked, bool hasSubMenu, const juce::String& text,
                            const juce::String& shortcutKeyText,
                            const juce::Drawable* icon, const juce::Colour*) override;

    /** Re-read the mutable palette after a theme change. */
    void refreshColours();
};

} // namespace contort::theme

