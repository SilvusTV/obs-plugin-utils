#include "plugin.hpp"
#include "separator-name.hpp"
#include <obs-frontend-api.h>
#include <QAbstractItemView>
#include <QApplication>
#include <QLabel>
#include <QPainter>
#include <memory>

namespace {
QAbstractItemView *sources_view()
{
    auto *window = static_cast<QWidget *>(obs_frontend_get_main_window());
    return window ? window->findChild<QAbstractItemView *>(QStringLiteral("sources")) : nullptr;
}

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
        const auto area = label->contentsRect().adjusted(2, 0, -2, 0);
        const int center = area.center().y();
        if (separator.title.isEmpty()) {
            painter.drawLine(area.left(), center, area.right(), center);
        } else {
            const auto title = label->fontMetrics().elidedText(separator.title, Qt::ElideRight,
                                                               qMax(0, area.width() - 24));
            const int gap = label->fontMetrics().horizontalAdvance(title) / 2 + 5;
            painter.drawText(area, Qt::AlignCenter, title);
            painter.drawLine(area.left(), center, area.center().x() - gap, center);
            painter.drawLine(area.center().x() + gap, center, area.right(), center);
        }
        return true;
    }
};

std::unique_ptr<SeparatorFilter> filter;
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
}

void stop_separators()
{
    if (qApp)
        qApp->removeEventFilter(filter.get());
    filter.reset();
}
