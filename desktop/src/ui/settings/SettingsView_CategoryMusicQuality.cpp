#include "SettingsView.h"
#include "SettingsView_Internal.h"

#include <QDebug>
#include <QProcess>

// APK: pref_key_music_settings_music_quality / music_settings_music_quality_header
// res/xml/settings_preferences.xml
void SettingsView::buildMusicQualityCategory()
{
    using namespace settings_detail;
    addHeading(m_options, QStringLiteral("Audio quality")); // music_settings_music_quality_header
    m_clearAudioCb = nullptr;
    m_soundEnhRow = nullptr;
    {
        auto *cb = makeCheckBox(m_options);
        cb->setObjectName(QStringLiteral("pref_key_clear_audio"));
        addPreference(m_options, QStringLiteral("ClearAudio+"), QStringLiteral("Unique sound setting that automatically gives more clarity to the sound"), cb);
        m_clearAudioCb = cb;
    }
    PrefRow soundEnhRow = addPreference(m_options, QStringLiteral("Sound enhancements"), QStringLiteral("Enhance the music experience by personalizing the sound."), nullptr, QStringLiteral("pref_key_sound_enhancements"));
    m_soundEnhRow = soundEnhRow.row;
}

void SettingsView::wireClearAudioBehavior()
{
    using namespace settings_detail;
    // SettingsFragment.java:171-179 — ClearAudio+ on => Sound enhancements disabled
    if (m_clearAudioCb && m_soundEnhRow) {
        auto applyClearAudio = [this]() {
            const bool on = m_clearAudioCb->isChecked();
            m_soundEnhRow->setEnabled(!on);
            m_soundEnhRow->setStyleSheet(on ? QStringLiteral("QWidget { color: %1; }").arg(sony::activeSecondaryText().name(QColor::HexArgb)) : QString());
            // A6/D-B09-NEW-07a: ADR-007 padanan Sony ClearAudio+ -> Audacious equalizer
            // (ADAPTED, desktop-limited). Kirim audtool hanya bila backend audtool
            // aktif/tersedia; Qt fallback/default atau audtool unavailable => no-op
            // jujur (tanpa side effect command), agar tidak ada klaim palsu.
            if (audtoolBackendActive()) {
                QProcess::startDetached(QStringLiteral("audtool"),
                                        {QStringLiteral("--equalizer-activate"),
                                         on ? QStringLiteral("on") : QStringLiteral("off")});
            } else {
                qInfo().noquote() << "[SettingsView][A6] ClearAudio+ toggled but audtool backend not active/available;"
                                  << "skipping audtool --equalizer-activate" << (on ? "on" : "off");
                m_clearAudioCb->setToolTip(QStringLiteral(
                    "ClearAudio+ effect requires active Audacious/audtool backend (SONY_MUSIC_BACKEND=audacious)."));
            }
        };
        QObject::connect(m_clearAudioCb, &QCheckBox::toggled, this, [applyClearAudio](bool) { applyClearAudio(); });
        applyClearAudio();
    }
}
