#include "SettingsView.h"
#include "SettingsView_Internal.h"

#include <QListWidgetItem>
#include <QStandardPaths>

#ifdef SONY_MUSIC_HAVE_MPRIS
#include "ui/mpris/MprisWidget.h"
#endif

// Desktop adaptation (ADR-007, bukan APK parity). GUI Sony tetap 100%.
void SettingsView::buildAudaciousBackendCategory()
{
    using namespace settings_detail;
    // ADR-007: Audacious backend settings (style sama, GUI Sony tetap 100%).
    addHeading(m_options, QStringLiteral("Audacious backend")); // D-ADR007-02
    addPreference(m_options, QStringLiteral("Library path"), QStandardPaths::writableLocation(QStandardPaths::MusicLocation).isEmpty() ? QStringLiteral("~/Music") : QStandardPaths::writableLocation(QStandardPaths::MusicLocation), nullptr, QStringLiteral("audacious_library_path"));
    addPreference(m_options, QStringLiteral("Rescan library"), QStringLiteral("Scan Music folder for songs"), nullptr, QStringLiteral("audacious_rescan"));
    addPreference(m_options, QStringLiteral("Output plugin"), QStringLiteral("Managed by Audacious backend"), nullptr, QStringLiteral("audacious_output_plugin"));
    addPreference(m_options, QStringLiteral("ReplayGain"), QStringLiteral("Managed by Audacious backend"), nullptr, QStringLiteral("audacious_replaygain"));
    addPreference(m_options, QStringLiteral("Gapless playback"), QStringLiteral("Managed by Audacious backend"), nullptr, QStringLiteral("audacious_gapless"));
#ifdef SONY_MUSIC_HAVE_MPRIS
    // Desktop adaptation (MPRIS) — bukan parity APK Sony. Status/kontrol non-intrusif.
    if (!m_mprisWidget) {
        m_mprisWidget = new MprisWidget(m_options);
        auto *item = new QListWidgetItem(m_options);
        item->setFlags(Qt::ItemIsEnabled);
        item->setSizeHint(m_mprisWidget->sizeHint());
        m_options->setItemWidget(item, m_mprisWidget);
    }
#else
    addPreference(m_options, QStringLiteral("MPRIS integration"), QStringLiteral("Desktop media controls (hybrid)"), nullptr, QStringLiteral("audacious_mpris"));
#endif
}
