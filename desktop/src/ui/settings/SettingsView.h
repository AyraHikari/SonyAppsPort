#pragma once
#include <QWidget>

class QCheckBox;
class QListWidget;
class QWidget;
class MprisController;
class MprisWidget;

// T1-08 Source: res/xml/settings_preferences.xml (urutan kategori/preferensi),
//               res/layout/customize_my_library.xml, preference.xml,
//               preference_category_material.xml, sleep_timer_dialog.xml,
//               update_as_you_play_settings_layout.xml.
// Warna/dimensi/string: res/values/{colors,dimens,strings,styles}.xml.
// Split per kategori APK (AGENTS §24, konfirmasi user 2026-12-03).
class SettingsView : public QWidget
{
    Q_OBJECT
public:
    explicit SettingsView(QWidget *parent = nullptr);
#ifdef SONY_MUSIC_HAVE_MPRIS
    void setMprisController(MprisController *controller);
#endif

signals:
    void rescanRequested();

private:
    void buildMusicQualityCategory();
    void buildGeneralCategory();
    void buildCustomizeCategory();
    void buildMusicInformationCategory();
    void buildServiceSettingsCategory();
    void buildAboutCategory();
    void buildBetaCategory();
    void buildAudaciousBackendCategory();
    void wireClearAudioBehavior();

    QListWidget *m_options = nullptr;
    QCheckBox *m_clearAudioCb = nullptr;
    QWidget *m_soundEnhRow = nullptr;
#ifdef SONY_MUSIC_HAVE_MPRIS
    MprisWidget *m_mprisWidget = nullptr;
#endif
};
