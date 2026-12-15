// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "helptopics.h"

#include <QDialog>
#include <QList>
#include <QUrl>

#include <functional>

class QDialogButtonBox;
class QPushButton;
class QTextBrowser;

/**
 * Shows a topic of the installed user documentation, at its section. Links
 * to other installed documents open in the viewer; links to anything else
 * open in the browser only when clicked. When the documentation isn't
 * installed, the viewer says so and offers the online documentation instead.
 */
class HelpViewer : public QDialog
{
    Q_OBJECT

public:
    explicit HelpViewer(QWidget *parent = nullptr);

    /**
     * Shows @p topic in the help viewer of @p parent's window, which is made
     * when the window has none, and returns it.
     */
    static HelpViewer *open(QWidget *parent, const HelpTopics::Topic &topic);

    /**
     * Adds a Help button to @p buttons that opens @p topic, on the standard
     * help key that the user chose in Plasma.
     */
    static QPushButton *addHelpButton(QDialogButtonBox *buttons, const HelpTopics::Topic &topic);

    /// Gives @p button the user's standard help key, unless it has a key.
    static void useHelpShortcut(QPushButton *button);

    /// Shows @p topic, remembering the current one for Back.
    void showTopic(const HelpTopics::Topic &topic);

    HelpTopics::Topic topic() const;

    /// Whether the viewer explains that the current topic isn't installed.
    bool isShowingMissingHelp() const;

    QTextBrowser *browser() const;

    /// Replaces how the viewer opens addresses outside the installed help.
    void setUrlOpener(std::function<void(const QUrl &)> opener);

    /// Follows @p link as clicking it in the viewer does.
    void followLink(const QUrl &link);

private:
    void load(const HelpTopics::Topic &topic);
    void showMissingHelp(const HelpTopics::Topic &topic);
    void scrollToSection(const QString &section);
    void goBack();

    QTextBrowser *m_browser;
    QPushButton *m_back;
    HelpTopics::Topic m_topic;
    QList<HelpTopics::Topic> m_history;
    bool m_missing = false;
    std::function<void(const QUrl &)> m_openUrl;
};
