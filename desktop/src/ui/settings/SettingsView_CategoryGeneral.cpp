#include "SettingsView.h"
#include "SettingsView_Internal.h"

// APK: pref_key_music_settings_general / music_settings_general_header
// res/xml/settings_preferences.xml
void SettingsView::buildGeneralCategory()
{
    using namespace settings_detail;
    addHeading(m_options, QStringLiteral("General")); // music_settings_general_header
    addPreference(m_options, QStringLiteral("Sleep timer"), QStringLiteral("Automatically turn off playback when the timer ends"), nullptr, QStringLiteral("sleep_timer"));
    addPreference(m_options, QStringLiteral("App permissions"), QStringLiteral("Select which permissions the app is allowed to use"), nullptr, QStringLiteral("pref_key_app_permissions_setting"));
    addPreference(m_options, QStringLiteral("Google Drive settings"), QStringLiteral("Manage your Google Drive connection"), nullptr, QStringLiteral("google_drive_settings"));
    {
        auto *sw = new QCheckBox(m_options); // InterceptableSwitchPreference represented as switch-like checkbox (service_preference_switch.xml)
        sw->setObjectName(QStringLiteral("pref_personal_data_collection"));
        addPreference(m_options, QStringLiteral("Share personal data"), QStringLiteral("Help us make the Music application better"), sw);
    }
    addPreference(m_options, QStringLiteral("Xperia device ID"), QString(), nullptr, QStringLiteral("pref_xperia_id"));
    addPreference(m_options, QStringLiteral("Media server"), QStringLiteral("Share your media content (music, photos, and videos) with other home network devices."), nullptr, QStringLiteral("pref_key_media_server"));
}
