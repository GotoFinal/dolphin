/*
 * SPDX-FileCopyrightText: 2026 Albert Mkhitaryan <mkhalbert@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include <servicemenushortcutmanager.h>

#include <KActionCategory>
#include <KActionCollection>
#include <KDesktopFileAction>
#include <KFileItemActions>
#include <KLocalizedString>
#include <KXMLGUIClient>
#include <KXMLGUIFactory>

#include <QAction>
#include <QDomDocument>
#include <QFileInfo>
#include <QHash>
#include <QKeySequence>

static constexpr QLatin1String serviceMenuNamePrefix("servicemenu_");

namespace
{
// Snapshots user-assigned shortcuts so they survive the delete/addAction
// cycle below: KActionCollection does not transfer shortcuts to replacement
// actions (see addAction() docs), so without this every refresh (e.g. after
// applying the context menu settings) would silently drop them from memory.
QHash<QString, QList<QKeySequence>> takeActionShortcuts(KActionCollection *collection, const QStringList &names)
{
    QHash<QString, QList<QKeySequence>> shortcuts;
    for (const QString &name : names) {
        if (QAction *action = collection->action(name)) {
            if (!action->shortcuts().isEmpty()) {
                shortcuts.insert(name, action->shortcuts());
            }
        }
    }
    return shortcuts;
}
}

ServiceMenuShortcutManager::ServiceMenuShortcutManager(KActionCollection *actionCollection, QObject *parent)
    : QObject(parent)
    , m_actionCollection(actionCollection)
    , m_category(new KActionCategory(i18nc("@title:group", "Context Menu Actions"), actionCollection))
{
}

void ServiceMenuShortcutManager::refresh(KFileItemActions *fileItemActions)
{
    if (!fileItemActions) {
        return;
    }
    const auto keptShortcuts = takeActionShortcuts(m_actionCollection, m_actionNames);
    // The registered actions are ours, see below. Deleting them removes them from the collection.
    for (const QString &name : std::as_const(m_actionNames)) {
        delete m_actionCollection->action(name);
    }
    m_actionNames.clear();

    // Get action->execution mapping from KIO
    const QList<QAction *> actions = fileItemActions->createServiceMenuActions();

    for (QAction *action : actions) {
        const auto desktopAction = action->data().value<KDesktopFileAction>();
        const QString fileName = QFileInfo(desktopAction.desktopFilePath()).fileName();
        const QString name = serviceMenuNamePrefix + fileName + QLatin1String("::") + desktopAction.actionsKey();

        // The actions of KFileItemActions are not registered themselves: nothing could
        // then run before KFileItemActions reacts to the trigger, and it has to be told
        // what is selected first. The actions are owned by KFileItemActions and are
        // deleted when createServiceMenuActions() is called again or when it is destroyed.
        auto forwardingAction = new QAction(action->icon(), action->text(), this);
        connect(forwardingAction, &QAction::triggered, action, [this, action]() {
            Q_EMIT aboutToTrigger();
            action->trigger();
        });
        m_category->addAction(name, forwardingAction);
        if (keptShortcuts.contains(name)) {
            forwardingAction->setShortcuts(keptShortcuts.value(name));
        }
        m_actionNames.append(name);
    }
}

void ServiceMenuShortcutManager::cleanupStaleShortcuts(KXMLGUIClient *client)
{
    const QString file = client->localXMLFile();
    if (file.isEmpty()) {
        return;
    }

    const QString xml = KXMLGUIFactory::readConfigFile(file, client->componentName());
    if (xml.isEmpty()) {
        return;
    }

    QDomDocument doc;
    doc.setContent(xml);
    QDomElement actionPropElement = KXMLGUIFactory::actionPropertiesElement(doc);

    bool modified = false;
    for (QDomElement e = actionPropElement.firstChildElement(); !e.isNull();) {
        QDomElement next = e.nextSiblingElement();
        const QString name = e.attribute(QStringLiteral("name"));
        if (name.startsWith(serviceMenuNamePrefix) && !m_actionNames.contains(name)) {
            actionPropElement.removeChild(e);
            modified = true;
        }
        e = next;
    }

    if (modified) {
        KXMLGUIFactory::saveConfigFile(doc, file, client->componentName());
    }
}