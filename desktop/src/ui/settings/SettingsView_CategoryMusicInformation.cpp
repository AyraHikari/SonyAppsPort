#include "SettingsView.h"
#include "SettingsView_Internal.h"

// APK: pref_key_music_settings_music_info / music_settings_music_information_header
// res/xml/settings_preferences.xml
void SettingsView::buildMusicInformationCategory()
{
    using namespace settings_detail;
    addHeading(m_options, QStringLiteral("Music information")); // music_settings_music_information_header
    addPreference(m_options, QStringLiteral("Delete artwork"), QStringLiteral("Delete images stored by the Music application"), nullptr, QStringLiteral("pref_key_delete_data"));
}
