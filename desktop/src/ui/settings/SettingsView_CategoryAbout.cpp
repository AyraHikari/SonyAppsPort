#include "SettingsView.h"
#include "SettingsView_Internal.h"

#include <QLabel>
#include <QListWidgetItem>

// APK: pref_key_music_settings_about / music_update_notification_setting_header
// res/xml/settings_preferences.xml
void SettingsView::buildAboutCategory()
{
    using namespace settings_detail;
    addHeading(m_options, QStringLiteral("About")); // music_update_notification_setting_header
    // Versi mengikuti sumber APK AppsPort (SonyMusic/apktool.yml: versionName).
    addPreference(m_options, QStringLiteral("Version"), QStringLiteral("9.4.10.A.0.22"), nullptr, QStringLiteral("pref_key_version"));
    addPreference(m_options, QStringLiteral("Open source licenses"), QString(), nullptr, QStringLiteral("pref_key_oss"));

    // APK: pref_key_accessibility (TitleLinkPreference, selectable=false)
    // strings.xml: music_setting_accessibility_compliance_txt
    // "Accessibility: <a href=\"%s\">Partially compliant</a>" (URL diisi runtime di APK).
    {
        auto *row = new QWidget(m_options);
        row->setObjectName(QStringLiteral("pref_key_accessibility"));
        auto *lay = new QHBoxLayout(row);
        lay->setContentsMargins(dp(kPrefStartMarginDp), dp(kPrefVerticalMarginDp),
                                dp(kPrefEndMarginDp), dp(kPrefVerticalMarginDp));
        auto *texts = new QVBoxLayout;
        texts->setContentsMargins(0, 0, 0, 0);
        texts->setSpacing(0);
        // URL tidak di-hardcode (APK mengisi %s saat runtime). Tampilkan teks yang sesuai.
        auto *label = makeText(QStringLiteral("Accessibility: Partially compliant"),
                               kTitleText(), dp(kTitleSp), row);
        label->setObjectName(QStringLiteral("title"));
        texts->addWidget(label);
        lay->addLayout(texts, 1);
        auto *item = new QListWidgetItem(m_options);
        item->setFlags(Qt::NoItemFlags); // selectable=false (APK)
        item->setSizeHint(row->sizeHint());
        m_options->setItemWidget(item, row);
    }
}
