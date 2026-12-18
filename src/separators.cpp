#include "plugin.hpp"
#include "separator-name.hpp"
#include <obs-frontend-api.h>
#include <obs.h>
#include <QAbstractItemView>
#include <QApplication>
#include <QContextMenuEvent>
#include <QDragMoveEvent>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QScreen>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QStyledItemDelegate>
#include <QTimer>
#include <memory>

namespace {
constexpr int original_flags_role = Qt::UserRole + 0x1000;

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
    SceneSeparatorDelegate(QListWidget *view, QAbstractItemDelegate *original)
        : view(view), original(original)
    {
        connect(original, &QAbstractItemDelegate::commitData, this,
                &QAbstractItemDelegate::commitData);
        connect(original, &QAbstractItemDelegate::closeEditor, this,
                &QAbstractItemDelegate::closeEditor);
        connect(original, &QAbstractItemDelegate::sizeHintChanged, this,
                &QAbstractItemDelegate::sizeHintChanged);
        const auto queue_layout = [this] {
            if (!layout_timer.isActive())
                layout_timer.start();
        };
        layout_timer.setSingleShot(true);
        connect(&layout_timer, &QTimer::timeout, this, &SceneSeparatorDelegate::update_scenes);
        connect(view->model(), &QAbstractItemModel::dataChanged, this, queue_layout);
        connect(view->model(), &QAbstractItemModel::rowsInserted, this, queue_layout);
        connect(view->model(), &QAbstractItemModel::rowsRemoved, this, queue_layout);
        connect(view->model(), &QAbstractItemModel::modelReset, this, queue_layout);
        view->installEventFilter(this);
        view->viewport()->installEventFilter(this);
        scroll_timer.setInterval(50);
        connect(&scroll_timer, &QTimer::timeout, this, [this] {
            if (!this->view) {
                scroll_timer.stop();
                return;
            }
            const auto point = this->view->viewport()->mapFromGlobal(QCursor::pos());
            auto *bar = this->view->verticalScrollBar();
            if (point.y() < this->view->autoScrollMargin())
                bar->triggerAction(QAbstractSlider::SliderSingleStepSub);
            else if (point.y() >= this->view->viewport()->height() - this->view->autoScrollMargin())
                bar->triggerAction(QAbstractSlider::SliderSingleStepAdd);
        });
        queue_layout();
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        const auto separator = parse_separator(index.data().toString());
        if (!separator.active) {
            original->paint(painter, option, index);
            return;
        }

        auto item = option;
        initStyleOption(&item, index);
        item.text.clear();
        item.icon = {};
        item.features &= ~(QStyleOptionViewItem::HasDisplay | QStyleOptionViewItem::HasDecoration);
        const bool full_width = section_grid && view->viewMode() == QListView::IconMode;
        if (!full_width || item.state.testFlag(QStyle::State_Selected))
            view->style()->drawControl(QStyle::CE_ItemViewItem, &item, painter, view);

        painter->save();
        painter->setClipRect(item.rect, Qt::IntersectClip);
        painter->setFont(item.font);
        painter->setPen(item.palette.color(QPalette::Active, QPalette::Text));
        const int inset = full_width ? 8 : 4;
        paint_separator(*painter, item.rect.adjusted(inset, 0, -inset, 0), item.fontMetrics,
                        separator.title);
        painter->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        if (section_grid && view->viewMode() == QListView::IconMode) {
            if (parse_separator(index.data().toString()).active)
                return {grid_width, cell_size.height() + 10};
            return cell_size;
        }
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

    void restore_grid()
    {
        if (!section_grid || !view)
            return;
        section_grid = false;
        scroll_timer.stop();
        view->setUniformItemSizes(true);
        view->setVerticalScrollBarPolicy(native_scroll_policy);
        if (view->viewMode() == QListView::IconMode) {
            QResizeEvent resize(view->size(), view->size());
            QApplication::sendEvent(view, &resize);
        }
    }

    void restore_scene_flags()
    {
        for (int row = 0; row < view->count(); ++row) {
            auto *item = view->item(row);
            const auto flags = item->data(original_flags_role);
            if (flags.isValid()) {
                item->setFlags(Qt::ItemFlags::fromInt(flags.toInt()));
                item->setData(original_flags_role, {});
            }
        }
    }

    QPointer<QListWidget> view;
    QPointer<QAbstractItemDelegate> original;

private:
    void update_scenes()
    {
        if (!view)
            return;

        for (int row = 0; row < view->count(); ++row) {
            auto *item = view->item(row);
            const auto flags = item->data(original_flags_role);
            if (parse_separator(item->text()).active) {
                if (!flags.isValid()) {
                    item->setData(original_flags_role, item->flags().toInt());
                    item->setFlags(item->flags() &
                                   ~(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsDragEnabled));
                }
                if (item == view->currentItem()) {
                    // Clearing the dock selection must not change the scene OBS is outputting.
                    const QSignalBlocker block(view);
                    const auto clearing = view->property("clearing");
                    view->setProperty("clearing", true);
                    view->selectionModel()->clear();
                    view->setProperty("clearing", clearing);
                }
            } else if (flags.isValid()) {
                item->setFlags(Qt::ItemFlags::fromInt(flags.toInt()));
                item->setData(original_flags_role, {});
            }
        }
        update_grid();
    }

    void move_scene(int from, int to)
    {
        if (from < 0 || !view->model()->moveRow({}, from, {}, to))
            return;
        view->doItemsLayout();
        QMetaObject::invokeMethod(view, "scenesReordered", Qt::QueuedConnection);
        obs_frontend_save();
    }

    void separator_menu(const QModelIndex &index, const QPoint &position)
    {
        const QPersistentModelIndex scene(index);
        QMenu menu(view);
        auto *rename = menu.addAction(obs_frontend_get_locale_string("Rename"));
        auto *up = menu.addAction(obs_frontend_get_locale_string("Basic.MainMenu.Edit.Order.MoveUp"));
        auto *down =
            menu.addAction(obs_frontend_get_locale_string("Basic.MainMenu.Edit.Order.MoveDown"));
        up->setEnabled(scene.row() > 0);
        down->setEnabled(scene.row() + 1 < view->count());
        const auto *action = menu.exec(position);
        if (!scene.isValid() || !action)
            return;
        if (action == up || action == down) {
            move_scene(scene.row(), scene.row() + (action == up ? -1 : 2));
            return;
        }

        const auto old_name = scene.data().toString().toUtf8();
        const OBSSourceAutoRelease source = obs_get_source_by_name(old_name.constData());
        if (source)
            rename_scene(source);
    }

    QString scene_name(const QString &title, const QString &suggestion)
    {
        bool confirmed = false;
        const auto name =
            QInputDialog::getText(view, title, title, QLineEdit::Normal, suggestion, &confirmed)
                .trimmed();
        if (!confirmed || name.isEmpty())
            return {};
        const OBSSourceAutoRelease existing = obs_get_source_by_name(name.toUtf8().constData());
        if (existing) {
            if (name != suggestion)
                QMessageBox::information(view, title, obs_frontend_get_locale_string("NameExists.Text"));
            return {};
        }
        return name;
    }

    void rename_scene(obs_source_t *source)
    {
        const auto title = QString::fromUtf8(obs_frontend_get_locale_string("Rename"));
        const auto name = scene_name(title, QString::fromUtf8(obs_source_get_name(source)));
        if (name.isEmpty() || obs_source_removed(source))
            return;
        obs_source_set_name(source, name.toUtf8().constData());
        obs_frontend_save();
    }

    void duplicate_scene(obs_source_t *source)
    {
        const auto original_name = QString::fromUtf8(obs_source_get_name(source));
        QString suggestion;
        for (int suffix = 2;; ++suffix) {
            suggestion = QStringLiteral("%1 %2").arg(original_name).arg(suffix);
            const OBSSourceAutoRelease existing =
                obs_get_source_by_name(suggestion.toUtf8().constData());
            if (!existing)
                break;
        }
        const auto title = QString::fromUtf8(obs_frontend_get_locale_string("Duplicate"));
        const auto name = scene_name(title, suggestion);
        if (name.isEmpty() || obs_source_removed(source))
            return;
        const OBSSceneAutoRelease duplicate =
            obs_scene_duplicate(obs_scene_from_source(source), name.toUtf8().constData(),
                                OBS_SCENE_DUP_REFS);
        if (duplicate)
            obs_frontend_save();
    }

    bool can_delete_scene(obs_source_t *source) const
    {
        const OBSSourceAutoRelease program = obs_frontend_get_current_scene();
        const OBSSourceAutoRelease preview = obs_frontend_get_current_preview_scene();
        return view && view->count() > 1 && program && program.Get() != source &&
               preview.Get() != source && !obs_source_removed(source);
    }

    void delete_scene(obs_source_t *source)
    {
        const auto title = QString::fromUtf8(obs_frontend_get_locale_string("ConfirmRemove.Title"));
        const auto prompt = QString::fromUtf8(obs_frontend_get_locale_string("ConfirmRemove.Text"))
                                .arg(QString::fromUtf8(obs_source_get_name(source)));
        if (!can_delete_scene(source) ||
            QMessageBox::question(view, title, prompt, QMessageBox::Yes | QMessageBox::No,
                                  QMessageBox::No) != QMessageBox::Yes ||
            !can_delete_scene(source))
            return;
        obs_source_remove(source);
        obs_enum_scenes([](void *, obs_source_t *scene) {
            if (auto *items = obs_scene_from_source(scene))
                obs_scene_prune_sources(items);
            return true;
        }, nullptr);
        obs_frontend_save();
    }

    void inactive_scene_menu(const QModelIndex &index, const QPoint &position)
    {
        const auto name = index.data().toString().toUtf8();
        const OBSSourceAutoRelease source = obs_get_source_by_name(name.constData());
        if (!source || !obs_scene_from_source(source))
            return;

        QMenu menu(view);
        auto *duplicate = menu.addAction(obs_frontend_get_locale_string("Duplicate"));
        auto *copy = menu.addAction(obs_frontend_get_locale_string("Copy.Filters"));
        auto *paste = menu.addAction(obs_frontend_get_locale_string("Paste.Filters"));
        const OBSSourceAutoRelease copied = obs_weak_source_get_source(copied_filter_source);
        copy->setEnabled(obs_source_filter_count(source) > 0);
        paste->setEnabled(copied && copied.Get() != source.Get() && !obs_source_removed(copied) &&
                          obs_source_filter_count(copied) > 0);
        menu.addSeparator();
        auto *rename = menu.addAction(obs_frontend_get_locale_string("Rename"));
        auto *remove = menu.addAction(obs_frontend_get_locale_string("Remove"));
        remove->setEnabled(can_delete_scene(source));
        menu.addSeparator();
        auto *projector = menu.addMenu(obs_frontend_get_locale_string("Projector.Open.Scene"));
        const auto screens = QApplication::screens();
        for (qsizetype i = 0; i < screens.size(); ++i) {
            auto *screen = screens.at(i);
            const auto size = screen->geometry().size();
            const auto label = QStringLiteral("%1: %2 (%3 × %4)")
                                   .arg(i + 1)
                                   .arg(screen->name())
                                   .arg(size.width())
                                   .arg(size.height());
            auto *action = projector->addAction(label);
            const QPointer<QScreen> monitor(screen);
            connect(action, &QAction::triggered, &menu, [&source, monitor] {
                const auto display = QApplication::screens().indexOf(monitor.data());
                if (display >= 0 && !obs_source_removed(source))
                    obs_frontend_open_projector("Scene", static_cast<int>(display), nullptr,
                                                obs_source_get_name(source));
            });
        }
        if (!screens.isEmpty())
            projector->addSeparator();
        auto *window = projector->addAction(obs_frontend_get_locale_string("Projector.Window"));
        auto *screenshot = menu.addAction(obs_frontend_get_locale_string("Screenshot.Scene"));
        auto *filters = menu.addAction(obs_frontend_get_locale_string("Filters"));
        menu.addSeparator();
        auto *multiview = menu.addAction(obs_frontend_get_locale_string("ShowInMultiview"));
        const OBSDataAutoRelease settings = obs_source_get_private_settings(source);
        obs_data_set_default_bool(settings, "show_in_multiview", true);
        multiview->setCheckable(true);
        multiview->setChecked(obs_data_get_bool(settings, "show_in_multiview"));

        const auto *action = menu.exec(position);
        if (obs_source_removed(source))
            return;
        if (action == duplicate)
            duplicate_scene(source);
        else if (action == copy)
            copied_filter_source = OBSGetWeakRef(source);
        else if (action == paste && !obs_source_removed(copied)) {
            obs_source_copy_filters(source, copied);
            obs_frontend_save();
        } else if (action == rename)
            rename_scene(source);
        else if (action == remove)
            delete_scene(source);
        else if (action == screenshot)
            obs_frontend_take_source_screenshot(source);
        else if (action == filters)
            obs_frontend_open_source_filters(source);
        else if (action == multiview) {
            obs_data_set_bool(settings, "show_in_multiview", multiview->isChecked());
            // OBS refreshes its open multiview projectors when this signal is emitted.
            if (view)
                QMetaObject::invokeMethod(view, "scenesReordered", Qt::DirectConnection);
            obs_frontend_save();
        } else if (action == window)
            obs_frontend_open_projector("Scene", -1, nullptr, obs_source_get_name(source));
    }

    void update_grid()
    {
        if (!view)
            return;
        const bool grid = view->viewMode() == QListView::IconMode;
        int row = 0;
        while (grid && row < view->count() && !parse_separator(view->item(row)->text()).active)
            ++row;
        if (!grid || row == view->count()) {
            restore_grid();
            return;
        }

        if (!section_grid || view->gridSize().isValid())
            native_scroll_policy = view->verticalScrollBarPolicy();
        section_grid = true;
        view->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        view->setUniformItemSizes(false);
        view->setGridSize({});

        const int max_width = qMax(1, view->property("gridItemWidth").toInt());
        const int height = qMax(1, view->property("gridItemHeight").toInt());
        // Qt reserves space for an as-needed scrollbar even while it is hidden.
        auto *bar = view->verticalScrollBar();
        int layout_width = view->maximumViewportSize().width();
        if (!view->style()->pixelMetric(QStyle::PM_ScrollView_ScrollBarOverlap, nullptr, bar)) {
            layout_width -= view->style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, bar);
            if (view->style()->styleHint(QStyle::SH_ScrollView_FrameOnlyAroundContents, nullptr,
                                         view)) {
                QStyleOption option;
                option.initFrom(view);
                layout_width -=
                    2 * view->style()->pixelMetric(QStyle::PM_DefaultFrameWidth, &option, view);
            }
        }
        grid_width = qMax(1, view->viewport()->width() - 1);
        const int columns = (grid_width + max_width - 1) / max_width;
        const int row_width = qMin(grid_width, layout_width - 1);
        cell_size = {qMax(1, row_width / columns), height};
        view->doItemsLayout();
    }

    int drop_row(const QPoint &point) const
    {
        const bool rtl = view->layoutDirection() == Qt::RightToLeft;
        for (int row = 0; row < view->count(); ++row) {
            const auto *item = view->item(row);
            const auto rect = view->visualItemRect(item);
            if (point.y() < rect.top())
                return row;
            if (point.y() > rect.bottom())
                continue;
            if (parse_separator(item->text()).active)
                return row + (point.y() > rect.center().y());
            if (rtl ? point.x() > rect.center().x() : point.x() < rect.center().x())
                return row;
        }
        return view->count();
    }

    bool eventFilter(QObject *object, QEvent *event) override
    {
        if (!view)
            return false;
        const auto type = event->type();
        if (object == view || object == view->viewport()) {
            if (type == QEvent::Resize || type == QEvent::StyleChange || type == QEvent::Show ||
                (type == QEvent::LayoutRequest && section_grid && view->gridSize().isValid()))
                layout_timer.start();
        }
        if (object == view->viewport() &&
            (type == QEvent::MouseButtonPress || type == QEvent::MouseButtonRelease ||
             type == QEvent::MouseButtonDblClick) &&
            static_cast<QMouseEvent *>(event)->button() == Qt::RightButton) {
            // Qt changes the current item on mouse press, before the context menu event.
            return true;
        }
        if (object == view->viewport() && type == QEvent::ContextMenu) {
            auto *context = static_cast<QContextMenuEvent *>(event);
            const auto index = view->indexAt(context->pos());
            if (parse_separator(index.data().toString()).active) {
                separator_menu(index, context->globalPos());
                return true;
            }
            if (context->reason() == QContextMenuEvent::Mouse && index.isValid() &&
                index != view->currentIndex()) {
                inactive_scene_menu(index, context->globalPos());
                return true;
            }
        }
        if (object != view->viewport() || !section_grid ||
            view->viewMode() != QListView::IconMode)
            return false;

        // OBS's grid drag handlers compute row numbers from a uniform grid.
        if (type == QEvent::DragMove) {
            auto *drag = static_cast<QDragMoveEvent *>(event);
            if (drag->source() != view)
                return false;
            drag->accept();
            if (view->hasAutoScroll() && !scroll_timer.isActive())
                scroll_timer.start();
            return true;
        }
        if (type == QEvent::DragLeave) {
            scroll_timer.stop();
            return true;
        }
        if (type == QEvent::Drop) {
            auto *drop = static_cast<QDropEvent *>(event);
            if (drop->source() != view)
                return false;
            scroll_timer.stop();
            const int from = view->currentRow();
            const int to = drop_row(drop->position().toPoint());
            move_scene(from, to);
            // The model already moved the row. Prevent the drag source from removing it.
            drop->ignore();
            return true;
        }
        return false;
    }

    QTimer layout_timer;
    OBSWeakSource copied_filter_source;
    QTimer scroll_timer;
    QSize cell_size;
    int grid_width = 0;
    bool section_grid = false;
    Qt::ScrollBarPolicy native_scroll_policy = Qt::ScrollBarAsNeeded;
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
    auto *scenes = window ? window->findChild<QListWidget *>(QStringLiteral("scenes")) : nullptr;
    if (scenes && scenes->itemDelegate()) {
        scene_delegate = std::make_unique<SceneSeparatorDelegate>(scenes, scenes->itemDelegate());
        scenes->setItemDelegate(scene_delegate.get());
    }
}

void stop_separators()
{
    if (scene_delegate && scene_delegate->view &&
        scene_delegate->view->itemDelegate() == scene_delegate.get()) {
        scene_delegate->view->setItemDelegate(scene_delegate->original);
        scene_delegate->restore_scene_flags();
        scene_delegate->restore_grid();
    }
    scene_delegate.reset();

    if (qApp)
        qApp->removeEventFilter(filter.get());
    filter.reset();
}
