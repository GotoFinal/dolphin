Disclaimer: This fork is part of my Linux/VR setup to make it usable compared to my old Windows setup. Most fixes are designed to only work for me and my setup and to integrate with my other forks. Use at your own risk and expect it to not work for your needs. A lot of code is AI slop mess. My goal is to clean it up, commit by commit, and push upstream so that hopefully one day I don't need to have half of KDE and the VR stack forked just to make the system usable.  
My setup: Fedora, KDE, Nvidia. VR: BSB2. Mostly default setups.  
You can find full details on my current VR setup here: https://github.com/GotoFinal/linux-vr-setup

## List of changes

All of them fix the same problem: with tens of thousands of files selected or on the clipboard, Dolphin froze for seconds on every selection change, every context menu and every Ctrl+C, and much longer for files on an SMB mount, where each per-file check is a round trip over the network. My KIO and Ark forks (https://github.com/GotoFinal/kio, https://github.com/GotoFinal/ark) fix the parts of the same problem that are in those projects.

- **Cache the selected items and what can be done with them.** On every selection change the main window, the action handler and the context menu each worked out on their own what can be done with the selection, which checks every item on disk, and the list of selected items was rebuilt for every caller. Selecting all of 22,000 files on a network mount froze the window for 13 s. The view now keeps the list and its capabilities and everyone asks the view. The cache is checked against the model's revision and the selected indexes on every access, so it can't go stale; the capabilities are only worked out again when something about the selected items changed.
- **Don't check the access rights of every item for the selection text.** Building the "22,000 Selected Files" text for the "Actions for ..." menu and the selection mode bar checked every item on disk, only to learn whether they are all files or all folders. The items already know that. Also drops a second, unused capabilities check.
- **Tell KFileItemActions about the selection only when it is needed.** Since service menu actions can have shortcuts, the selection was handed to KFileItemActions on every selection change, which looks up the MIME type of every item and reads files whose type isn't known yet. Selecting 55,000 local files spent most of its 2 s there. The selection is now passed only when such an action is about to run. Side effect: a shortcut now always acts on the active view's selection, not on whichever view changed its selection last.
- **Don't announce a selection that did not change.** The selection changed signal was emitted whenever the selected items got other indexes, for example when a file appeared in front of them, and each emission made the window, panels and status bar look at the whole selection again. In a big folder that keeps changing, everything selected meant a freeze per new file. It is now only emitted when the selected items are different.
- **Don't update a hidden selection mode bar.** Once selection mode had been used, its bar kept building a complete context menu for every selection change, also while it was hidden.
- **Only parse the cut URLs when they changed.** While files are cut, every clipboard change in every Dolphin window parsed all the URLs again (55,000 of them) and told every visible item to repaint, even when a clipboard manager only took the same content over. The parsed content is remembered, and items are only updated when the set of cut files changed.
- **Don't export huge selections to the documents portal.** Cut, copy and drag export the files to the XDG Documents Portal so sandboxed (Flatpak) apps can open them. That runs on the GUI thread: for 50,000 files a Ctrl+C made 50,000 `lstat()` and `open()` calls and over 3,000 D-Bus calls. The export is now skipped above 1,000 files. Copy and paste of any number of files works as before; only pasting more than 1,000 files into a sandboxed app that can't access them itself no longer works. Still looking for a better solution here. 
- **Read the `.hidden` file once, not once per item.** The Hide/Unhide plugin (off by default) read and parsed the folder's `.hidden` file once per selected item to build the menu, and rewrote it once per item when used.

---

# Dolphin

Dolphin is KDE's file manager that lets you navigate and browse the contents of your hard drives, USB sticks, SD cards, and more. Creating, moving, or deleting files and folders is simple and fast. See more information [on Dolphin's homepage](https://apps.kde.org/dolphin/).

![Screenshot](https://cdn.kde.org/screenshots/dolphin/dolphin.png)

## User Documentation

See https://userbase.kde.org/Special:myLanguage/Dolphin.

## Contributing

Like other projects in the KDE ecosystem, contributions are welcome from all. This repository is managed in [KDE Invent](https://invent.kde.org/system/dolphin), our GitLab instance.

* Want to contribute code? See the [GitLab wiki page](https://community.kde.org/Infrastructure/GitLab) for a tutorial on how to send a merge request.
* Reporting a bug? Please submit it on the [KDE Bugtracking System](https://bugs.kde.org/enter_bug.cgi?format=guided&product=dolphin). Please do not use the Issues
tab to report bugs.
* Is there a part of Dolphin that's not translated? See the [Getting Involved in Translation wiki page](https://community.kde.org/Get_Involved/translation) to see how
you can help translate!

If you get stuck or need help with anything at all, head over to the [KDE New Contributors room](https://go.kde.org/matrix/#/#kde-welcome:kde.org) on Matrix. For questions about Dolphin, please ask in the [KDE File Management room](https://go.kde.org/matrix/#/#kde-fm:kde.org). See [Matrix](https://community.kde.org/Matrix) for more details.

## Development Philosophy

Dolphin is a file manager focusing on usability. When reading the term Usability people often assume that the focus is on newbies and only basic features are offered. This is not the case; Dolphin is quite full-featured, but the features are carefully chosen so as to not impede any of the users in the target user groups.

### Target User Groups

Focusing on usability means that features are discoverable and efficient to use. The feature set is defined indirectly by the target user group of Dolphin:

- **Lisa**: Lisa has been familiar with computers for 10 years. From her job, she has experience with Word, Excel and Outlook. At home she mainly uses the computer for browsing the web and writing e-mails. She requires a file manager for managing photos from the camera, documents she gets via e-mail, or PDFs she downloads with a browser. Lisa knows concepts like folders and a file hierarchy, but she is not familiar with the file hierarchy of Linux.

- **Simon**: Simon has been a developer at a software company for 8 years. At home he uses a file manager to maintain his large collection of photos and music. Additionally he owns a small homepage and needs to transfer updated files on the FTP server. Moving and copying files are regular tasks in Simon's workflow.

Not part of the target user group of Dolphin are Fred and Jeff:

- **Fred**: Fred is 75 years old and is able to write e-mails and browsing the web. He is not familiar with file hierarchies and stores all his documents on the desktop.

- **Jeff**: Jeff is Linux-freak since the age of 16 a few years ago. He is a developer and in his spare time he acts as administrator for a small company. Jeff has two monitors to keep the overview about his huge number of opened applications.

This does not mean that Fred or Jeff cannot work with Dolphin. But there might be features and concepts of Dolphin that overburden Fred. Also Jeff might miss some features which are a must-have for his daily work. This is acceptable; there are other tools that cater specifically to their needs.

### Non-Intrusive Features

Before a feature is added in Dolphin, check whether the feature is mandatory for the target user group. If this is not the case, then this does not mean that the feature cannot be added; first it must be clarified whether the feature might be non-intrusive, so that it adds value for users outside the primary target user group of Dolphin. The term "non-intrusive" is mainly related to the user interface. A feature that adds a lot of clutter to the main menu, context menus or toolbar might harm the target user group. In this case the feature should not be added.

A good example of a feature that is non-intrusive is the embedded terminal in Dolphin. It only requires one entry inside a sub-menu, but adds great value for Jeff, who is not part of the target user group.

### Options

Options are mandatory as the "average Joe" user does not exist. Still it is not the goal of Dolphin to offer options for all kind of things. Again the focus is on the possible needs of the target user group. Each additional option makes it harder finding other options, so the same rules for features are applied to options too.
