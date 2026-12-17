#include "plugin.hpp"
#include "separator-name.hpp"
#include <obs-frontend-api.h>
#include <QAbstractItemView>
#include <QApplication>
#include <QLabel>
#include <QListView>
#include <QPainter>
#include <QPointer>
#include <QStyledItemDelegate>
#include <memory>

namespace {
QAbstractItemView *sources_view()
{
    auto *window = static_cast<QWidget *>(obs_frontend_get_main_window());
    return window ? window->findChild<QAbstractItemView *>(QStringLiteral("sources")) : nullptr;
}

void paint_separator(QPainter &painter, const QRect &area, const QFontMetrics &metrics,
                     const QString &name)
{
    const int center = area.center().y();
    const auto title = metrics.elidedText(name, Qt::ElideRight, qMax(0, area.width() - 24));
    if (title.isEmpty()) {
        painter.drawLine(area.left(), center, area.right(), center);
        return;
    }

    const int gap = metrics.horizontalAdvance(title) / 2 + 5;
    painter.drawText(area, Qt::AlignCenter, title);
    painter.drawLine(area.left(), center, area.center().x() - gap, center);
    painter.drawLine(area.center().x() + gap, center, area.right(), center);
}

class SceneSeparatorDelegate final : public QStyledItemDelegate {
public:
    SceneSeparatorDelegate(QListView *view, QAbstractItemDelegate *original)
        : view(view), original(original)
    {
        connect(original, &QAbstractItemDelegate::commitData, this,
                &QAbstractItemDelegate::commitData);
        connect(original, &QAbstractItemDelegate::closeEditor, this,
                &QAbstractItemDelegate::closeEditor);
        connect(original, &QAbstractItemDelegate::sizeHintChanged, this,
                &QAbstractItemDelegate::sizeHintChanged);
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        const auto separator = parse_separator(index.data().toString());
        if (view->viewMode() != QListView::IconMode || !separator.active) {
            original->paint(painter, option, index);
            return;
        }

        auto item = option;
        initStyleOption(&item, index);
        item.text.clear();
        item.icon = {};
        item.features &= ~(QStyleOptionViewItem::HasDisplay | QStyleOptionViewItem::HasDecoration);
        view->style()->drawControl(QStyle::CE_ItemViewItem, &item, painter, view);

        painter->save();
        painter->setClipRect(item.rect, Qt::IntersectClip);
        painter->setFont(item.font);
        painter->setPen(item.palette.color(item.state.testFlag(QStyle::State_Selected)
                                               ? QPalette::HighlightedText
                                               : QPalette::Text));
        paint_separator(*painter, item.rect.adjusted(4, 0, -4, 0), item.fontMetrics,
                        separator.title);
        painter->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        return original->sizeHint(option, index);
    }

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override
    {
        auto *editor = original->createEditor(parent, option, index);
        if (editor)
            editor->installEventFilter(original);
        return editor;
    }

    void setEditorData(QWidget *editor, const QModelIndex &index) const override
    {
        original->setEditorData(editor, index);
    }

    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override
    {
        original->setModelData(editor, model, index);
    }

    void updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                              const QModelIndex &index) const override
    {
        original->updateEditorGeometry(editor, option, index);
    }

    QPointer<QListView> view;
    QPointer<QAbstractItemDelegate> original;

private:
    bool eventFilter(QObject *, QEvent *) override
    {
        // OBS's delegate handles editor keys and forwards its signals through this delegate.
        return false;
    }
};

class SeparatorFilter final : public QObject {
    bool eventFilter(QObject *object, QEvent *event) override
    {
        if (event->type() != QEvent::Paint || !object->inherits("OBSSourceLabel"))
            return false;
        auto *label = static_cast<QLabel *>(object);
        const auto separator = parse_separator(label->text());
        if (!separator.active)
            return false;
        auto *view = sources_view();
        if (!view || !view->isAncestorOf(label))
            return false;

        const auto row = view->indexAt(label->mapTo(view->viewport(), label->rect().center()));
        const bool selected = view->selectionModel() && view->selectionModel()->isSelected(row);
        const auto color = label->palette().color(selected ? QPalette::HighlightedText
                                                           : QPalette::WindowText);
        QPainter painter(label);
        painter.setPen(color);
        paint_separator(painter, label->contentsRect().adjusted(2, 0, -2, 0),
                        label->fontMetrics(), separator.title);
        return true;
    }
};

std::unique_ptr<SeparatorFilter> filter;
std::unique_ptr<SceneSeparatorDelegate> scene_delegate;
}

void refresh_sources()
{
    if (auto *view = sources_view())
        QMetaObject::invokeMethod(view, "RefreshItems", Qt::DirectConnection);
}

void start_separators()
{
    filter = std::make_unique<SeparatorFilter>();
    qApp->installEventFilter(filter.get());
    auto *window = static_cast<QWidget *>(obs_frontend_get_main_window());
    auto *scenes = window ? window->findChild<QListView *>(QStringLiteral("scenes")) : nullptr;
    if (scenes && scenes->itemDelegate()) {
        scene_delegate = std::make_unique<SceneSeparatorDelegate>(scenes, scenes->itemDelegate());
        scenes->setItemDelegate(scene_delegate.get());
    }
}

void stop_separators()
{
    if (scene_delegate && scene_delegate->view &&
        scene_delegate->view->itemDelegate() == scene_delegate.get())
        scene_delegate->view->setItemDelegate(scene_delegate->original);
    scene_delegate.reset();

    if (qApp)
        qApp->removeEventFilter(filter.get());
    filter.reset();
}
