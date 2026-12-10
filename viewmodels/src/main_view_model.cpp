#include <serenethree/main_view_model.hpp>
#include <serenethree/version.hpp>

#include <titania/settings.hpp>

#include <QFutureWatcher>
#include <QLocale>
#include <QRandomGenerator>

#include <algorithm>
#include <array>

namespace serenethree {
namespace {

const QString runKey = QStringLiteral("game/run");
const QString geometryKey = QStringLiteral("window/geometry");
const QString goalKey = QStringLiteral("game/goalTarget");
const QString hintKey = QStringLiteral("game/hintDelay");
const QString scaleKey = QStringLiteral("game/portraitHeaderScale");
const QString muteKey = QStringLiteral("game/muted");

const std::array colors{
    QStringLiteral("Slate"), QStringLiteral("Sage"), QStringLiteral("Terracotta"),
    QStringLiteral("Ochre"), QStringLiteral("Plum"), QStringLiteral("Taupe")
};
const std::array challenges{
    QStringLiteral("Make three matches of 4+"), QStringLiteral("Make three cascades"),
    QStringLiteral("Make a match of 5"), QStringLiteral("Make two matches in one swap")
};
const std::array challengeTargets{3, 3, 1, 1};
const std::array dotNotes{
    QStringLiteral("Slate dot clears nearby slate tiles"), QStringLiteral("Sage dot clears ten tiles"),
    QStringLiteral("Terracotta dot reshuffles the board"), QStringLiteral("Ochre dot doubles the next match"),
    QStringLiteral("Plum dot clears its row"), QStringLiteral("Taupe dot clears its column")
};
const std::array specials{
    QString{}, QStringLiteral("row clear"), QStringLiteral("column clear"),
    QStringLiteral("burst"), QStringLiteral("prism"), QStringLiteral("color dot")
};

QByteArray bytesFor(const Game& game)
{
    const auto save = game.save();
    return QByteArray(reinterpret_cast<const char*>(save.data()), static_cast<qsizetype>(save.size()));
}

}

MainViewModel::MainViewModel(bool persistent, QObject* parent)
    : QObject(parent), game_(12, QRandomGenerator::global()->generate64()),
      frame_(game_.snapshot()), persistent_(persistent), ready_(!persistent)
{
    for (QTimer* timer : {&hintTimer_, &animation_, &noticeTimer_}) { timer->setSingleShot(true); }
    drainTimer_.setInterval(500);
    connect(&animation_, &QTimer::timeout, this, &MainViewModel::nextFrame);
    connect(&hintTimer_, &QTimer::timeout, this, &MainViewModel::showIdleHint);
    connect(&noticeTimer_, &QTimer::timeout, this, [this] {
        notice_.clear();
        emit changed();
    });
    connect(&drainTimer_, &QTimer::timeout, this, [this] {
        if (busy() || frame_.state.score == 0) { return; }
        game_.drain();
        frame_ = game_.snapshot();
        emit changed();
    });
}

QString MainViewModel::applicationVersion()
{
    const auto version = serenethree::version();
    return QString::fromUtf8(version.data(), static_cast<qsizetype>(version.size()));
}

void MainViewModel::load(uint32_t initialWidth)
{
    if (!persistent_ || ready_) { return; }
    auto* watcher = new QFutureWatcher<QVariantMap>(this);
    connect(watcher, &QFutureWatcher<QVariantMap>::finished, this, [this, watcher, initialWidth] {
        const auto values = watcher->result();
        watcher->deleteLater();
        const auto geometry = values.value(geometryKey).toByteArray();
        if (!geometry.isEmpty()) { emit restoreGeometryRequested(geometry); }
        preferences_ = {
            std::clamp(values.value(goalKey).toInt(), 5, 60),
            std::clamp(values.value(hintKey).toInt(), 5, 60),
            std::clamp(values.value(scaleKey).toInt(), 100, 150),
            values.value(muteKey).toBool()
        };
        const auto bytes = values.value(runKey).toByteArray();
        if (bytes.isEmpty() || !game_.restore({reinterpret_cast<const uint8_t*>(bytes.constData()),
                                                static_cast<size_t>(bytes.size())})) {
            game_.reset(initialWidth, QRandomGenerator::global()->generate64());
            if (!bytes.isEmpty()) { showNotice(tr("The saved run was unreadable. A new board is ready.")); }
        }
        frame_ = game_.snapshot();
        ready_ = true;
        emit preferencesChanged();
        emit changed();
        scheduleHint();
    });
    watcher->setFuture(titania::readSettings({
        {runKey, QByteArray{}}, {geometryKey, QByteArray{}}, {goalKey, 20},
        {hintKey, 15}, {scaleKey, 140}, {muteKey, false}
    }));
}

void MainViewModel::newGame(uint32_t width)
{
    if (!ready_) { return; }
    animation_.stop();
    frames_.clear();
    drainTimer_.stop();
    noticeTimer_.stop();
    notice_.clear();
    selected_ = -1;
    game_.reset(width, QRandomGenerator::global()->generate64());
    frame_ = game_.snapshot();
    playerActivity();
    queueSave();
    emit changed();
}

QString MainViewModel::challengeText() const
{
    const auto index = frame_.state.challenge;
    return tr("%1  ·  %2 / %3").arg(challenges[index])
        .arg(frame_.state.challenge_progress).arg(challengeTargets[index]);
}

QString MainViewModel::goalText() const
{
    return tr("%1 tiles  ·  %2 / %3").arg(colors[frame_.state.goal_color - 1])
        .arg(std::min(frame_.state.goal_progress, static_cast<uint32_t>(preferences_.goalTarget)))
        .arg(preferences_.goalTarget);
}

QString MainViewModel::twistText() const
{
    switch (frame_.state.twist) {
    case 1: return tr("Five colors · No new %1 tiles").arg(colors[frame_.state.skipped - 1].toLower());
    case 2: return tr("Sideways drift · Tiles slide left");
    case 3: return tr("Double goal · Goal tiles count twice");
    default: return tr("Calm flow");
    }
}

QString MainViewModel::tileDescription(int index) const
{
    const auto tile = frame_.tiles[index];
    QString description = colors[tile.color - 1];
    if (tile.kind != 0) { description += tr(", %1").arg(specials[tile.kind]); }
    if (tile.locked != 0) { description += tr(", anchored"); }
    return description;
}

void MainViewModel::activate(int index)
{
    if (!ready_ || busy() || index < 0 || index >= static_cast<int>(frame_.state.width * frame_.state.width)) {
        return;
    }
    playerActivity();
    if (selected_ == index) {
        selected_ = -1;
    } else if (selected_ >= 0) {
        const auto width = static_cast<int>(frame_.state.width);
        if (std::abs(selected_ / width - index / width) + std::abs(selected_ % width - index % width) == 1) {
            swap(selected_, index);
            return;
        }
        selected_ = index;
        playTone(tap);
    } else {
        selected_ = index;
        playTone(tap);
    }
    emit changed();
}

void MainViewModel::swap(int from, int to)
{
    if (!ready_ || busy() || from < 0 || to < 0) { return; }
    selected_ = -1;
    playerActivity();
    const auto width = static_cast<int>(frame_.state.width);
    if (from >= width * width || to >= width * width
        || std::abs(from / width - to / width) + std::abs(from % width - to % width) != 1) {
        emit changed();
        return;
    }
    auto [outcome, frames] = game_.play(static_cast<uint32_t>(from), static_cast<uint32_t>(to),
                                       static_cast<uint32_t>(preferences_.goalTarget));
    if (outcome == Outcome::anchored) {
        playTone(blocked);
        showNotice(tr("Clear a match next to an anchored tile to unlock it."));
        emit changed();
        return;
    }
    if (outcome == Outcome::matched) {
        drainTimer_.stop();
        queueSave();
    }
    if (!frames.empty()) {
        hintTimer_.stop();
        frames_ = std::move(frames);
        frameIndex_ = 0;
        playTone(swapTone);
        nextFrame();
    } else {
        emit changed();
    }
}

void MainViewModel::nextFrame()
{
    if (frameIndex_ == frames_.size()) {
        frames_.clear();
        frame_ = game_.snapshot();
        scheduleHint();
        emit changed();
        return;
    }
    const auto previousGoals = frame_.state.goals;
    frame_ = frames_[frameIndex_++];
    switch (static_cast<Stage>(frame_.stage)) {
    case Stage::acceptedSwap:
    case Stage::rejectedSwap: animation_.start(150); break;
    case Stage::clear: {
        const auto chain = static_cast<int>(frame_.multiplier);
        int chime = 0;
        for (int value = chain; value > 1; value /= 2) { ++chime; }
        playTone(frame_.state.goals > previousGoals ? goal : firstChime + chime);
        animation_.start(frame_.multiplier > 1 ? 270 : 200);
        break;
    }
    case Stage::refill:
        if (frame_.dot != 0) {
            showNotice(dotNotes[frame_.dot - 1]);
        } else if (frame_.longest >= 6) {
            showNotice(tr("A line of %1").arg(frame_.longest));
        }
        animation_.start(165);
        break;
    case Stage::shuffle:
        showNotice(tr("Board reshuffled"));
        animation_.start(380);
        break;
    default: animation_.start(0); break;
    }
    emit frameAdvanced();
    emit changed();
}

void MainViewModel::clearSelection()
{
    if (selected_ == -1) { return; }
    selected_ = -1;
    emit changed();
}

void MainViewModel::playerActivity()
{
    hint_ = {-1, -1};
    scheduleHint();
}

void MainViewModel::scheduleHint()
{
    hintTimer_.stop();
    if (active_ && ready_ && !busy()) { hintTimer_.start(preferences_.hintDelay * 1000); }
}

void MainViewModel::setActive(bool active)
{
    active_ = active;
    if (active_) {
        scheduleHint();
    } else {
        hintTimer_.stop();
        drainTimer_.stop();
        hint_ = {-1, -1};
        emit changed();
    }
}

void MainViewModel::chooseHint()
{
    if (hint_.first >= 0) { return; }
    const auto [a, b] = game_.hint();
    hint_ = {static_cast<int>(a), static_cast<int>(b)};
}

void MainViewModel::requestHint()
{
    if (!ready_ || busy()) { return; }
    selected_ = -1;
    chooseHint();
    if (!draining()) { scheduleHint(); }
    emit changed();
}

void MainViewModel::showIdleHint()
{
    chooseHint();
    if (!draining()) { drainTimer_.start(); }
    emit changed();
}

void MainViewModel::setGoalTarget(int target)
{
    preferences_.goalTarget = std::clamp(target, 5, 60);
    queueSave();
    emit preferencesChanged();
    emit changed();
}

void MainViewModel::setHintDelay(int seconds)
{
    preferences_.hintDelay = std::clamp(seconds, 5, 60);
    playerActivity();
    queueSave();
    emit preferencesChanged();
    emit changed();
}

void MainViewModel::setPortraitScale(int percent)
{
    preferences_.portraitScale = std::clamp(percent, 100, 150);
    queueSave();
    emit preferencesChanged();
    emit changed();
}

void MainViewModel::toggleMute()
{
    preferences_.muted = !preferences_.muted;
    queueSave();
    emit preferencesChanged();
}

void MainViewModel::playTone(int tone)
{
    if (!preferences_.muted) { emit sound(tone); }
}

void MainViewModel::showNotice(const QString& notice)
{
    notice_ = notice;
    noticeTimer_.start(3400);
}

void MainViewModel::queueSave()
{
    if (!persistent_ || !ready_) { return; }
    auto* watcher = new QFutureWatcher<QSettings::Status>(this);
    connect(watcher, &QFutureWatcher<QSettings::Status>::finished, this, [this, watcher] {
        const auto result = watcher->result();
        watcher->deleteLater();
        if (result != QSettings::NoError) {
            showNotice(tr("The current run could not be saved."));
            emit changed();
        }
    });
    watcher->setFuture(saveForClose({}));
}

QFuture<QSettings::Status> MainViewModel::saveForClose(const QByteArray& geometry)
{
    QVariantMap settings{
        {runKey, bytesFor(game_)}, {goalKey, preferences_.goalTarget}, {hintKey, preferences_.hintDelay},
        {scaleKey, preferences_.portraitScale}, {muteKey, preferences_.muted}
    };
    if (!geometry.isEmpty()) { settings.insert(geometryKey, geometry); }
    return titania::writeSettings(std::move(settings));
}

}
