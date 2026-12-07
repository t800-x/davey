#pragma once

class QPalette;

namespace davey::controls {

// Applies the design system colors (colors.md + windows.md backgrounds) to a
// Qt palette. Called from DaveyStyle::polish(QPalette&).
void applyDesignPalette(QPalette &palette);

} // namespace davey::controls
