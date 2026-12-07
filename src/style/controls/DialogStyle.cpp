#include "style/controls/DialogStyle.h"

#include <QDialogButtonBox>

namespace davey::controls {

// dialogs.md: the dialog itself is a 26px squircle window (owned by the
// compositor) containing already-styled fields and push buttons. The
// QStyle-expressible part is the button-box layout: macOS places the buttons
// on the trailing edge with the default button last.
int dialogStyleHint(QStyle::StyleHint hint, bool &handled)
{
    switch (hint) {
    case QStyle::SH_DialogButtonLayout:
        handled = true;
        return QDialogButtonBox::MacLayout;
    case QStyle::SH_DialogButtonBox_ButtonsHaveIcons:
        handled = true;
        return 0;
    default:
        handled = false;
        return 0;
    }
}

// alerts.md: a centered title/description plus a centered row of pill
// buttons (Cancel / destructive / preferred).
int alertStyleHint(QStyle::StyleHint hint, bool &handled)
{
    switch (hint) {
    case QStyle::SH_MessageBox_CenterButtons:
        handled = true;
        return 1;
    case QStyle::SH_MessageBox_TextInteractionFlags:
        handled = true;
        return Qt::TextSelectableByMouse;
    default:
        handled = false;
        return 0;
    }
}

} // namespace davey::controls
