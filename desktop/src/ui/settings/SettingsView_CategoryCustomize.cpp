#include "SettingsView.h"
#include "SettingsView_Internal.h"

// APK: pref_key_music_settings_customize / music_settings_customize_header
// res/xml/settings_preferences.xml
void SettingsView::buildCustomizeCategory()
{
    using namespace settings_detail;
    addHeading(m_options, QStringLiteral("Customize")); // music_settings_customize_header
    addPreference(m_options, QStringLiteral("Customize My Library"), QStringLiteral("Choose which tabs should be visible and the order in which they should appear"), nullptr, QStringLiteral("customize_my_library"));
    addPreference(m_options, QStringLiteral("Theme"), QStringLiteral("Select a UI theme for the application"), nullptr, QStringLiteral("pref_key_theme")); // ListPreference
    addPreference(m_options, QStringLiteral("Quick play"), QStringLiteral("Select what to play when pressing the Quick play button"), nullptr, QStringLiteral("quick_play"));
    addPreference(m_options, QStringLiteral("Light effects"), QString(), nullptr, QStringLiteral("pref_key_illumination_setting"));
    addPreference(m_options, QStringLiteral("Walkman key"), QString(), nullptr, QStringLiteral("pref_key_walkman_shake_control_setting"));
}
