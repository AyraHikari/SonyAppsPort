#pragma once

#include <QPixmap>
#include <QString>

// APK: com.sonyericsson.music.common.GawUtils.generateArtwork(String, int)
namespace GeneratedArtwork {
QPixmap generate(const QString &text, int sizePx);
}
