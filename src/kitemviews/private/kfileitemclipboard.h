/*
 * SPDX-FileCopyrightText: 2011 Peter Penz <peter.penz19@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef KFILEITEMCLIPBOARD_H
#define KFILEITEMCLIPBOARD_H

#include "dolphin_export.h"

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QSet>
#include <QUrl>

/**
 * @brief Wrapper for QClipboard to provide fast access for checking
 *        whether a KFileItem has been clipped.
 */
class DOLPHIN_EXPORT KFileItemClipboard : public QObject
{
    Q_OBJECT

public:
    static KFileItemClipboard *instance();

    bool isCut(const QUrl &url) const;

    QList<QUrl> cutItems() const;

Q_SIGNALS:
    /**
     * Is emitted when other items are cut than before, i.e. when isCut()
     * returns something else for at least one URL.
     */
    void cutItemsChanged();

protected:
    ~KFileItemClipboard() override;

private Q_SLOTS:
    void updateCutItems();

private:
    KFileItemClipboard();

    void setCutItems(const QSet<QUrl> &cutItems);

    QSet<QUrl> m_cutItems;
    /// The clipboard data m_cutItems has been parsed from. Empty if nothing is cut.
    QList<QByteArray> m_cutData;

    friend class KFileItemClipboardSingleton;
};

#endif
