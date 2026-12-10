#include "main_window.hpp"
#include "board_view.hpp"

#include <serenethree/main_view_model.hpp>
#include <titania/application.hpp>
#include <titania/icons.hpp>
#include <titania/settings_window.hpp>

#include <QApplication>
#include <QBoxLayout>
#include <QCloseEvent>
#include <QFormLayout>
#include <QFutureWatcher>
#include <QLabel>
#include <QLocale>
#include <QMenuBar>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QScreen>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStatusBar>
#include <QToolBar>

#include <array>

namespace serenethree::ui {
namespace {

QLabel* label(QWidget* parent, const QString& text = {})
{
    auto* result = new QLabel(text, parent);
    result->setWordWrap(true);
    result->setTextFormat(Qt::PlainText);
    return result;
}

QLabel* caption(QWidget* parent, const QString& text)
{
    auto* result = label(parent, text);
    result->setForegroundRole(QPalette::PlaceholderText);
    return result;
}

void changeText(QLabel* target, const QString& text)
{
    if (target->text() != text) { target->setText(text); }
}

QVBoxLayout* card(QBoxLayout* cards, QWidget* parent)
{
    auto* container = new QWidget(parent);
    container->setBackgroundRole(QPalette::Base);
    container->setAutoFillBackground(true);
    auto* layout = new QVBoxLayout(container);
    layout->setContentsMargins(16, 12, 16, 12);
    layout->setSpacing(4);
    cards->addWidget(container, 1);
    return layout;
}

QSpinBox* field(QFormLayout* layout, int min, int max, int step, const QString& suffix,
                const QString& title, QWidget* parent)
{
    auto* input = new QSpinBox(parent);
    input->setRange(min, max);
    input->setSingleStep(step);
    input->setSuffix(suffix);
    input->setKeyboardTracking(false);
    layout->addRow(title, input);
    return input;
}

}

MainWindow::MainWindow(MainViewModel& viewModel, QWidget* parent)
    : QMainWindow(parent), viewModel_(viewModel)
{
    setWindowTitle(titania::identity().name);
    setMinimumSize(620, 580);
    auto* content = new QWidget(this);
    setCentralWidget(content);
    layout_ = new QBoxLayout(QBoxLayout::LeftToRight, content);
    layout_->setContentsMargins(28, 24, 28, 24);
    layout_->setSpacing(24);

    panel_ = new QWidget(content);
    auto* panelLayout = new QVBoxLayout(panel_);
    panelLayout->setContentsMargins(0, 0, 0, 0);
    panelLayout->setSpacing(12);

    auto* heading = label(panel_, tr("Serene Three"));
    auto headingFont = heading->font();
    headingFont.setPointSizeF(headingFont.pointSizeF() * 1.57);
    headingFont.setWeight(QFont::DemiBold);
    heading->setFont(headingFont);
    panelLayout->addWidget(heading);

    auto* metricsHost = new QWidget(panel_);
    metrics_ = new QBoxLayout(QBoxLayout::TopToBottom, metricsHost);
    metrics_->setContentsMargins(0, 0, 0, 0);
    metrics_->setSpacing(8);
    panelLayout->addWidget(metricsHost);

    auto* scoreCard = card(metrics_, metricsHost);
    scoreCard->addWidget(caption(metricsHost, tr("Score")));
    auto* scoreRow = new QHBoxLayout;
    scoreRow->setSpacing(8);
    score_ = label(metricsHost);
    score_->setObjectName(QStringLiteral("score"));
    score_->setWordWrap(false);
    scoreRow->addWidget(score_, 1);
    chain_ = caption(metricsHost, {});
    chain_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    scoreRow->addWidget(chain_);
    scoreCard->addLayout(scoreRow);
    best_ = caption(metricsHost, {});
    scoreCard->addWidget(best_);

    auto* goalCard = card(metrics_, metricsHost);
    goalCard->addWidget(caption(metricsHost, tr("Color goal")));
    auto* goalRow = new QHBoxLayout;
    goalRow->setSpacing(8);
    goalSwatch_ = new QLabel(metricsHost);
    goalSwatch_->setFixedSize(22, 22);
    goalRow->addWidget(goalSwatch_);
    goal_ = label(metricsHost);
    goalRow->addWidget(goal_, 1);
    goalCard->addLayout(goalRow);
    goalProgress_ = new QProgressBar(metricsHost);
    goalProgress_->setTextVisible(false);
    goalProgress_->setFixedHeight(6);
    goalProgress_->setAccessibleName(tr("Color goal progress"));
    goalCard->addWidget(goalProgress_);
    goals_ = caption(metricsHost, {});
    goalCard->addWidget(goals_);

    auto* challengeCard = card(metrics_, metricsHost);
    challengeCard->addWidget(caption(metricsHost, tr("Challenge")));
    challenge_ = label(metricsHost);
    challengeCard->addWidget(challenge_, 1);
    challenges_ = caption(metricsHost, {});
    challengeCard->addWidget(challenges_);

    auto* detail = new QHBoxLayout;
    detail->setSpacing(8);
    twist_ = caption(panel_, {});
    note_ = label(panel_);
    note_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    detail->addWidget(twist_, 1);
    detail->addWidget(note_, 1);
    panelLayout->addLayout(detail);

    newGame_ = new QPushButton(titania::fluentIcon(titania::glyph::refresh), tr("New Game"), panel_);
    newGame_->setMinimumHeight(32);
    newGame_->setToolTip(tr("New Game (Ctrl+N)"));
    showHint_ = new QPushButton(tr("Show Hint"), panel_);
    showHint_->setMinimumHeight(32);
    showHint_->setToolTip(tr("Show a possible move (H)"));
    auto* gameActions = new QHBoxLayout;
    gameActions->setSpacing(8);
    gameActions->addWidget(newGame_);
    gameActions->addWidget(showHint_);
    panelLayout->addLayout(gameActions);
    auto* actions = new QHBoxLayout;
    actions->setSpacing(8);
    sound_ = new QPushButton(panel_);
    sound_->setMinimumHeight(32);
    sound_->setCheckable(true);
    actions->addWidget(sound_);
    settingsButton_ = new QPushButton(titania::fluentIcon(titania::glyph::settings), tr("Settings"), panel_);
    settingsButton_->setMinimumHeight(32);
    settingsButton_->setToolTip(tr("Settings (Ctrl+,)"));
    actions->addWidget(settingsButton_);
    panelLayout->addLayout(actions);
    inputHelp_ = caption(panel_, tr("Drag to swap, or select two adjacent tiles."));
    panelLayout->addWidget(inputHelp_);

    board_ = new BoardView(viewModel_, content);
    layout_->addWidget(panel_, 0, Qt::AlignVCenter);
    layout_->addWidget(board_, 1);
    connect(newGame_, &QPushButton::clicked, this, &MainWindow::newGame);
    const auto revealHint = [this] {
        viewModel_.requestHint();
        if (viewModel_.ready() && !viewModel_.busy()) { board_->setFocus(Qt::OtherFocusReason); }
    };
    connect(showHint_, &QPushButton::clicked, this, revealHint);
    new QShortcut(QKeySequence(Qt::Key_H), this, this, revealHint);
    connect(settingsButton_, &QPushButton::clicked, this, &MainWindow::showSettings);
    connect(sound_, &QPushButton::clicked, &viewModel_, &MainViewModel::toggleMute);
    connect(&viewModel_, &MainViewModel::changed, this, &MainWindow::refresh);
    connect(&viewModel_, &MainViewModel::preferencesChanged, this, &MainWindow::refreshPreferences);
    connect(&viewModel_, &MainViewModel::restoreGeometryRequested, this, [this](const QByteArray& geometry) {
        restoreGeometry(geometry);
    });
    connect(&viewModel_, &MainViewModel::sound, this, [this](int tone) { chimes_.play(tone); });
    new QShortcut(QKeySequence::New, this, this, &MainWindow::newGame);
    new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Comma), this, this, &MainWindow::showSettings);

    resize(1120, 790);
    if (const QScreen* screen = QApplication::primaryScreen()) {
        move(screen->availableGeometry().center() - rect().center());
    }
    arrange();
    refreshPreferences();
    refresh();
}

uint32_t MainWindow::preferredBoardWidth() const
{
    return height() > width() ? 8 : 12;
}

void MainWindow::arrange()
{
    if (!layout_) { return; }
    const bool narrow = width() < 800 || preferredBoardWidth() == 8;
    layout_->setDirection(narrow ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    layout_->setAlignment(panel_, narrow ? Qt::Alignment{} : Qt::AlignVCenter);
    layout_->setSpacing(narrow ? 12 : 24);
    layout_->setContentsMargins(narrow ? 16 : 28, 16, narrow ? 16 : 28, 16);
    panel_->setFixedWidth(narrow ? width() - 32 : std::clamp(width() / 4, 240, 292));
    metrics_->setDirection(narrow ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
    inputHelp_->setVisible(!narrow || height() >= 680);
    QFont font = QFont();
    const double scale = preferredBoardWidth() == 8 ? viewModel_.preferences().portraitScale / 100.0 : 1.0;
    font.setPointSizeF(font.pointSizeF() * (narrow ? 1.65 : 2.35) * scale);
    font.setWeight(QFont::DemiBold);
    score_->setFont(font);
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);
    arrange();
}

void MainWindow::changeEvent(QEvent* event)
{
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::ActivationChange) { viewModel_.setActive(isActiveWindow()); }
}

void MainWindow::newGame()
{
    if (!viewModel_.ready() || viewModel_.busy()) { return; }
    if (viewModel_.frame().state.moves > 0) {
        QMessageBox prompt(QMessageBox::Question, tr("Start a new game?"),
                           tr("The current run will end. Your best score will be kept."),
                           QMessageBox::NoButton, this);
        auto* start = prompt.addButton(tr("New Game"), QMessageBox::AcceptRole);
        const auto cancel = prompt.addButton(QMessageBox::Cancel);
        prompt.setDefaultButton(cancel);
        prompt.exec();
        if (prompt.clickedButton() != start) { return; }
    }
    viewModel_.newGame(preferredBoardWidth());
    board_->setFocus(Qt::OtherFocusReason);
}

void MainWindow::showSettings()
{
    if (!settings_) {
        settings_ = new titania::SettingsWindow(this);
        auto* section = settings_->addSection(tr("Calm pacing"));
        auto* form = new QFormLayout;
        form->setHorizontalSpacing(16);
        form->setVerticalSpacing(8);
        section->addLayout(form);
        goalSetting_ = field(form, 5, 60, 1, tr(" tiles"), tr("Goal target"), settings_);
        hintSetting_ = field(form, 5, 60, 1, tr(" s"), tr("Hint delay"), settings_);
        scaleSetting_ = field(form, 100, 150, 5, tr("%"), tr("Portrait header size"), settings_);
        connect(goalSetting_, &QSpinBox::valueChanged, &viewModel_, &MainViewModel::setGoalTarget);
        connect(hintSetting_, &QSpinBox::valueChanged, &viewModel_, &MainViewModel::setHintDelay);
        connect(scaleSetting_, &QSpinBox::valueChanged, &viewModel_, &MainViewModel::setPortraitScale);
        refreshPreferences();
    }
    settings_->present();
}

void MainWindow::refreshPreferences()
{
    const auto options = viewModel_.preferences();
    sound_->setChecked(!options.muted);
    sound_->setText(options.muted ? tr("Sound off") : tr("Sound on"));
    if (options.muted) { chimes_.stop(); }
    if (settings_) {
        const QSignalBlocker ignoreGoal(goalSetting_), ignoreHint(hintSetting_), ignoreScale(scaleSetting_);
        goalSetting_->setValue(options.goalTarget);
        hintSetting_->setValue(options.hintDelay);
        scaleSetting_->setValue(options.portraitScale);
    }
    arrange();
}

void MainWindow::refresh()
{
    const auto& frame = viewModel_.frame();
    const auto& state = frame.state;
    const auto ready = viewModel_.ready();
    const auto numbers = QLocale();
    changeText(score_, numbers.toString(state.score));
    changeText(best_, tr("Best %1").arg(numbers.toString(state.best)));
    changeText(goal_, viewModel_.goalText());
    const qreal dpr = goalSwatch_->devicePixelRatioF();
    if (swatchColor_ != state.goal_color || swatchDpr_ != dpr) {
        goalSwatch_->setPixmap(BoardView::colorSwatch(static_cast<uint8_t>(state.goal_color), dpr));
        swatchColor_ = state.goal_color;
        swatchDpr_ = dpr;
    }
    changeText(goals_, tr("Completed %1").arg(numbers.toString(state.goals)));
    changeText(challenge_, viewModel_.challengeText());
    changeText(challenges_, tr("Completed %1").arg(numbers.toString(state.challenges)));
    changeText(twist_, viewModel_.twistText());
    goalProgress_->setMaximum(viewModel_.preferences().goalTarget);
    goalProgress_->setValue(std::min(static_cast<int>(state.goal_progress), goalProgress_->maximum()));
    changeText(chain_, frame.multiplier > 1 ? tr("×%1").arg(frame.multiplier)
                                          : state.next_double != 0 ? tr("Next ×2") : QString{});
    score_->setForegroundRole(viewModel_.draining() ? QPalette::PlaceholderText : QPalette::WindowText);
    changeText(note_, viewModel_.notice().isEmpty() && viewModel_.draining()
        ? tr("Match to stop score drain") : viewModel_.notice());
    newGame_->setEnabled(ready && !viewModel_.busy());
    showHint_->setEnabled(ready && !viewModel_.busy());
    sound_->setEnabled(ready);
    settingsButton_->setEnabled(ready);
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (savedForClose_ || !viewModel_.ready()) {
        if (settings_) { settings_->close(); }
        event->accept();
        return;
    }
    event->ignore();
    if (closing_) { return; }
    closing_ = true;
    setEnabled(false);
    viewModel_.setActive(false);
    if (settings_) { settings_->close(); }
    auto* watcher = new QFutureWatcher<QSettings::Status>(this);
    connect(watcher, &QFutureWatcher<QSettings::Status>::finished, this, [this, watcher] {
        const auto result = watcher->result();
        watcher->deleteLater();
        if (result != QSettings::NoError) {
            QMessageBox::warning(this, tr("Run could not be saved"),
                                 tr("The latest changes could not be saved. The previous saved run is still available."));
        }
        savedForClose_ = true;
        close();
    });
    watcher->setFuture(viewModel_.saveForClose(saveGeometry()));
}

bool MainWindow::smokeTest()
{
    if (!board_->isVisible() || !viewModel_.ready() || viewModel_.frame().state.width != 12
        || palette().window().color().lightness() >= 128 || !score_->isVisible()
        || findChild<QMenuBar*>() || findChild<QToolBar*>() || findChild<QStatusBar*>()) {
        return false;
    }
    newGame_->click();
    showHint_->click();
    if (viewModel_.hint().first < 0 || viewModel_.draining() || goalSwatch_->pixmap().isNull()) { return false; }
    settingsButton_->click();
    const bool shown = settings_ && settings_->isVisible() && goalSetting_->value() == 20;
    if (shown) { goalSetting_->setValue(25); }
    if (settings_) { settings_->close(); }
    return shown && viewModel_.preferences().goalTarget == 25 && viewModel_.frame().state.score == 0;
}

}
