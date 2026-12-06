#pragma once
#include <QColor>

// APK base palette (res/values/colors.xml): black_*_pct / white_*_pct.
// Bahan dasar token tema/semantic.
namespace sony {

QColor black100Pct(); // :13 #ff000000
QColor black87Pct();  // :18 #de000000
QColor black54Pct();  // :17 #8a000000
QColor black38Pct();  // :16 #61000000
QColor black26Pct();  // :15 #42000000
QColor black12Pct();  // :14 #1f000000

QColor white100();    // :170 #ffffffff
QColor white87Pct();  // :?  #deffffff (PlayerViewText2 / white_87_pct usage)
QColor white70Pct();  // :174 #b3ffffff
QColor white50Pct();  // :173 #80ffffff
QColor white30Pct();  // :172 #4dffffff
QColor white12Pct();  // :171 #1fffffff

QColor transparent(); // #00000000

} // namespace sony
