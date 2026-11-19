/*
 * SPDX-FileCopyrightText: 2011 Peter Penz <peter.penz19@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "kfileitemclipboard.h"

#include <KUrlMimeData>

#include <QApplication>
#include <QClipboard>
#include <QMimeData>

class KFileItemClipboardSingleton
{
public:
    KFileItemClipboard instance;
};
Q_GLOBAL_STATIC(KFileItemClipboardSingleton, s_KFileItemClipboard)

KFileItemClipboard *KFileItemClipboard::instance()
{
    return &s_KFileItemClipboard->instance;
}

bool KFileItemClipboard::isCut(const QUrl &url) const
{
    return m_cutItems.contains(url);
}

QList<QUrl> KFileItemClipboard::cutItems() const
{
    return m_cutItems.values();
}

KFileItemClipboard::~KFileItemClipboard() = default;

void KFileItemClipboard::updateCutItems()
{
    const QMimeData *mimeData = QApplication::clipboard()->mimeData();

    // mimeData can be 0 according to https://bugs.kde.org/show_bug.cgi?id=335053
    bool isCutSelection = false;
    if (mimeData) {
        const QByteArray data = mimeData->data(QStringLiteral("application/x-kde-cutselection"));
        isCutSelection = (!data.isEmpty() && data.at(0) == QLatin1Char('1'));
    }

    if (!isCutSelection) {
        // Nothing is cut, which is all there is to know. The URLs of the clipboard, if it
        // has any, do not matter and are not looked at.
        m_cutData.clear();
        setCutItems(QSet<QUrl>());
        return;
    }

    // The clipboard is announced as changed more often than its contents change, and every Dolphin
    // window of every process is told so. Parsing the URLs of many thousand cut files takes a while
    // (and can involve asking the documents portal for them), so it is only done if the data which
    // KUrlMimeData::urlsFromMimeData() reads them from is not the data that was parsed last.
    const QList<QByteArray> cutData{mimeData->data(QStringLiteral("text/uri-list")),
                                    mimeData->data(QStringLiteral("application/x-kde4-urilist")),
                                    mimeData->data(QStringLiteral("application/vnd.portal.filetransfer"))};
    if (cutData == m_cutData) {
        return;
    }
    m_cutData = cutData;

    const auto urlsFromMimeData = KUrlMimeData::urlsFromMimeData(mimeData);
    setCutItems(QSet<QUrl>(urlsFromMimeData.constBegin(), urlsFromMimeData.constEnd()));
}

void KFileItemClipboard::setCutItems(const QSet<QUrl> &cutItems)
{
    if (m_cutItems == cutItems) {
        return;
    }
    m_cutItems = cutItems;
    Q_EMIT cutItemsChanged();
}

KFileItemClipboard::KFileItemClipboard()
    : QObject(nullptr)
    , m_cutItems()
{
    updateCutItems();

    connect(QApplication::clipboard(), &QClipboard::dataChanged, this, &KFileItemClipboard::updateCutItems);
}

#include "moc_kfileitemclipboard.cpp"
