#pragma once

#include <QStyle>

namespace davey::controls {

int dialogStyleHint(QStyle::StyleHint hint, bool &handled);
int alertStyleHint(QStyle::StyleHint hint, bool &handled);

} // namespace davey::controls
