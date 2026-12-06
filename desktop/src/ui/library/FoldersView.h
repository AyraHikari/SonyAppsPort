#pragma once
#include <QWidget>
#include <QString>
#include <QVector>

class QListWidget;
class QListWidgetItem;
class LibraryModel;
class QLabel;

// BAG-3 (ADR-008): FoldersFragment (folders list) — minimal Step 1.
// APK: library/FoldersFragment.java + FoldersAdapter.java + res/layout/listitem_folder.xml
class FoldersView : public QWidget
{
    Q_OBJECT
public:
    explicit FoldersView(QWidget *parent = nullptr);
    void setModel(LibraryModel *model);
    bool handleBack();
    bool inFolderDetail() const { return m_inDetail; }
    QString currentFolderName() const { return m_currentFolderName; }

signals:
    void folderActivated(const QString &folderPath);
    void trackActivated(int sourceRow);

private slots:
    void refreshFromModel();

private:
    struct FolderEntry {
        QString name;
        QString path;
        QString pathDisplayName;
        QString artPath;
    };

    void rebuild();
    QVector<FolderEntry> buildFolders() const;
    void showFolderTracks(const QString &folderPath, const QString &folderName);

    LibraryModel *m_model = nullptr;
    QListWidget *m_list = nullptr;
    QLabel *m_empty = nullptr;
    bool m_inDetail = false;
    QString m_currentFolderPath;
    QString m_currentFolderName;
};
