/*
 * SPDX-FileCopyrightText: 2026 GotoFinal <bart.mazur@gotofinal.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "kitemviews/private/kfileitemclipboard.h"

#include <QApplication>
#include <QClipboard>
#include <QMimeData>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

class KFileItemClipboardTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void testCutItems();

private:
    /** Puts \a urls into the clipboard like cutting (\a cut is true) or copying them does. */
    static void setClipboardUrls(const QList<QUrl> &urls, bool cut);
};

void KFileItemClipboardTest::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
}

void KFileItemClipboardTest::setClipboardUrls(const QList<QUrl> &urls, bool cut)
{
    auto mimeData = new QMimeData();
    mimeData->setUrls(urls);
    mimeData->setData(QStringLiteral("application/x-kde-cutselection"), cut ? QByteArrayLiteral("1") : QByteArrayLiteral("0"));
    QApplication::clipboard()->setMimeData(mimeData);
}

void KFileItemClipboardTest::testCutItems()
{
    const QUrl a = QUrl::fromLocalFile(QStringLiteral("/tmp/kfileitemclipboardtest/a"));
    const QUrl b = QUrl::fromLocalFile(QStringLiteral("/tmp/kfileitemclipboardtest/b"));
    const QUrl c = QUrl::fromLocalFile(QStringLiteral("/tmp/kfileitemclipboardtest/c"));

    QApplication::clipboard()->clear();
    KFileItemClipboard *clipboard = KFileItemClipboard::instance();
    QSignalSpy clipboardChangedSpy(QApplication::clipboard(), &QClipboard::dataChanged);
    QSignalSpy cutItemsChangedSpy(clipboard, &KFileItemClipboard::cutItemsChanged);
    QVERIFY(clipboard->cutItems().isEmpty());

    // Copied items are not cut.
    setClipboardUrls({a, b}, false);
    QCOMPARE(clipboardChangedSpy.count(), 1);
    QCOMPARE(cutItemsChangedSpy.count(), 0);
    QVERIFY(!clipboard->isCut(a));

    // Items are cut.
    setClipboardUrls({a, b}, true);
    QCOMPARE(clipboardChangedSpy.count(), 2);
    QCOMPARE(cutItemsChangedSpy.count(), 1);
    QVERIFY(clipboard->isCut(a));
    QVERIFY(clipboard->isCut(b));
    QVERIFY(!clipboard->isCut(c));

    // The clipboard changes, but the same items are still cut: nothing is announced.
    setClipboardUrls({a, b}, true);
    QCOMPARE(clipboardChangedSpy.count(), 3);
    QCOMPARE(cutItemsChangedSpy.count(), 1);
    QVERIFY(clipboard->isCut(a));
    QVERIFY(clipboard->isCut(b));

    // The same items in another order are the same cut items.
    setClipboardUrls({b, a}, true);
    QCOMPARE(clipboardChangedSpy.count(), 4);
    QCOMPARE(cutItemsChangedSpy.count(), 1);
    QVERIFY(clipboard->isCut(a));
    QVERIFY(clipboard->isCut(b));

    // Other items are cut.
    setClipboardUrls({b, c}, true);
    QCOMPARE(cutItemsChangedSpy.count(), 2);
    QVERIFY(!clipboard->isCut(a));
    QVERIFY(clipboard->isCut(b));
    QVERIFY(clipboard->isCut(c));

    // The cut items are copied instead.
    setClipboardUrls({b, c}, false);
    QCOMPARE(cutItemsChangedSpy.count(), 3);
    QVERIFY(!clipboard->isCut(b));
    QVERIFY(!clipboard->isCut(c));

    // Nothing is cut and that stays so, whatever is in the clipboard.
    setClipboardUrls({a}, false);
    QApplication::clipboard()->setText(QStringLiteral("text"));
    QApplication::clipboard()->clear();
    QCOMPARE(cutItemsChangedSpy.count(), 3);

    // The items that were cut before the clipboard got other contents are cut again.
    setClipboardUrls({b, c}, true);
    QCOMPARE(cutItemsChangedSpy.count(), 4);
    QVERIFY(clipboard->isCut(b));
    QVERIFY(clipboard->isCut(c));

    // The clipboard gets other contents while items are cut.
    QApplication::clipboard()->setText(QStringLiteral("text"));
    QCOMPARE(cutItemsChangedSpy.count(), 5);
    QVERIFY(clipboard->cutItems().isEmpty());
}

QTEST_MAIN(KFileItemClipboardTest)

#include "kfileitemclipboardtest.moc"
