#include "SettingsView.h"
#include "SettingsView_Internal.h"

// APK: pref_key_service_settings (empty category in settings_preferences.xml)
void SettingsView::buildServiceSettingsCategory()
{
    using namespace settings_detail;
    addHeading(m_options, QStringLiteral("Service settings")); // pref_key_service_settings (empty category)
}
