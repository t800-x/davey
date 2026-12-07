#include "style/controls/PaletteStyle.h"
#include "style/StyleHelpers.h"

#include <QColor>
#include <QPalette>

namespace davey::controls {

namespace {

using style::isDarkPalette;
using style::withAlpha;

// colors.md label ramp (the solid "blend:17" values):
//   Dark : primary rgba(255,255,255,0.96)  secondary #8A8A8A
//          tertiary #4C4C4C  quaternary #262626  quinary #121212
//          seximal rgba(255,255,255,0.03)
//   Light: primary #363636  secondary #737373  tertiary #B2B2B2
//          quaternary #D9D9D9  quinary #E6E6E6  seximal rgba(0,0,0,0.03)
// Accent (blue): #0091FF dark / #0088FF light. Window: #1E1E1E / #FFFFFF
// (windows.md). Text fields use Base = window color.
struct DesignColors {
    QColor primary;
    QColor secondary;
    QColor tertiary;
    QColor quaternary;
    QColor quinary;
    QColor seximal;
    QColor window;
    QColor base;
    QColor accent;
    QColor onAccent;
    QColor linkVisited;
};

DesignColors colorsFor(bool dark)
{
    if (dark) {
        return {
            withAlpha(QColor(Qt::white), 0.96),
            QColor(0x8A, 0x8A, 0x8A),
            QColor(0x4C, 0x4C, 0x4C),
            QColor(0x26, 0x26, 0x26),
            QColor(0x12, 0x12, 0x12),
            withAlpha(QColor(Qt::white), 0.03),
            QColor(0x1E, 0x1E, 0x1E),
            QColor(0x1E, 0x1E, 0x1E),
            QColor(0x00, 0x91, 0xFF),
            QColor(Qt::white),
            QColor(0xDB, 0x34, 0xF2),
        };
    }

    return {
        QColor(0x36, 0x36, 0x36),
        QColor(0x73, 0x73, 0x73),
        QColor(0xB2, 0xB2, 0xB2),
        QColor(0xD9, 0xD9, 0xD9),
        QColor(0xE6, 0xE6, 0xE6),
        withAlpha(QColor(Qt::black), 0.03),
        QColor(Qt::white),
        QColor(Qt::white),
        QColor(0x00, 0x88, 0xFF),
        QColor(Qt::white),
        QColor(0xCB, 0x30, 0xE0),
    };
}

} // namespace

void applyDesignPalette(QPalette &palette)
{
    const bool dark = isDarkPalette(palette);
    const DesignColors c = colorsFor(dark);

    auto applyGroup = [&](QPalette::ColorGroup group, bool enabled) {
        const QColor primary = enabled ? c.primary : withAlpha(c.primary, 0.25);

        palette.setColor(group, QPalette::Window, c.window);
        palette.setColor(group, QPalette::WindowText, primary);
        palette.setColor(group, QPalette::Base, enabled ? c.base : withAlpha(c.base, 0.5));
        palette.setColor(group, QPalette::AlternateBase, enabled ? c.seximal
                                                                  : withAlpha(c.seximal, 0.5));
        palette.setColor(group, QPalette::Text, primary);
        palette.setColor(group, QPalette::Button, c.window);
        palette.setColor(group, QPalette::ButtonText, primary);
        palette.setColor(group, QPalette::BrightText, QColor(Qt::white));
        palette.setColor(group, QPalette::PlaceholderText,
                         enabled ? c.secondary : withAlpha(c.primary, 0.25));

        palette.setColor(group, QPalette::Light, c.quinary);
        palette.setColor(group, QPalette::Midlight, c.quaternary);
        palette.setColor(group, QPalette::Mid, c.tertiary);
        palette.setColor(group, QPalette::Dark, c.secondary);
        palette.setColor(group, QPalette::Shadow, dark ? QColor(Qt::black)
                                                       : QColor(0xA0, 0xA0, 0xA0));

        palette.setColor(group, QPalette::Highlight,
                         enabled ? c.accent : withAlpha(c.accent, 0.4));
        palette.setColor(group, QPalette::HighlightedText,
                         enabled ? c.onAccent : withAlpha(c.onAccent, 0.5));

        palette.setColor(group, QPalette::Link, c.accent);
        palette.setColor(group, QPalette::LinkVisited, c.linkVisited);
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
        palette.setColor(group, QPalette::Accent,
                         enabled ? c.accent : withAlpha(c.accent, 0.4));
#endif
    };

    applyGroup(QPalette::Active, true);
    applyGroup(QPalette::Inactive, true);
    applyGroup(QPalette::Disabled, false);
}

} // namespace davey::controls
