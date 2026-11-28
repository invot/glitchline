#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace ioline::branding
{
// Approved ioline mark, matching Assets/icon.svg. Parsed once for all paint calls.
inline void drawLogoMark (juce::Graphics& g, juce::Rectangle<float> bounds)
{
    static constexpr char svg[] = R"ioline(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 30 30" color="#ff5c5c" role="img" aria-label="glitchline"><rect x=".6" y=".6" width="28.8" height="28.8" rx="8" fill="#26262a" stroke="#ff5c5c" stroke-opacity=".85" stroke-width="1.2"/><path d="M5.7 17.7H9.6V8.7H13.8V21.9H18.3V12.9H24" fill="none" stroke="#ff5c5c" stroke-width="1.65" stroke-linecap="round" stroke-linejoin="round"/></svg>)ioline";
    static const auto drawable = juce::Drawable::createFromImageData (svg, sizeof (svg) - 1);
    if (drawable != nullptr)
        drawable->drawWithin (g, bounds, juce::RectanglePlacement::stretchToFit, 1.0f);
}
} // namespace ioline::branding
