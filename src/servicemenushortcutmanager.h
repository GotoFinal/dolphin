/*
 * SPDX-FileCopyrightText: 2026 Albert Mkhitaryan <mkhalbert@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef SERVICEMENUSHORTCUTMANAGER_H
#define SERVICEMENUSHORTCUTMANAGER_H

#include <QObject>
#include <QStringList>

class KActionCategory;
class KActionCollection;
class KFileItemActions;
class KXMLGUIClient;

/**
 * @brief Registers service menu actions with KActionCollection for keyboard shortcuts.
 *
 * This lightweight manager bridges KIO's service menu actions with Dolphin's
 * shortcut system. Actions are obtained from KFileItemActions and an action
 * that forwards to each of them is registered with the action collection.
 * Execution is handled entirely by KFileItemActions.
 *
 * KFileItemActions runs a service menu action on the items it was last told
 * about. Telling it about every selection change would be expensive for big
 * selections, so aboutToTrigger() is emitted right before an action is run
 * instead: that is the moment to tell it about the current selection.
 */
class ServiceMenuShortcutManager : public QObject
{
    Q_OBJECT

public:
    explicit ServiceMenuShortcutManager(KActionCollection *actionCollection, QObject *parent = nullptr);

    void refresh(KFileItemActions *fileItemaActions);
    void cleanupStaleShortcuts(KXMLGUIClient *client);

Q_SIGNALS:
    /**
     * Is emitted before a service menu action is run because of its shortcut
     * (or by anything else that triggers the action of the action collection).
     */
    void aboutToTrigger();

private:
    KActionCollection *m_actionCollection;
    KActionCategory *m_category;
    QStringList m_actionNames;
};

#endif // SERVICEMENUSHORTCUTMANAGER_H
