// SPDX-License-Identifier: GPL-3.0-or-later

#include "helpviewer.h"

#include <KLocalizedString>
#include <KStandardShortcut>

#include <QAbstractTextDocumentLayout>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QPushButton>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextBrowser>
#include <QVBoxLayout>

namespace
{
/// The widest an image is shown, in logical pixels, so screenshots fit the reading width.
constexpr int MaxImageWidth = 640;

/// Shows the help, loading only the images installed with it and nothing from the network.
class HelpBrowser : public QTextBrowser
{
public:
    using QTextBrowser::QTextBrowser;

    QVariant loadResource(int type, const QUrl &url) override
    {
        if (type != QTextDocument::ImageResource) {
            return {};
        }
        const QString root = HelpTopics::installedRoot();
        const QString path = url.isLocalFile() ? QFileInfo(url.toLocalFile()).canonicalFilePath() : QString();
        QImage image;
        if (!root.isEmpty() && !path.isEmpty() && path.startsWith(QFileInfo(root).canonicalFilePath() + QLatin1Char('/')) && image.load(path)) {
            return image.width() > MaxImageWidth ? image.scaledToWidth(MaxImageWidth, Qt::SmoothTransformation) : image;
        }
        QImage blank(1, 1, QImage::Format_ARGB32);
        blank.fill(Qt::transparent);
        return blank;
    }
};

bool isExternal(const QUrl &url)
{
    return !url.scheme().isEmpty();
}
}

HelpViewer::HelpViewer(QWidget *parent)
    : QDialog(parent)
    , m_browser(new HelpBrowser(this))
    , m_openUrl([](const QUrl &url) {
        QDesktopServices::openUrl(url);
    })
{
    setWindowTitle(i18nc("@title:window", "Plasma Opus Help"));
    m_browser->setOpenLinks(false);
    m_browser->setOpenExternalLinks(false);
    m_browser->setAccessibleName(i18nc("@info:whatsthis", "Help"));
    connect(m_browser, &QTextBrowser::anchorClicked, this, &HelpViewer::followLink);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    m_back = buttons->addButton(i18nc("@action:button", "Back"), QDialogButtonBox::ActionRole);
    m_back->setObjectName(QStringLiteral("helpBack"));
    m_back->setIcon(QIcon::fromTheme(QStringLiteral("go-previous")));
    m_back->setToolTip(i18nc("@info:tooltip", "Return to the help shown before this topic"));
    m_back->setEnabled(false);
    connect(m_back, &QPushButton::clicked, this, &HelpViewer::goBack);
    QPushButton *online = buttons->addButton(i18nc("@action:button", "Open Online"), QDialogButtonBox::ActionRole);
    online->setIcon(QIcon::fromTheme(QStringLiteral("internet-services")));
    online->setToolTip(i18nc("@info:tooltip", "Open this topic of the documentation on the project's website in the web browser"));
    connect(online, &QPushButton::clicked, this, [this] {
        m_openUrl(HelpTopics::onlineUrl(m_topic));
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(m_browser, 1);
    layout->addWidget(buttons);
    resize(760, 640);
}

HelpViewer *HelpViewer::open(QWidget *parent, const HelpTopics::Topic &topic)
{
    QWidget *window = parent ? parent->window() : nullptr;
    HelpViewer *viewer = window ? window->findChild<HelpViewer *>(QString(), Qt::FindDirectChildrenOnly) : nullptr;
    if (!viewer) {
        viewer = new HelpViewer(window);
        viewer->setAttribute(Qt::WA_DeleteOnClose);
    }
    viewer->showTopic(topic);
    viewer->show();
    viewer->raise();
    viewer->activateWindow();
    return viewer;
}

QPushButton *HelpViewer::addHelpButton(QDialogButtonBox *buttons, const HelpTopics::Topic &topic)
{
    QPushButton *help = buttons->addButton(QDialogButtonBox::Help);
    help->setToolTip(i18nc("@info:tooltip", "Open the help for this dialog"));
    useHelpShortcut(help);
    connect(buttons, &QDialogButtonBox::helpRequested, buttons, [buttons, topic] {
        open(buttons, topic);
    });
    return help;
}

void HelpViewer::useHelpShortcut(QPushButton *button)
{
    if (!button || !button->shortcut().isEmpty()) {
        return;
    }
    const QList<QKeySequence> keys = KStandardShortcut::shortcut(KStandardShortcut::Help);
    for (const QKeySequence &key : keys) {
        if (!key.isEmpty()) {
            button->setShortcut(key);
            return;
        }
    }
}

void HelpViewer::showTopic(const HelpTopics::Topic &topic)
{
    if (!m_topic.document.isEmpty() && !(m_topic == topic)) {
        m_history.append(m_topic);
    }
    load(topic);
}

HelpTopics::Topic HelpViewer::topic() const
{
    return m_topic;
}

bool HelpViewer::isShowingMissingHelp() const
{
    return m_missing;
}

QTextBrowser *HelpViewer::browser() const
{
    return m_browser;
}

void HelpViewer::setUrlOpener(std::function<void(const QUrl &)> opener)
{
    m_openUrl = std::move(opener);
}

void HelpViewer::followLink(const QUrl &link)
{
    if (isExternal(link)) {
        m_openUrl(link);
        return;
    }
    const HelpTopics::Topic target = HelpTopics::resolveLink(m_topic.document, link.toString());
    if (target.document.isEmpty()) {
        return;
    }
    if (target.document == m_topic.document && !m_missing) {
        m_topic.section = target.section;
        scrollToSection(target.section);
        return;
    }
    const QString path = HelpTopics::localPath(target.document);
    if (path.isEmpty()) {
        // Only part of the documentation is installed; the rest is online.
        m_openUrl(HelpTopics::onlineUrl(target));
        return;
    }
    if (!target.document.endsWith(QLatin1String(".md"), Qt::CaseInsensitive)) {
        // An installed screenshot opens in the image viewer.
        m_openUrl(QUrl::fromLocalFile(path));
        return;
    }
    showTopic(target);
}

void HelpViewer::load(const HelpTopics::Topic &topic)
{
    m_topic = topic;
    m_back->setEnabled(!m_history.isEmpty());
    QFile file(HelpTopics::localPath(topic.document));
    if (file.fileName().isEmpty() || !file.open(QIODevice::ReadOnly)) {
        showMissingHelp(topic);
        return;
    }
    m_missing = false;
    m_browser->document()->setMarkdown(HelpTopics::prepareMarkdown(QString::fromUtf8(file.readAll()), topic.document));
    scrollToSection(topic.section);
}

void HelpViewer::showMissingHelp(const HelpTopics::Topic &topic)
{
    m_missing = true;
    const QUrl online = HelpTopics::onlineUrl(topic);
    m_browser->setHtml(
        QStringLiteral("<h2>%1</h2><p>%2</p><p>%3</p><p><a href=\"%4\">%5</a></p>")
            .arg(i18nc("@title", "Help Isn't Installed").toHtmlEscaped(),
                 i18nc("@info",
                       "The Plasma Opus documentation for this topic, %1, isn't installed on this computer. Plasma Opus installs it with the "
                       "application; packages that leave it out, and builds run without installing, have none.",
                       topic.document)
                     .toHtmlEscaped(),
                 i18nc("@info", "The same documentation is available online. Plasma Opus opens it in the web browser only when you ask.").toHtmlEscaped(),
                 QString::fromUtf8(online.toEncoded()).toHtmlEscaped(),
                 i18nc("@action:button", "Open the online documentation").toHtmlEscaped()));
}

void HelpViewer::scrollToSection(const QString &section)
{
    QTextDocument *document = m_browser->document();
    QList<QTextBlock> blocks;
    QStringList headings;
    for (QTextBlock block = document->begin(); block.isValid(); block = block.next()) {
        if (block.blockFormat().headingLevel() > 0) {
            blocks.append(block);
            headings.append(block.text());
        }
    }
    const qsizetype index = section.isEmpty() ? -1 : HelpTopics::slugs(headings).indexOf(section);
    QScrollBar *scroll = m_browser->verticalScrollBar();
    if (index < 0) {
        m_browser->setTextCursor(QTextCursor(document));
        scroll->setValue(0);
        return;
    }
    m_browser->setTextCursor(QTextCursor(blocks.at(index)));
    scroll->setValue(qRound(document->documentLayout()->blockBoundingRect(blocks.at(index)).top()));
}

void HelpViewer::goBack()
{
    if (m_history.isEmpty()) {
        return;
    }
    load(m_history.takeLast());
}
