#pragma once

#include <serenethree/core.hpp>

#include <QByteArray>
#include <QFuture>
#include <QObject>
#include <QSettings>
#include <QString>
#include <QTimer>

namespace serenethree {

class MainViewModel final : public QObject {
    Q_OBJECT

public:
    enum Tone { tap, swapTone, blocked, goal, firstChime };
    struct Preferences {
        int goalTarget = 20;
        int hintDelay = 15;
        int portraitScale = 140;
        bool muted = false;
    };

    explicit MainViewModel(bool persistent = true, QObject* parent = nullptr);
    static QString applicationVersion();

    [[nodiscard]] const st_frame& frame() const { return frame_; }
    [[nodiscard]] Preferences preferences() const { return preferences_; }
    [[nodiscard]] int selected() const { return selected_; }
    [[nodiscard]] std::pair<int, int> hint() const { return hint_; }
    [[nodiscard]] bool ready() const { return ready_; }
    [[nodiscard]] bool busy() const { return !frames_.empty(); }
    [[nodiscard]] bool draining() const { return drainTimer_.isActive(); }
    [[nodiscard]] QString notice() const { return notice_; }
    [[nodiscard]] QString challengeText() const;
    [[nodiscard]] QString goalText() const;
    [[nodiscard]] QString twistText() const;
    [[nodiscard]] QString tileDescription(int index) const;

    void load(uint32_t initialWidth);
    void newGame(uint32_t width);
    void activate(int index);
    void swap(int from, int to);
    void clearSelection();
    void requestHint();
    void setActive(bool active);
    void setGoalTarget(int target);
    void setHintDelay(int seconds);
    void setPortraitScale(int percent);
    void toggleMute();
    QFuture<QSettings::Status> saveForClose(const QByteArray& geometry);

signals:
    void changed();
    void frameAdvanced();
    void preferencesChanged();
    void restoreGeometryRequested(const QByteArray& geometry);
    void sound(int tone);

private:
    void nextFrame();
    void playerActivity();
    void scheduleHint();
    void chooseHint();
    void showIdleHint();
    void playTone(int tone);
    void queueSave();
    void showNotice(const QString& notice);

    Game game_;
    st_frame frame_;
    Preferences preferences_;
    QTimer hintTimer_;
    QTimer drainTimer_;
    QTimer animation_;
    QTimer noticeTimer_;
    std::vector<st_frame> frames_;
    size_t frameIndex_ = 0;
    int selected_ = -1;
    std::pair<int, int> hint_{-1, -1};
    bool persistent_;
    bool ready_ = false;
    bool active_ = false;
    QString notice_;
};

}
