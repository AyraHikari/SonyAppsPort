#include "SettingsView.h"
#include "SettingsView_Internal.h"

// APK: pref_key_music_settings_about / music_update_notification_setting_header
// res/xml/settings_preferences.xml
void SettingsView::buildAboutCategory()
{
    using namespace settings_detail;
    addHeading(m_options, QStringLiteral("About")); // music_update_notification_setting_header
    addPreference(m_options, QStringLiteral("Version"), QStringLiteral("9.4.8.A.0.13"), nullptr, QStringLiteral("pref_key_version")); // B08-N05
    addPreference(m_options, QStringLiteral("Open source licenses"), QString(), nullptr, QStringLiteral("pref_key_oss"));
}
