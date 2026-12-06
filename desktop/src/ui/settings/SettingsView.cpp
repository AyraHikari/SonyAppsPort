#include "SettingsView.h"
#include "SettingsView_Internal.h"
#include <QSettings>

#include "assets/AssetManager.h"
#ifdef SONY_MUSIC_HAVE_MPRIS
#include "backend/mpris/MprisController.h"
#include "ui/mpris/MprisWidget.h"
#endif

#include <QDebug>
#include <QLineEdit>
#include <QProcess>
#include <QCoreApplication>
#include <QStandardPaths>
#include <QVBoxLayout>

namespace settings_detail {

QLabel *makeText(const QString &value, const QString &color, int sizePx, QWidget *parent)
{
    auto *label = new QLabel(value, parent);
    label->setWordWrap(true);
    label->setStyleSheet(QStringLiteral("QLabel { color: %1; font-size: %2px; }")
                             .arg(color).arg(sizePx));
    return label;
}

QIcon tintedIcon(const QPixmap &source, const QColor &color)
{
    if (source.isNull()) return QIcon();
    QImage image = source.toImage().convertToFormat(QImage::Format_ARGB32);
    QPainter painter(&image);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(image.rect(), color);
    painter.end();
    return QIcon(QPixmap::fromImage(image));
}

// listitem_divider_line.xml: FrameLayout background="?listDividerColor" height=1.0px minHeight=1.0px
QWidget *makeListDivider(QWidget *parent)
{
    auto *div = new QWidget(parent);
    div->setFixedHeight(1); // 1.0px
    div->setStyleSheet(QStringLiteral("QWidget { background: %1; }").arg(kListDividerColor()));
    return div;
}

// Approximation of @drawable/list_selector (pressed/focused state) for Qt rows.
QString listSelectorStyle(const QString &objName)
{
    return QStringLiteral(
        "QWidget#%1 { background: transparent; }"
        "QWidget#%1:hover { background: %2; }")
        .arg(objName, sony::black12Pct().name(QColor::HexArgb)); // APK control_highlight colors.xml:14/100
}

void addHeading(QListWidget *list, const QString &title)
{
    auto *wrap = new QWidget(list);
    auto *lay = new QVBoxLayout(wrap);
    lay->setContentsMargins(dp(kCategoryPaddingDp), dp(kCategoryVerticalMarginDp),
                            dp(kCategoryPaddingDp), dp(kCategoryVerticalMarginDp));
    auto *label = makeText(title, kHeadingText(), dp(kHeadingSp), wrap);
    label->setStyleSheet(QStringLiteral("QLabel { color: %1; font-size: %2px; font-weight: 500; }")
                             .arg(kHeadingText()).arg(dp(kHeadingSp)));
    lay->addWidget(label);
    auto *item = new QListWidgetItem(list);
    item->setSizeHint(wrap->sizeHint());
    item->setFlags(Qt::ItemIsEnabled);
    list->setItemWidget(item, wrap);
}

// A6/D-B09-NEW-07a: ClearAudio+ audtool side effect only when audtool backend is
// active/available. Consistent with PlaybackController A1 policy:
// - SONY_MUSIC_BACKEND=qt -> false
// - SONY_MUSIC_BACKEND=audacious|audtool -> audtool executable required
// - default (no env) -> Audacious-main when audtool available, else Qt fallback
// Do not send commands when backend is unavailable.
bool audtoolBackendActive()
{
    const QByteArray backend = qgetenv("SONY_MUSIC_BACKEND").trimmed().toLower();
    if (backend == QStringLiteral("qt"))
        return false;
    if (backend == "audacious" || backend == "audtool")
        return !QStandardPaths::findExecutable(QStringLiteral("audtool")).isEmpty();
    // A1 default: Audacious-main bila audtool tersedia.
    return !QStandardPaths::findExecutable(QStringLiteral("audtool")).isEmpty();
}

PrefRow addPreference(QListWidget *list, const QString &title, const QString &summary,
                      QWidget *trailing, const QString &objectName)
{
    auto *row = new QWidget(list);
    if (!objectName.isEmpty()) row->setObjectName(objectName);
    auto *lay = new QHBoxLayout(row);
    lay->setContentsMargins(dp(kPrefStartMarginDp), dp(kPrefVerticalMarginDp),
                            dp(kPrefEndMarginDp), dp(kPrefVerticalMarginDp));

    auto *iconFrame = new QWidget(row);
    iconFrame->setObjectName(QStringLiteral("icon_frame"));
    iconFrame->setFixedSize(0, 0);
    iconFrame->hide();
    auto *icon = new QLabel(iconFrame);
    icon->setObjectName(QStringLiteral("icon"));
    icon->hide();
    auto *widgetFrame = new QWidget(row);
    widgetFrame->setObjectName(QStringLiteral("widget_frame"));
    if (trailing) {
        auto *wfl = new QHBoxLayout(widgetFrame);
        wfl->setContentsMargins(0, 0, 0, 0);
        wfl->addWidget(trailing);
    } else {
        widgetFrame->setFixedSize(0, 0);
        widgetFrame->hide();
    }

    auto *texts = new QVBoxLayout;
    texts->setContentsMargins(0, 0, 0, 0);
    texts->setSpacing(0);
    auto *titleLabel = makeText(title, kTitleText(), dp(kTitleSp), row);
    titleLabel->setObjectName(QStringLiteral("title"));
    texts->addWidget(titleLabel);
    QLabel *summaryLabel = nullptr;
    if (!summary.isEmpty()) {
        summaryLabel = makeText(summary, kSummaryText(), dp(kSummarySp), row);
        summaryLabel->setObjectName(QStringLiteral("summary"));
        texts->addWidget(summaryLabel);
    }
    lay->addWidget(iconFrame);
    lay->addLayout(texts, 1);
    lay->addWidget(widgetFrame);

    auto *item = new QListWidgetItem(list);
    item->setSizeHint(row->sizeHint());
    list->setItemWidget(item, row);
    return {row, titleLabel, summaryLabel};
}

QCheckBox *makeCheckBox(QWidget *parent)
{
    auto *cb = new QCheckBox(parent);
    cb->setStyleSheet(QStringLiteral("QCheckBox { spacing: 0px; }"));
    return cb;
}

// sleep_timer_dialog.xml
void showSleepTimerDialog(QWidget *parent)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(QStringLiteral("Sleep timer"));
    auto *lay = new QVBoxLayout(&dlg);
    // XML: paddingBottom/top medium_padding, paddingStart/End 24.0dip
    lay->setContentsMargins(dp(24), dp(16), dp(24), dp(16));
    // @string/sleep_timer_body_text = "Fade out the playback when timer ends"
    auto *body = makeText(QStringLiteral("Fade out the playback when timer ends"), kTitleText(), dp(16), &dlg);
    body->setObjectName(QStringLiteral("sleep_timer_body_text"));
    lay->addWidget(body);
    lay->addSpacing(dp(10));
    const QString mins = QStringLiteral("%1 minutes");
    const QString opts[] = {QStringLiteral("Off"), mins.arg(15), mins.arg(30), QStringLiteral("1 hour"), QStringLiteral("%1 hours").arg(2)};
    const QString ids[] = {QStringLiteral("option0"), QStringLiteral("option1"), QStringLiteral("option2"), QStringLiteral("option3"), QStringLiteral("option4")};
    for (int i = 0; i < 5; ++i) {
        auto *r = new QRadioButton(opts[i], &dlg);
        r->setObjectName(ids[i]);
        // XML: textColorPrimary, marginBottom 10.0dip (last none), paddingStart 20.0dip, paddingEnd @dimen/medium_padding
        r->setStyleSheet(QStringLiteral("QRadioButton { color: %1; font-size: %2px; padding-left: 20px; padding-right: 16px; }")
                             .arg(kTitleText()).arg(dp(14)));
        if (i == 0) r->setChecked(true);
        lay->addWidget(r);
    }
    auto *btn = new QPushButton(QStringLiteral("OK"), &dlg);
    QObject::connect(btn, &QPushButton::clicked, &dlg, &QDialog::accept);
    lay->addWidget(btn, 0, Qt::AlignRight);
    dlg.exec();
}

// quick_play_selection.xml (APK structure)
void showQuickPlayDialog(QWidget *parent)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(QStringLiteral("Quick play")); // @string/menu_quick_play
    auto *lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);

    // Common row: all_tracks_group / hide_group (RadioButton + text, @dimen/listitem_height)
    auto makeSimpleRow = [&](const QString &obj, const QString &text, const QString &contentDesc, bool checked) {
        auto *row = new QWidget(&dlg);
        row->setObjectName(obj);
        row->setFixedHeight(dp(64)); // @dimen/listitem_height (2x density approx)
        row->setStyleSheet(listSelectorStyle(obj)); // @drawable/list_selector
        auto *hl = new QHBoxLayout(row);
        hl->setContentsMargins(dp(16), 0, dp(16), 0); // quick_play_selection_start_margin
        hl->setSpacing(dp(16)); // quick_play_selection_text_margin approximation
        auto *rb = new QRadioButton(row);
        rb->setObjectName(obj == QStringLiteral("all_tracks_group") ? QStringLiteral("all_tracks_btn")
                        : QStringLiteral("hide_btn"));
        rb->setChecked(checked);
        hl->addWidget(rb);
        auto *txt = makeText(text, kTitleText(), dp(16), row);
        txt->setObjectName(obj == QStringLiteral("all_tracks_group") ? QStringLiteral("all_tracks_btn_text")
                           : QStringLiteral("hide_btn_text"));
        hl->addWidget(txt, 1);
        lay->addWidget(row);
        Q_UNUSED(contentDesc);
        return rb;
    };

    makeSimpleRow(QStringLiteral("all_tracks_group"), QStringLiteral("Shuffle all songs"),
                  QStringLiteral("quick_play_shuffle_all_tracks"), true); // @string/quick_play_shuffle_all_tracks
    lay->addWidget(makeListDivider(&dlg)); // @layout/listitem_divider_line

    // playlist_group: RadioButton + texts + button_group with quick_play_settings icon
    auto *playlistGroup = new QWidget(&dlg);
    playlistGroup->setObjectName(QStringLiteral("playlist_group"));
    playlistGroup->setFixedHeight(dp(64)); // @dimen/listitem_height
    playlistGroup->setStyleSheet(listSelectorStyle(QStringLiteral("playlist_group")));
    auto *pgHl = new QHBoxLayout(playlistGroup);
    pgHl->setContentsMargins(0, 0, 0, 0);
    pgHl->setSpacing(0);

    auto *playlistLeft = new QWidget(playlistGroup);
    auto *plHl = new QHBoxLayout(playlistLeft);
    plHl->setContentsMargins(dp(16), 0, 0, 0);
    plHl->setSpacing(dp(16));
    auto *playlistRb = new QRadioButton(playlistLeft);
    playlistRb->setObjectName(QStringLiteral("playlist_btn"));
    playlistRb->setChecked(false);
    plHl->addWidget(playlistRb);
    auto *plTexts = new QVBoxLayout;
    plTexts->setContentsMargins(0, 0, 0, 0);
    plTexts->setSpacing(0);
    auto *playlistBtnText = makeText(QStringLiteral("Shuffle a playlist"), kTitleText(), dp(16), playlistLeft); // @string/quick_play_shuffle_user_selected_playlist
    playlistBtnText->setObjectName(QStringLiteral("playlist_btn_text"));
    auto *playlistName = makeText(QStringLiteral(""), kSummaryText(), dp(14), playlistLeft);
    playlistName->setObjectName(QStringLiteral("playlist_name"));
    plTexts->addWidget(playlistBtnText);
    plTexts->addWidget(playlistName);
    plHl->addLayout(plTexts, 1);
    pgHl->addWidget(playlistLeft, 1);

    // button_group: 82.0dip, background list_selector, divider 2.0dip @color/quick_play_button_divider_color
    auto *buttonGroup = new QWidget(playlistGroup);
    buttonGroup->setObjectName(QStringLiteral("button_group"));
    buttonGroup->setFixedWidth(dp(82));
    buttonGroup->setStyleSheet(listSelectorStyle(QStringLiteral("button_group")));
    auto *bgHl = new QHBoxLayout(buttonGroup);
    bgHl->setContentsMargins(0, 0, 0, 0);
    bgHl->setSpacing(0);
    auto *vdiv = new QWidget(buttonGroup);
    vdiv->setObjectName(QStringLiteral("divider"));
    vdiv->setFixedWidth(dp(2)); // 2.0dip
    vdiv->setFixedHeight(dp(32));
    vdiv->setStyleSheet(QStringLiteral("QWidget#divider { background: %1; }").arg(kQuickPlayButtonDivider));
    bgHl->addWidget(vdiv, 0, Qt::AlignVCenter);
    bgHl->addStretch(1);
    auto *selectPlaylistButton = new QLabel(buttonGroup);
    selectPlaylistButton->setObjectName(QStringLiteral("select_playlist_button"));
    // quick_play_selection.xml:19 src=@drawable/quick_play_settings tint=?colorControlNormal
    const QPixmap qpIcon = AssetManager::pixmap(QStringLiteral("quick_play_settings.png"));
    if (!qpIcon.isNull()) {
        // colorControlNormal mengikuti tema (light black_87_pct / dark white_100_pct) => activePrimaryText()
        selectPlaylistButton->setPixmap(tintedIcon(qpIcon, sony::activePrimaryText()).pixmap(qpIcon.size()));
    }
    selectPlaylistButton->setAlignment(Qt::AlignCenter);
    bgHl->addWidget(selectPlaylistButton);
    bgHl->addStretch(1);
    pgHl->addWidget(buttonGroup);
    lay->addWidget(playlistGroup);

    lay->addWidget(makeListDivider(&dlg)); // @layout/listitem_divider_line

    makeSimpleRow(QStringLiteral("hide_group"), QStringLiteral("Hide the button"),
                  QStringLiteral("quick_play_hide"), false); // @string/quick_play_hide

    auto *btn = new QPushButton(QStringLiteral("OK"), &dlg);
    QObject::connect(btn, &QPushButton::clicked, &dlg, &QDialog::accept);
    lay->addWidget(btn, 0, Qt::AlignRight);
    dlg.exec();
}

// google_drive_settings.xml (APK structure)
void showGoogleDriveDialog(QWidget *parent)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(QStringLiteral("Google Drive settings")); // @string/music_settings_google_drive_title
    auto *lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);
    auto addRow = [&](const QString &obj, const QString &t1, const QString &t2) {
        auto *row = new QWidget(&dlg);
        row->setObjectName(obj);
        row->setFixedHeight(dp(73)); // 73.0dip
        row->setStyleSheet(listSelectorStyle(obj)); // @drawable/list_selector
        auto *vl = new QVBoxLayout(row);
        vl->setContentsMargins(dp(16), dp(12), dp(16), dp(12)); // paddingStart 16.0dip
        auto *l1 = makeText(t1, kTitleText(), dp(16), row);
        l1->setObjectName(obj + QStringLiteral("_text1"));
        auto *l2 = makeText(t2, kSummaryText(), dp(14), row);
        l2->setObjectName(obj + QStringLiteral("_text2"));
        vl->addWidget(l1);
        vl->addWidget(l2);
        lay->addWidget(row);
    };
    addRow(QStringLiteral("preferred_download_connection_group"),
           QStringLiteral("Download songs using:"), // @string/music_settings_download_songs_title
           QStringLiteral("Wi-Fi only")); // default/subtitle shown in APK settings
    lay->addWidget(makeListDivider(&dlg)); // @layout/listitem_divider_line
    addRow(QStringLiteral("signin_signout_group"),
           QStringLiteral("Sign out"), // @string/music_settings_sign_out_title (state-dependent in APK)
           QStringLiteral(""));
    auto *btn = new QPushButton(QStringLiteral("OK"), &dlg);
    QObject::connect(btn, &QPushButton::clicked, &dlg, &QDialog::accept);
    lay->addWidget(btn, 0, Qt::AlignRight);
    dlg.exec();
}

// customize_my_library.xml - APK: RecyclerView fill_parent + DividerItemDecoration + ItemTouchHelper drag
void showCustomizeMyLibraryDialog(QWidget *parent)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(QStringLiteral("Customize My Library")); // @string/music_settings_customize_my_library
    auto *lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(dp(16), dp(16), dp(16), dp(16));
    // APK: RecyclerView id/recycler_view, LinearLayoutManager vertical, DividerItemDecoration.
    // Desktop ADAPTED: checkbox list (drag/reorder belum diimplementasi penuh).
    const QString tabs[] = {
        QStringLiteral("Songs"), QStringLiteral("Albums"), QStringLiteral("Artists"),
        QStringLiteral("Genres"), QStringLiteral("Playlists"), QStringLiteral("Folders"),
        QStringLiteral("Play queue"), QStringLiteral("Recently played")
    };
    for (const QString &tab : tabs) {
        auto *cb = new QCheckBox(tab, &dlg);
        cb->setChecked(true);
        cb->setStyleSheet(QStringLiteral("QCheckBox { color: %1; font-size: %2px; }").arg(kTitleText()).arg(dp(14)));
        lay->addWidget(cb);
    }
    auto *btn = new QPushButton(QStringLiteral("OK"), &dlg);
    QObject::connect(btn, &QPushButton::clicked, &dlg, &QDialog::accept);
    lay->addWidget(btn, 0, Qt::AlignRight);
    dlg.exec();
}

// settings_preferences.xml:18 ListPreference Theme
// APK wiring: UIUtils.isUseDarkTheme() reads KEY_PREF_THEME (default light).
void showThemeDialog(QWidget *parent)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(QStringLiteral("Set theme")); // @string/music_settings_theme_dialog_title
    auto *lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(dp(16), dp(16), dp(16), dp(16));
    const QString opts[] = {QStringLiteral("Light theme"), QStringLiteral("Dark theme")}; // @array/pref_theme_options
    QRadioButton *radios[2] = {nullptr, nullptr};
    QSettings settings;
    const bool darkNow = settings.value(QStringLiteral("theme/dark"), sony::isDarkTheme()).toBool();
    for (int i = 0; i < 2; ++i) {
        auto *r = new QRadioButton(opts[i], &dlg);
        radios[i] = r;
        r->setStyleSheet(QStringLiteral("QRadioButton { color: %1; font-size: %2px; }").arg(kTitleText()).arg(dp(14)));
        lay->addWidget(r);
    }
    radios[darkNow ? 1 : 0]->setChecked(true); // default @string/pref_theme_value_light
    auto *btn = new QPushButton(QStringLiteral("OK"), &dlg);
    QObject::connect(btn, &QPushButton::clicked, &dlg, [&]() {
        const bool dark = radios[1] && radios[1]->isChecked();
        settings.setValue(QStringLiteral("theme/dark"), dark);
        sony::setDarkTheme(dark); // padanan state theme aktif
        dlg.accept();
        // Minimal runtime apply: restart app so constructors re-read active theme tokens.
        const QString program = QCoreApplication::applicationFilePath();
        const QStringList args = QCoreApplication::arguments().mid(1);
        QProcess::startDetached(program, args);
        QCoreApplication::quit();
    });
    lay->addWidget(btn, 0, Qt::AlignRight);
    dlg.exec();
}

// dialog_progress.xml (B08-N10 traceability) - LoadingDialog.java:41 inflate
void showDialogProgress(QWidget *parent, const QString &status)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(QString());
    auto *lay = new QHBoxLayout(&dlg);
    lay->setContentsMargins(dp(24), dp(16), dp(24), dp(16)); // ?dialogPreferredPadding approx
    auto *pb = new QLabel(QStringLiteral("..."), &dlg); // ProgressBar placeholder
    pb->setObjectName(QStringLiteral("progress_bar"));
    lay->addWidget(pb);
    lay->addSpacing(dp(24));
    auto *txt = makeText(status, kTitleText(), dp(14), &dlg);
    txt->setObjectName(QStringLiteral("txt_status")); // dialog_progress.xml: @id/txt_status
    lay->addWidget(txt, 1);
    dlg.exec();
}

// input_dialog.xml (B08-N10 traceability)
void showInputDialog(QWidget *parent)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(QString());
    auto *lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(dp(24), dp(16), dp(24), dp(16)); // dialog_custom_layout_side_padding
    auto *edit = new QLineEdit(&dlg);
    edit->setObjectName(QStringLiteral("input_field")); // @id/input_field
    lay->addWidget(edit);
    auto *cb = new QCheckBox(&dlg);
    cb->setObjectName(QStringLiteral("online_checkbox")); // @id/online_checkbox
    cb->setVisible(false);
    lay->addWidget(cb);
    auto *btn = new QPushButton(QStringLiteral("OK"), &dlg);
    QObject::connect(btn, &QPushButton::clicked, &dlg, &QDialog::accept);
    lay->addWidget(btn, 0, Qt::AlignRight);
    dlg.exec();
}

// update_as_you_play_settings_layout.xml (B08-N13 traceability)
void showUpdateAsYouPlayDialog(QWidget *parent)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(QStringLiteral("Update as you play"));
    auto *lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(dp(18), dp(18), dp(18), dp(18)); // padding 18.0dip
    struct { const char *id; const char *text; } opts[] = {
        {"radio_button_off", "Off"}, // @string/update_as_you_play_setting_option_off
        {"radio_button_wifi", "Wi-Fi only"}, // @string/update_as_you_play_setting_option_wifi
        {"radio_button_all", "Wi-Fi or mobile data"}, // @string/update_as_you_play_setting_option_all
    };
    for (const auto &o : opts) {
        auto *r = new QRadioButton(QString::fromLatin1(o.text), &dlg);
        r->setObjectName(QString::fromLatin1(o.id));
        r->setStyleSheet(QStringLiteral("QRadioButton { color: %1; padding-left: 5px; }").arg(kTitleText()));
        lay->addWidget(r);
    }
    auto *btn = new QPushButton(QStringLiteral("OK"), &dlg);
    QObject::connect(btn, &QPushButton::clicked, &dlg, &QDialog::accept);
    lay->addWidget(btn, 0, Qt::AlignRight);
    dlg.exec();
}

} // namespace settings_detail

SettingsView::SettingsView(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("SettingsView"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_options = new QListWidget(this);
    m_options->setObjectName(QStringLiteral("settingsOptions"));
    m_options->setStyleSheet(QStringLiteral("QListWidget#settingsOptions { background: %1; border: 0; }").arg(settings_detail::kWindowBackground()));
    layout->addWidget(m_options);

    // settings_preferences.xml order
    buildMusicQualityCategory();
    buildGeneralCategory();
    buildCustomizeCategory();
    buildMusicInformationCategory();
    buildServiceSettingsCategory();
    buildAboutCategory();
    buildBetaCategory();
    buildAudaciousBackendCategory();
    wireClearAudioBehavior();

    // B08-N01/N12: klik item membuka dialog/panel (bukan inline semua).
    connect(m_options, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        auto *w = m_options->itemWidget(item);
        if (!w) return;
        const QString n = w->objectName();
        if (n == QStringLiteral("sleep_timer")) settings_detail::showSleepTimerDialog(this);
        else if (n == QStringLiteral("quick_play")) settings_detail::showQuickPlayDialog(this);
        else if (n == QStringLiteral("google_drive_settings")) settings_detail::showGoogleDriveDialog(this);
        else if (n == QStringLiteral("customize_my_library")) settings_detail::showCustomizeMyLibraryDialog(this);
        else if (n == QStringLiteral("pref_key_theme")) settings_detail::showThemeDialog(this);
        else if (n == QStringLiteral("pref_key_oss")) {
            QDialog dlg(this); dlg.setWindowTitle(QStringLiteral("Open source licenses"));
            auto *l=new QVBoxLayout(&dlg); l->addWidget(settings_detail::makeText(QStringLiteral("Open source licenses"),settings_detail::kTitleText(),settings_detail::dp(16),&dlg));
            auto *b=new QPushButton(QStringLiteral("OK"),&dlg); QObject::connect(b,&QPushButton::clicked,&dlg,&QDialog::accept); l->addWidget(b,0,Qt::AlignRight); dlg.exec();
        }
        else if (n == QStringLiteral("audacious_library_path")) {
            QDialog dlg(this); dlg.setWindowTitle(QStringLiteral("Library path"));
            auto *l=new QVBoxLayout(&dlg);
            const QString path = QStandardPaths::writableLocation(QStandardPaths::MusicLocation).isEmpty() ? QStringLiteral("~/Music") : QStandardPaths::writableLocation(QStandardPaths::MusicLocation);
            l->addWidget(settings_detail::makeText(path,settings_detail::kTitleText(),settings_detail::dp(16),&dlg));
            l->addWidget(settings_detail::makeText(QStringLiteral("Default scan folder (ADR-007)."),settings_detail::kSummaryText(),settings_detail::dp(14),&dlg));
            auto *b=new QPushButton(QStringLiteral("OK"),&dlg); QObject::connect(b,&QPushButton::clicked,&dlg,&QDialog::accept); l->addWidget(b,0,Qt::AlignRight); dlg.exec();
        }
        else if (n == QStringLiteral("audacious_rescan")) {
            emit rescanRequested();
            QDialog dlg(this); dlg.setWindowTitle(QStringLiteral("Rescan library"));
            auto *l=new QVBoxLayout(&dlg);
            l->addWidget(settings_detail::makeText(QStringLiteral("Rescan started (~/Music)."),settings_detail::kTitleText(),settings_detail::dp(16),&dlg));
            auto *b=new QPushButton(QStringLiteral("OK"),&dlg); QObject::connect(b,&QPushButton::clicked,&dlg,&QDialog::accept); l->addWidget(b,0,Qt::AlignRight); dlg.exec();
        }
    });
}

#ifdef SONY_MUSIC_HAVE_MPRIS
void SettingsView::setMprisController(MprisController *controller)
{
    if (!m_mprisWidget)
        return;
    m_mprisWidget->setController(controller);
    // Forward widget button clicks through MprisController request signals,
    // which MainWindow wires to PlaybackController (desktop adaptation).
    connect(m_mprisWidget, &MprisWidget::playRequested, controller, &MprisController::playRequested, Qt::UniqueConnection);
    connect(m_mprisWidget, &MprisWidget::pauseRequested, controller, &MprisController::pauseRequested, Qt::UniqueConnection);
    connect(m_mprisWidget, &MprisWidget::playPauseRequested, controller, &MprisController::playPauseRequested, Qt::UniqueConnection);
    connect(m_mprisWidget, &MprisWidget::stopRequested, controller, &MprisController::stopRequested, Qt::UniqueConnection);
    connect(m_mprisWidget, &MprisWidget::nextRequested, controller, &MprisController::nextRequested, Qt::UniqueConnection);
    connect(m_mprisWidget, &MprisWidget::previousRequested, controller, &MprisController::previousRequested, Qt::UniqueConnection);
}
#endif
