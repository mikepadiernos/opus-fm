// SPDX-License-Identifier: GPL-3.0-or-later

#include "adaptivescrollarea.h"
#include "settingsdialog.h"

#include <KFilePlacesModel>
#include <KPageWidget>
#include <KPageWidgetModel>

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractScrollArea>
#include <QApplication>
#include <QComboBox>
#include <QDeadlineTimer>
#include <QGroupBox>
#include <QLabel>
#include <QLayout>
#include <QLayoutItem>
#include <QLineEdit>
#include <QScrollBar>
#include <QStandardPaths>
#include <QTabBar>
#include <QTabWidget>
#include <QTest>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace
{
// A pseudo-translation about half as long again, in words of five letters, as
// German and Finnish often are.
QString lengthened(const QString &text)
{
    if (text.trimmed().isEmpty()) {
        return text;
    }
    const qsizetype words = std::max<qsizetype>(1, text.size() / 12);
    QStringList extra;
    for (qsizetype word = 0; word < words; ++word) {
        extra.append(u"Ääöüß"_s);
    }
    return text + u' ' + extra.join(u' ');
}

// Lengthens every visible text of the dialog: labels, buttons, groups, tabs,
// list items, placeholders and page names.
void lengthenTexts(SettingsDialog &dialog)
{
    const auto widgets = dialog.findChildren<QWidget *>();
    for (QWidget *widget : widgets) {
        if (auto *label = qobject_cast<QLabel *>(widget)) {
            label->setText(lengthened(label->text()));
        } else if (auto *button = qobject_cast<QAbstractButton *>(widget)) {
            button->setText(lengthened(button->text()));
        } else if (auto *group = qobject_cast<QGroupBox *>(widget)) {
            group->setTitle(lengthened(group->title()));
        } else if (auto *tabs = qobject_cast<QTabWidget *>(widget)) {
            for (int index = 0; index < tabs->count(); ++index) {
                tabs->setTabText(index, lengthened(tabs->tabText(index)));
            }
        } else if (auto *combo = qobject_cast<QComboBox *>(widget)) {
            for (int index = 0; index < combo->count(); ++index) {
                combo->setItemText(index, lengthened(combo->itemText(index)));
            }
        } else if (auto *edit = qobject_cast<QLineEdit *>(widget)) {
            edit->setPlaceholderText(lengthened(edit->placeholderText()));
        }
    }
    auto *model = qobject_cast<KPageWidgetModel *>(dialog.findChild<KPageWidget *>()->model());
    for (int row = 0; row < model->rowCount(); ++row) {
        KPageWidgetItem *item = model->item(model->index(row, 0));
        item->setName(lengthened(item->name()));
    }
}

QString describe(const QWidget *widget)
{
    QString where;
    for (const QWidget *parent = widget->parentWidget(); parent && where.isEmpty(); parent = parent->parentWidget()) {
        if (!parent->objectName().isEmpty() && !parent->objectName().startsWith(u"qt_"_s)) {
            where = parent->objectName();
        }
    }
    QString text;
    if (const auto *label = qobject_cast<const QLabel *>(widget)) {
        text = label->text().left(30);
    } else if (const auto *button = qobject_cast<const QAbstractButton *>(widget)) {
        text = button->text().left(30);
    } else if (const auto *group = qobject_cast<const QGroupBox *>(widget)) {
        text = group->title().left(30);
    }
    return QString::fromLatin1(widget->metaObject()->className()) + u" \""_s + text + u"\" in "_s + where;
}

// Whether widget sits in a scrolled viewport, where it may extend past the
// visible area.
bool scrolled(const QWidget *widget)
{
    const QWidget *parent = widget->parentWidget();
    const auto *area = parent ? qobject_cast<const QAbstractScrollArea *>(parent->parentWidget()) : nullptr;
    return area && area->viewport() == parent;
}

// Whether a layout of widget's parent places it, rather than the parent itself,
// as a spin box places its line edit.
bool managed(QWidget *widget)
{
    const auto layouts = widget->parentWidget()->findChildren<QLayout *>();
    return std::any_of(layouts.cbegin(), layouts.cend(), [widget](const QLayout *layout) {
        return layout->indexOf(widget) >= 0;
    });
}

// Lets pending layout requests, which each shown tab posts up its parents, run.
void settle()
{
    for (int round = 0; round < 5; ++round) {
        QApplication::processEvents();
    }
}

// The page's own tabs, not those of a tab inside it.
QTabWidget *outerTabs(QWidget *page)
{
    const auto all = page->findChildren<QTabWidget *>();
    for (QTabWidget *tabs : all) {
        bool nested = false;
        for (QWidget *parent = tabs->parentWidget(); parent && parent != page; parent = parent->parentWidget()) {
            nested = nested || qobject_cast<QTabWidget *>(parent);
        }
        if (!nested) {
            return tabs;
        }
    }
    return nullptr;
}

/**
 * The layout problems of tab @p tab of @p page, shown in @p dialog: a tab that
 * isn't shown in full, a page without a scroll area, and controls that are cut
 * off or squeezed below their minimum size. @p checked counts the controls.
 */
QStringList inspectTab(QWidget &dialog, QWidget *page, QTabWidget *tabs, int tab, const QString &where, int *checked)
{
    QStringList problems;
    *checked = 0;
    if (tabs && tabs->tabBar()->isVisible()) {
        // The current tab is shown in full, scrolling the tab bar if need be.
        if (!tabs->usesScrollButtons()) {
            problems.append(where + u": tabs don't scroll"_s);
        }
        const QRect shown = tabs->tabBar()->tabRect(tab);
        if (!tabs->tabBar()->rect().contains(shown)) {
            problems.append(where + u": tab %1 at %2–%3 outside its bar of %4"_s.arg(tab).arg(shown.left()).arg(shown.right()).arg(tabs->tabBar()->width()));
        }
    }
    auto *area = page->findChild<AdaptiveScrollArea *>();
    if (!area) {
        problems.append(where + u": no scroll area"_s);
        return problems;
    }
    QWidget *content = area->widget();
    const QSize needed = content->minimumSizeHint().expandedTo(content->minimumSize());
    if (content->width() < needed.width() || content->height() < needed.height()) {
        problems.append(where + u": content %1 × %2 below %3 × %4"_s.arg(content->width()).arg(content->height()).arg(needed.width()).arg(needed.height()));
    }
    QWidget *shownTab = tabs ? tabs->widget(tab) : content;
    const auto children = shownTab->findChildren<QWidget *>();
    for (QWidget *child : children) {
        if (!child->isVisibleTo(&dialog) || child->isWindow() || scrolled(child)) {
            continue;
        }
        ++*checked;
        if (!child->parentWidget()->rect().contains(child->geometry())) {
            problems.append(where + u": "_s + describe(child) + u" cut off"_s);
        }
        // The least size the parent's layout would give it.
        if (!managed(child)) {
            continue;
        }
        const QSize least = QWidgetItem(child).minimumSize();
        const int leastHeight = child->hasHeightForWidth() ? child->heightForWidth(child->width()) : least.height();
        if (child->width() < least.width()) {
            problems.append(where + u": "_s + describe(child) + u" %1 wide below %2"_s.arg(child->width()).arg(least.width()));
        }
        if (child->height() < leastHeight) {
            problems.append(where + u": "_s + describe(child) + u" %1 high below %2"_s.arg(child->height()).arg(leastHeight));
        }
    }
    return problems;
}
}

/**
 * Checks every page and tab of Preferences at the dialog's minimum size with
 * large text, in right-to-left layouts and in a long translation, and, when run
 * with QT_SCALE_FACTOR, at high-DPI scale factors (#226). A page that
 * doesn't fit scrolls; no control is cut off by its parent or squeezed below
 * its minimum size, and every tab and page stays reachable.
 */
class SettingsLayoutTest : public QObject
{
    Q_OBJECT

    // Applies a row's font and layout direction until the test function returns.
    class VariantScope
    {
    public:
        VariantScope(qreal fontScale, Qt::LayoutDirection direction)
            : m_font(QApplication::font())
        {
            QFont font = m_font;
            font.setPointSizeF(font.pointSizeF() * fontScale);
            QApplication::setFont(font);
            QApplication::setLayoutDirection(direction);
        }
        ~VariantScope()
        {
            QApplication::setFont(m_font);
            QApplication::setLayoutDirection(Qt::LeftToRight);
        }

    private:
        QFont m_font;
    };

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void pagesFitTheMinimumSize_data()
    {
        QTest::addColumn<qreal>("fontScale");
        QTest::addColumn<Qt::LayoutDirection>("direction");
        QTest::addColumn<bool>("longText");
        QTest::addColumn<int>("screenWidth");
        QTest::newRow("default") << 1.0 << Qt::LeftToRight << false << 800;
        QTest::newRow("large text") << 1.5 << Qt::LeftToRight << false << 1024;
        QTest::newRow("right to left") << 1.0 << Qt::RightToLeft << false << 800;
        QTest::newRow("long translation") << 1.0 << Qt::LeftToRight << true << 800;
        QTest::newRow("long right to left") << 1.0 << Qt::RightToLeft << true << 800;
    }

    void pagesFitTheMinimumSize()
    {
        QFETCH(qreal, fontScale);
        QFETCH(Qt::LayoutDirection, direction);
        QFETCH(bool, longText);
        QFETCH(int, screenWidth);
        VariantScope scope(fontScale, direction);
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        if (longText) {
            lengthenTexts(dialog);
        }
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        const QSize minimum = dialog.minimumSizeHint().expandedTo(dialog.minimumSize());
        QVERIFY2(minimum.width() <= screenWidth, qPrintable(u"minimum width %1"_s.arg(minimum.width())));
        dialog.resize(minimum);
        QTRY_COMPARE(dialog.size(), minimum);

        QStringList problems;
        auto *pages = dialog.findChild<KPageWidget *>();
        const auto views = pages->findChildren<QAbstractItemView *>(Qt::FindDirectChildrenOnly);
        for (QAbstractItemView *view : views) {
            if (!view->isVisible()) {
                continue;
            }
            // The widest page name and its icon fit the sidebar without eliding.
            if (view->sizeHintForColumn(0) > view->viewport()->width()) {
                problems.append(u"sidebar names %1 wide in %2"_s.arg(view->sizeHintForColumn(0)).arg(view->viewport()->width()));
            }
        }

        const QStringList ids = dialog.pageIds();
        QVERIFY(!ids.isEmpty());
        int checked = 0;
        for (const QString &id : ids) {
            dialog.showPage(id, 0);
            QWidget *page = dialog.currentPage()->widget();
            QTabWidget *tabs = outerTabs(page);
            const int count = tabs ? tabs->count() : 1;
            for (int tab = 0; tab < count; ++tab) {
                if (tabs && !tabs->isTabVisible(tab)) {
                    continue;
                }
                dialog.showPage(id, tab);
                settle();
                const QString where = id + u' ' + QString::number(tab);
                // Groups that read a status when shown, such as Plasma Vault's,
                // can grow after the first layout pass, so a tab with problems
                // is measured again until its layout settles.
                int tabChecked = 0;
                QStringList tabProblems = inspectTab(dialog, page, tabs, tab, where, &tabChecked);
                const QDeadlineTimer deadline(3000);
                while (!tabProblems.isEmpty() && !deadline.hasExpired()) {
                    QTest::qWait(50);
                    tabProblems = inspectTab(dialog, page, tabs, tab, where, &tabChecked);
                }
                checked += tabChecked;
                problems += tabProblems;
            }
        }
        QVERIFY2(checked > 500, qPrintable(QString::number(checked)));
        problems.removeDuplicates();
        QVERIFY2(problems.isEmpty(), qPrintable(u"%1 problems:\n"_s.arg(problems.size()) + problems.join(u'\n')));
    }

    void pageListCollapsesToIconsWhenThePageNeedsTheRoom()
    {
        VariantScope scope(1.5, Qt::LeftToRight);
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        lengthenTexts(dialog);
        dialog.resize(1600, 900);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        auto *pages = dialog.findChild<KPageWidget *>();
        QVERIFY(pages);
        const auto visibleView = [pages]() -> QAbstractItemView * {
            const auto views = pages->findChildren<QAbstractItemView *>(Qt::FindDirectChildrenOnly);
            for (QAbstractItemView *view : views) {
                if (view->isVisible()) {
                    return view;
                }
            }
            return nullptr;
        };
        QAbstractItemView *view = visibleView();
        QVERIFY(view);
        settle();
        QVERIFY(!view->property("opusfmCompact").toBool());
        const int fullWidth = view->width();

        // In a small dialog, the page list gives its room to the page and shows only icons (#824).
        dialog.resize(dialog.minimumSizeHint().expandedTo(dialog.minimumSize()));
        settle();
        QTRY_VERIFY(view->property("opusfmCompact").toBool());
        QTRY_VERIFY2(view->width() < fullWidth / 2, qPrintable(QString::number(view->width())));
        // The names stay in the model, for search and screen readers, and show as tooltips.
        QVERIFY(!view->model()->index(0, 0).data(Qt::DisplayRole).toString().isEmpty());
        QVERIFY(view->itemDelegate());

        // The page list keeps its icons when KDE Frameworks sets its width again.
        Q_EMIT pages->model()->layoutAboutToBeChanged();
        Q_EMIT pages->model()->layoutChanged();
        settle();
        QTRY_VERIFY(view->width() < fullWidth / 2);

        // With room again, the names come back.
        dialog.resize(1600, 900);
        settle();
        QTRY_VERIFY(!view->property("opusfmCompact").toBool());
        QTRY_COMPARE(view->width(), fullWidth);
    }
};

QTEST_MAIN(SettingsLayoutTest)
#include "settingslayouttest.moc"
