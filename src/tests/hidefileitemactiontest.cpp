/*
 * SPDX-FileCopyrightText: 2026 GotoFinal <bart.mazur@gotofinal.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "testdir.h"

#include <KAbstractFileItemActionPlugin>
#include <KConfigGroup>
#include <KFileItem>
#include <KFileItemListProperties>
#include <KPluginFactory>
#include <KSharedConfig>

#include <QAction>
#include <QPluginLoader>
#include <QStandardPaths>
#include <QTest>

class HideFileItemActionTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void testHideAndUnhide();

private:
    /** @return The lines of the .hidden file in \a dir. */
    static QStringList hiddenEntries(const TestDir &dir);

    /** @return The action with the icon \a iconName the plugin offers for the files \a names in \a dir. */
    QAction *action(const TestDir &dir, const QStringList &names, const QString &iconName, int expectedActionCount);

    KAbstractFileItemActionPlugin *m_plugin = nullptr;
};

void HideFileItemActionTest::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);

    // The plugin is disabled by default.
    KConfigGroup showGroup(KSharedConfig::openConfig(QStringLiteral("kservicemenurc")), QStringLiteral("Show"));
    showGroup.writeEntry(QStringLiteral("hidefileitemaction"), true);
    showGroup.sync();

    QPluginLoader loader(QStringLiteral(HIDEFILEITEMACTION_PLUGIN_PATH));
    auto factory = qobject_cast<KPluginFactory *>(loader.instance());
    QVERIFY2(factory, qPrintable(loader.errorString()));
    m_plugin = factory->create<KAbstractFileItemActionPlugin>(this);
    QVERIFY(m_plugin);
}

QStringList HideFileItemActionTest::hiddenEntries(const TestDir &dir)
{
    QFile file(dir.path() + QStringLiteral("/.hidden"));
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
}

QAction *HideFileItemActionTest::action(const TestDir &dir, const QStringList &names, const QString &iconName, int expectedActionCount)
{
    KFileItemList items;
    for (const QString &name : names) {
        items << KFileItem(QUrl::fromLocalFile(dir.path() + QLatin1Char('/') + name));
    }
    const QList<QAction *> actions = m_plugin->actions(KFileItemListProperties(items), nullptr);
    if (actions.count() != expectedActionCount) {
        qWarning() << "Expected" << expectedActionCount << "actions, got" << actions.count();
        return nullptr;
    }
    for (QAction *action : actions) {
        if (action->icon().name() == iconName) {
            return action;
        }
    }
    return nullptr;
}

void HideFileItemActionTest::testHideAndUnhide()
{
    const QString hide = QStringLiteral("hide_table_row");
    const QString unhide = QStringLiteral("view-visible");

    TestDir dir;
    dir.createFiles({"a", "b", "c", "d"});

    // Nothing is hidden: the items can only be hidden.
    QAction *hideAction = action(dir, {"a", "b"}, hide, 1);
    QVERIFY(hideAction);
    hideAction->trigger();
    QCOMPARE(hiddenEntries(dir), QStringList({"a", "b"}));

    // Hidden and visible items are selected: both actions are offered.
    hideAction = action(dir, {"b", "c"}, hide, 2);
    QVERIFY(hideAction);
    QVERIFY(action(dir, {"b", "c"}, unhide, 2));
    // Hiding only adds what is not hidden yet.
    hideAction->trigger();
    QCOMPARE(hiddenEntries(dir), QStringList({"a", "b", "c"}));

    // Only hidden items are selected: they can only be unhidden.
    QAction *unhideAction = action(dir, {"a", "c"}, unhide, 1);
    QVERIFY(unhideAction);
    unhideAction->trigger();
    QCOMPARE(hiddenEntries(dir), QStringList({"b"}));

    // Unhiding items that are not hidden leaves the others alone.
    unhideAction = action(dir, {"b", "d"}, unhide, 2);
    QVERIFY(unhideAction);
    unhideAction->trigger();
    QCOMPARE(hiddenEntries(dir), QStringList());
}

QTEST_MAIN(HideFileItemActionTest)

#include "hidefileitemactiontest.moc"
