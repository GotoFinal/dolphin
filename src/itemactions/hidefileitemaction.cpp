/*
 * SPDX-FileCopyrightText: 2025 Kostiantyn Korchuhanov <kostiantyn.korchanov@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "hidefileitemaction.h"
#include "../dolphindebug.h"

#ifdef QT_DBUS_LIB
#include <KDirNotify>
#endif
#include <KConfigGroup>
#include <KFileItem>
#include <KFileItemListProperties>
#include <KLocalizedString>
#include <KPluginFactory>
#include <KSharedConfig>

#include <QAction>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QTextStream>
#include <QUrl>

K_PLUGIN_CLASS_WITH_JSON(HideFileItemAction, "hidefileitemaction.json");

HideFileItemAction::HideFileItemAction(QObject *parent)
    : KAbstractFileItemActionPlugin(parent)
{
}

static bool pluginIsEnabled()
{
    KConfigGroup showGroup(KSharedConfig::openConfig(QStringLiteral("kservicemenurc")), QStringLiteral("Show"));
    return showGroup.readEntry(QStringLiteral("hidefileitemaction"), false);
}

static QStringList readHiddenFileEntries(const QString &hiddenPath)
{
    QStringList entriesNames;
    QFile readHiddenFile(hiddenPath);
    if (readHiddenFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&readHiddenFile);
        while (!in.atEnd()) {
            entriesNames.append(in.readLine());
        }
    }
    return entriesNames;
}

static void writeHiddenFileEntries(const QString &hiddenPath, const QStringList &entriesNames)
{
    QFile writeHiddenFile(hiddenPath);
    if (writeHiddenFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        QTextStream out(&writeHiddenFile);
        out << entriesNames.join("\n");
    }
}

QList<QAction *> HideFileItemAction::actions(const KFileItemListProperties &fileItemInfos, QWidget *parentWidget)
{
    if (!pluginIsEnabled()) {
        return {};
    }
    const KFileItemList selectedItems = fileItemInfos.items();
    if (selectedItems.isEmpty()) {
        return {};
    }

    const QUrl parentFileUrl = selectedItems.first().url().adjusted(QUrl::RemoveFilename);
    const QString parentFilePath = parentFileUrl.toLocalFile();
    const QString hiddenFilePath = QDir(parentFilePath).filePath(".hidden");

    for (const KFileItem &item : selectedItems) {
        if (item.url().adjusted(QUrl::RemoveFilename).toLocalFile() != parentFilePath) {
            return {};
        }
    }

    QFileInfo parentFileInfo(parentFilePath);
    QFileInfo hiddenFileInfo(hiddenFilePath);
    const bool canWrite = parentFileInfo.isWritable() && (!hiddenFileInfo.exists() || hiddenFileInfo.isWritable());

    QAction *hideFolder = new QAction(i18nc("@action:inmenu", "Hide"), parentWidget);
    hideFolder->setIcon(QIcon::fromTheme("hide_table_row"));
    hideFolder->setEnabled(canWrite);

    // The .hidden file is only read and written once for all selected items, and not once for every item.
    connect(hideFolder, &QAction::triggered, this, [selectedItems, hiddenFilePath, parentFilePath]() {
        QStringList entriesNames = readHiddenFileEntries(hiddenFilePath);
        QSet<QString> hiddenNames(entriesNames.cbegin(), entriesNames.cend());
        const qsizetype hiddenCount = entriesNames.count();
        for (const KFileItem &item : selectedItems) {
            const QString fileName = item.name();
            if (fileName == QLatin1String(".hidden") || hiddenNames.contains(fileName)) {
                continue;
            }
            hiddenNames.insert(fileName);
            entriesNames.append(fileName);
        }
        if (entriesNames.count() == hiddenCount) {
            return;
        }
        writeHiddenFileEntries(hiddenFilePath, entriesNames);

#ifdef QT_DBUS_LIB
        org::kde::KDirNotify::emitFilesChanged({QUrl::fromLocalFile(parentFilePath)});
#endif
    });

    QAction *unhideFolder = new QAction(i18nc("@action:inmenu", "Unhide"), parentWidget);
    unhideFolder->setIcon(QIcon::fromTheme("view-visible"));
    unhideFolder->setEnabled(canWrite);

    connect(unhideFolder, &QAction::triggered, this, [selectedItems, hiddenFilePath, parentFilePath]() {
        QSet<QString> namesToUnhide;
        for (const KFileItem &item : selectedItems) {
            if (item.name() != QLatin1String(".hidden")) {
                namesToUnhide.insert(item.name());
            }
        }
        if (namesToUnhide.isEmpty()) {
            return;
        }
        QStringList entriesNames = readHiddenFileEntries(hiddenFilePath);
        entriesNames.removeIf([&namesToUnhide](const QString &name) {
            return namesToUnhide.contains(name);
        });
        writeHiddenFileEntries(hiddenFilePath, entriesNames);

#ifdef QT_DBUS_LIB
        org::kde::KDirNotify::emitFilesChanged({QUrl::fromLocalFile(parentFilePath)});
#endif
    });

    // All selected items are in the same folder (see above), so there is only one .hidden file to look at.
    const QStringList hiddenEntries = readHiddenFileEntries(hiddenFilePath);
    const QSet<QString> hiddenNames(hiddenEntries.cbegin(), hiddenEntries.cend());
    bool anyFileHidden = false;
    bool anyFileVisible = false;
    for (const KFileItem &item : selectedItems) {
        if (hiddenNames.contains(item.name())) {
            anyFileHidden = true;
        } else {
            anyFileVisible = true;
        }
        if (anyFileHidden && anyFileVisible) {
            break;
        }
    }
    if (anyFileHidden && anyFileVisible) {
        return {hideFolder, unhideFolder};
    }
    if (anyFileVisible) {
        return {hideFolder};
    }
    return {unhideFolder};
}

#include "hidefileitemaction.moc"
#include "moc_hidefileitemaction.cpp"
