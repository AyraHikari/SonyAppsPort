#include "SettingsView.h"
#include "SettingsView_Internal.h"

// APK: pref_key_beta / beta_settings
// res/xml/settings_preferences.xml
void SettingsView::buildBetaCategory()
{
    using namespace settings_detail;
    addHeading(m_options, QStringLiteral("Beta settings")); // beta_settings
}
