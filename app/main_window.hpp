#pragma once

#include "chimes.hpp"

#include <QMainWindow>
#include <QPointer>

class QBoxLayout;
class QLabel;
class QProgressBar;
class QPushButton;
class QSpinBox;

namespace titania { class SettingsWindow; }

namespace serenethree {
class MainViewModel;

namespace ui {
class BoardView;

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(MainViewModel& viewModel, QWidget* parent = nullptr);
    [[nodiscard]] bool smokeTest();
    [[nodiscard]] uint32_t preferredBoardWidth() const;

protected:
    void closeEvent(QCloseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void newGame();
    void showSettings();
    void refreshPreferences();
    void refresh();
    void arrange();

    MainViewModel& viewModel_;
    Chimes chimes_;
    BoardView* board_{};
    QWidget* panel_{};
    QBoxLayout* layout_{};
    QBoxLayout* metrics_{};
    QLabel* score_{};
    QLabel* best_{};
    QLabel* chain_{};
    QLabel* goal_{};
    QLabel* goalSwatch_{};
    QLabel* goals_{};
    QLabel* challenge_{};
    QLabel* challenges_{};
    QLabel* twist_{};
    QLabel* note_{};
    QLabel* inputHelp_{};
    QProgressBar* goalProgress_{};
    QPushButton* newGame_{};
    QPushButton* showHint_{};
    QPushButton* sound_{};
    QPushButton* settingsButton_{};
    QPointer<titania::SettingsWindow> settings_;
    QSpinBox* goalSetting_{};
    QSpinBox* hintSetting_{};
    QSpinBox* scaleSetting_{};
    uint32_t swatchColor_ = 0;
    qreal swatchDpr_ = 0;
    bool closing_ = false;
    bool savedForClose_ = false;
};
}
}
