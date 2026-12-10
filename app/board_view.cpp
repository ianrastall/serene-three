#include "board_view.hpp"

#include <serenethree/main_view_model.hpp>

#include <QHelpEvent>
#include <QKeyEvent>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>
#include <QtMath>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace serenethree::ui {
namespace {

QColor tileColor(uint8_t index)
{
    // The six game pieces retain the colors of the authored Serene Three board.
    static const std::array swatches{
        QColor(111, 134, 160), QColor(138, 163, 127), QColor(184, 127, 104), // titania-style: allow TIT003 game pieces
        QColor(196, 165, 95), QColor(142, 115, 150), QColor(168, 156, 140) // titania-style: allow TIT003 game pieces
    };
    return swatches[index - 1];
}

void drawMotif(QPainter& painter, const QRectF& tile, const st_tile& piece)
{
    const auto center = tile.center();
    const auto radius = tile.width() * (piece.kind != 0 ? 0.23 : 0.18);
    const auto line = [&](qreal ax, qreal ay, qreal bx, qreal by) {
        painter.drawLine(center + QPointF(ax * radius, ay * radius),
                         center + QPointF(bx * radius, by * radius));
    };
    const auto polygon = [&](std::initializer_list<QPointF> points) {
        QPolygonF shape;
        for (const auto& point : points) { shape << center + point * radius; }
        painter.drawPolygon(shape);
    };

    if (piece.kind == 0) {
        switch (piece.color) {
        case 1: polygon({{0, -1}, {1, 0}, {0, 1}, {-1, 0}}); break;
        case 2: painter.drawEllipse(center, radius * 0.85, radius * 0.85); break;
        case 3: polygon({{0, -1}, {1, 0.75}, {-1, 0.75}}); break;
        case 4: painter.drawRoundedRect(QRectF(center - QPointF(radius * 0.75, radius * 0.75),
                                              QSizeF(radius * 1.5, radius * 1.5)), radius * 0.2, radius * 0.2); break;
        case 5: line(-0.8, 0, 0.8, 0); line(0, -0.8, 0, 0.8); break;
        default: line(-0.7, 0.42, 0.1, -0.6); line(-0.1, 0.6, 0.7, -0.42); break;
        }
        return;
    }
    switch (piece.kind) {
    case 1: line(-1, 0, 1, 0); break;
    case 2: line(0, -1, 0, 1); break;
    case 3: polygon({{0, -1.22}, {0.35, -0.35}, {1.22, 0}, {0.35, 0.35}, {0, 1.22},
                    {-0.35, 0.35}, {-1.22, 0}, {-0.35, -0.35}}); break;
    case 4:
        polygon({{0, -1.25}, {1, 0}, {0, 1.25}, {-1, 0}});
        line(0, -1.15, 0, 1.15);
        break;
    case 5:
        painter.drawEllipse(center, radius * 0.9, radius * 0.9);
        painter.setBrush(painter.pen().color());
        painter.drawEllipse(center, radius * 0.23, radius * 0.23);
        break;
    default: break;
    }
}

}

QPixmap BoardView::colorSwatch(uint8_t index, qreal devicePixelRatio)
{
    constexpr qreal size = 22;
    const int pixels = qCeil(size * devicePixelRatio);
    QPixmap swatch(pixels, pixels);
    swatch.setDevicePixelRatio(devicePixelRatio);
    swatch.fill(Qt::transparent);

    QPainter painter(&swatch);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF tile(1, 1, size - 2, size - 2);
    const QColor color = tileColor(index);
    painter.setBrush(color);
    painter.setPen(QPen(color.lighter(112), 1));
    painter.drawRoundedRect(tile, 4, 4);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(color.darker(179), 1.3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    drawMotif(painter, tile, {index, 0, 0});
    painter.end();
    return swatch;
}

BoardView::BoardView(MainViewModel& model, QWidget* parent)
    : QWidget(parent), model_(model)
{
    setObjectName(QStringLiteral("gameBoard"));
    setFocusPolicy(Qt::StrongFocus);
    setAccessibleName(tr("Match-three board"));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(260, 260);
    setAttribute(Qt::WA_OpaquePaintEvent);
    paintTimer_.setInterval(16);
    connect(&paintTimer_, &QTimer::timeout, this, [this] {
        if (motion_.elapsed() >= duration_) { paintTimer_.stop(); }
        update();
    });
    connect(&model_, &MainViewModel::changed, this, [this] { update(); });
    connect(&model_, &MainViewModel::frameAdvanced, this, &BoardView::animateFrame);
    updateAccessibleDescription();
}

QSize BoardView::sizeHint() const
{
    return QSize(660, 660);
}

QRectF BoardView::playArea() const
{
    const auto span = std::max(0, std::min(width(), height()) - 24);
    return QRectF((width() - span) / 2.0, (height() - span) / 2.0, span, span);
}

int BoardView::hit(QPointF point) const
{
    const auto area = playArea();
    if (area.isEmpty() || !area.contains(point)) { return -1; }
    const auto cells = static_cast<int>(model_.frame().state.width);
    const auto step = area.width() / cells;
    const int row = std::clamp(static_cast<int>((point.y() - area.y()) / step), 0, cells - 1);
    const int col = std::clamp(static_cast<int>((point.x() - area.x()) / step), 0, cells - 1);
    return row * cells + col;
}

void BoardView::animateFrame()
{
    switch (static_cast<Stage>(model_.frame().stage)) {
    case Stage::rejectedSwap:
    case Stage::acceptedSwap: duration_ = 150; break;
    case Stage::clear: duration_ = model_.frame().multiplier > 1 ? 270 : 200; break;
    case Stage::refill: duration_ = 165; break;
    case Stage::shuffle: duration_ = 380; break;
    default: duration_ = 0; break;
    }
    motion_.start();
    if (duration_ > 0) { paintTimer_.start(); }
}

void BoardView::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    const auto palette = this->palette();
    painter.fillRect(rect(), palette.window());
    painter.setRenderHint(QPainter::Antialiasing);
    const auto area = playArea();
    painter.setPen(QPen(palette.mid().color(), 1));
    painter.setBrush(palette.base());
    painter.drawRoundedRect(area.adjusted(-10, -10, 10, 10), 10, 10);

    painter.save();
    const auto& frame = model_.frame();
    const auto stage = static_cast<Stage>(frame.stage);
    const int n = static_cast<int>(frame.state.width);
    const qreal pitch = area.width() / n;
    const qreal gap = std::clamp(pitch * 0.088, 2.0, 6.0);
    const qreal edge = pitch - gap;
    const qreal linear = motion_.isValid() && duration_ > 0
        ? std::clamp(static_cast<qreal>(motion_.elapsed()) / duration_, 0.0, 1.0) : 1.0;
    const qreal eased = 1.0 - (1.0 - linear) * (1.0 - linear);
    const bool sliding = stage == Stage::refill || stage == Stage::acceptedSwap || stage == Stage::rejectedSwap;
    const auto [hintA, hintB] = model_.hint();
    const bool showingHint = hintA >= 0;
    QPainterPath clip;
    clip.addRoundedRect(area.adjusted(0, 0, 0.1, 0.1), 4, 4);
    painter.setClipPath(clip);

    for (int index = 0; index < n * n; ++index) {
        const auto& piece = frame.tiles[index];
        if (piece.color == 0) { continue; }
        qreal row = index / n;
        qreal col = index % n;
        if (sliding) {
            const auto origin = frame.origins[index];
            row = origin.row + (row - origin.row) * eased;
            col = origin.column + (col - origin.column) * eased;
        }
        const QRectF tile(area.x() + pitch * col + gap / 2, area.y() + pitch * row + gap / 2, edge, edge);
        const auto color = tileColor(piece.color);
        const bool hinted = index == hintA || index == hintB;
        const bool clearing = frame.clearing[index] != 0;
        const bool selected = model_.selected() == index;
        const bool focused = hasFocus() && index == focusCell_ && !model_.busy();
        qreal opacity = !model_.ready() ? 0.33 : 1.0;
        if (showingHint && !hinted) { opacity = 0.35; }
        if (clearing) { opacity *= std::max(0.08, 1.0 - linear * linear); }
        if (stage == Stage::shuffle) { opacity *= 0.36 + 0.64 * eased; }

        painter.setOpacity(opacity);
        QLinearGradient glaze(tile.topLeft(), tile.bottomRight());
        glaze.setColorAt(0, color.lighter(117));
        glaze.setColorAt(0.52, color);
        glaze.setColorAt(1, color.darker(123));
        const auto radius = std::clamp(edge * 0.15, 3.0, 9.0);
        painter.setBrush(glaze);
        painter.setPen(QPen(color.lighter(112), 1));
        painter.drawRoundedRect(tile.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);

        painter.setBrush(Qt::NoBrush);
        QPen motif(piece.kind != 0 ? palette.highlightedText().color() : color.darker(179),
                   std::max(1.2, edge * (piece.kind != 0 ? 0.059 : 0.042)), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        painter.setPen(motif);
        drawMotif(painter, tile, piece);
        painter.setBrush(Qt::NoBrush);

        if (piece.locked != 0) {
            const auto pen = QPen(color.darker(220), 1.8, Qt::DashLine);
            painter.setPen(pen);
            painter.drawRoundedRect(tile.adjusted(3, 3, -3, -3), radius * 0.65, radius * 0.65);
            const QRectF lock(tile.left() + edge * 0.16, tile.top() + edge * 0.17, edge * 0.17, edge * 0.16);
            painter.drawRoundedRect(lock, 1, 1);
            painter.drawArc(lock.translated(0, -edge * 0.07), 0, 180 * 16);
        }
        if (hinted || selected || focused || clearing) {
            painter.setOpacity(clearing ? std::max(0.0, 1.0 - linear) : 1.0);
            painter.setPen(QPen(palette.highlightedText().color(), selected || hinted ? 2.7 : 1.5,
                                focused && !selected ? Qt::DotLine : Qt::SolidLine));
            painter.drawRoundedRect(tile.adjusted(1.4, 1.4, -1.4, -1.4), radius, radius);
        }
    }
    painter.restore();
}

void BoardView::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) { return; }
    pressedAt_ = event->position();
    pressed_ = hit(pressedAt_);
    if (pressed_ >= 0) {
        setFocus(Qt::MouseFocusReason);
        focusCell_ = pressed_;
        updateAccessibleDescription();
        update();
    }
}

void BoardView::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton || pressed_ < 0) { return; }
    const auto from = std::exchange(pressed_, -1);
    const auto delta = event->position() - pressedAt_;
    const auto n = static_cast<int>(model_.frame().state.width);
    if (std::max(std::abs(delta.x()), std::abs(delta.y())) < playArea().width() / n * 0.35) {
        model_.activate(from);
        return;
    }
    const int r = from / n;
    const int c = from % n;
    const bool horizontal = std::abs(delta.x()) >= std::abs(delta.y());
    const int dr = horizontal ? 0 : (delta.y() > 0 ? 1 : -1);
    const int dc = horizontal ? (delta.x() > 0 ? 1 : -1) : 0;
    if (r + dr >= 0 && r + dr < n && c + dc >= 0 && c + dc < n) {
        focusCell_ = (r + dr) * n + c + dc;
        model_.swap(from, focusCell_);
        updateAccessibleDescription();
    }
}

void BoardView::keyPressEvent(QKeyEvent* event)
{
    const auto n = static_cast<int>(model_.frame().state.width);
    focusCell_ = std::min(focusCell_, n * n - 1);
    auto [row, col] = std::pair{focusCell_ / n, focusCell_ % n};
    switch (event->key()) {
    case Qt::Key_Left: col = std::max(0, col - 1); break;
    case Qt::Key_Right: col = std::min(n - 1, col + 1); break;
    case Qt::Key_Up: row = std::max(0, row - 1); break;
    case Qt::Key_Down: row = std::min(n - 1, row + 1); break;
    case Qt::Key_Space:
    case Qt::Key_Return: model_.activate(focusCell_); return;
    case Qt::Key_Escape: model_.clearSelection(); return;
    default: QWidget::keyPressEvent(event); return;
    }
    focusCell_ = row * n + col;
    updateAccessibleDescription();
    update();
}

bool BoardView::event(QEvent* event)
{
    if (event->type() == QEvent::ToolTip) {
        const auto* help = static_cast<QHelpEvent*>(event);
        const auto index = hit(help->pos());
        if (index >= 0) { QToolTip::showText(help->globalPos(), model_.tileDescription(index), this); }
        else { QToolTip::hideText(); }
        return true;
    }
    return QWidget::event(event);
}

void BoardView::updateAccessibleDescription()
{
    const auto n = static_cast<int>(model_.frame().state.width);
    const auto index = std::clamp(focusCell_, 0, n * n - 1);
    setAccessibleDescription(tr("Row %1, column %2, %3. Use arrow keys and Space to select tiles.")
        .arg(index / n + 1).arg(index % n + 1).arg(model_.tileDescription(index)));
}

}
