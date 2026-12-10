#pragma once

#include <QElapsedTimer>
#include <QPixmap>
#include <QPointF>
#include <QTimer>
#include <QWidget>

#include <cstdint>

namespace serenethree {
class MainViewModel;

namespace ui {
class BoardView final : public QWidget {
public:
    explicit BoardView(MainViewModel& model, QWidget* parent = nullptr);
    QSize sizeHint() const override;
    static QPixmap colorSwatch(uint8_t index, qreal devicePixelRatio);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    bool event(QEvent* event) override;

private:
    [[nodiscard]] QRectF playArea() const;
    [[nodiscard]] int hit(QPointF point) const;
    void animateFrame();
    void updateAccessibleDescription();

    MainViewModel& model_;
    QTimer paintTimer_;
    QElapsedTimer motion_;
    int duration_ = 0;
    int focusCell_ = 0;
    int pressed_ = -1;
    QPointF pressedAt_;
};
}
}
