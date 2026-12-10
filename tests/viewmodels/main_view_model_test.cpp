#include <serenethree/main_view_model.hpp>
#include <serenethree/version.hpp>

#include <catch2/catch_session.hpp>
#include <catch2/catch_test_macros.hpp>

#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>

TEST_CASE("main view model starts playable games and applies pacing settings")
{
    serenethree::MainViewModel viewModel(false);
    CHECK(viewModel.applicationVersion().toStdString() == serenethree::version());
    REQUIRE(viewModel.ready());
    viewModel.newGame(8);
    CHECK(viewModel.frame().state.width == 8);
    viewModel.setGoalTarget(100);
    CHECK(viewModel.preferences().goalTarget == 60);
    viewModel.setHintDelay(0);
    CHECK(viewModel.preferences().hintDelay == 5);
    viewModel.setPortraitScale(140);
    CHECK(viewModel.preferences().portraitScale == 140);
    viewModel.toggleMute();
    CHECK(viewModel.preferences().muted);
    viewModel.activate(0);
    CHECK(viewModel.selected() == 0);
    viewModel.clearSelection();
    CHECK(viewModel.selected() == -1);
    viewModel.swap(0, 63);
    CHECK_FALSE(viewModel.busy());

    const auto beforeHint = viewModel.frame().state;
    viewModel.requestHint();
    const auto hint = viewModel.hint();
    REQUIRE(hint.first >= 0);
    REQUIRE(hint.second >= 0);
    CHECK(hint.first != hint.second);
    CHECK_FALSE(viewModel.draining());
    CHECK(viewModel.frame().state.score == beforeHint.score);
    CHECK(viewModel.frame().state.moves == beforeHint.moves);

    const auto& frame = viewModel.frame();
    const auto isMatch = [&](int from, int to) {
        const auto color = frame.tiles[from].color;
        const auto at = [&](int index) { return index == from ? frame.tiles[to].color
                : index == to ? color : frame.tiles[index].color; };
        for (int row = 0; row < 8; ++row) {
            for (int column = 0; column < 8; ++column) {
                const int i = row * 8 + column;
                if ((column < 6 && at(i) == at(i + 1) && at(i) == at(i + 2))
                    || (row < 6 && at(i) == at(i + 8) && at(i) == at(i + 16))) { return true; }
            }
        }
        return false;
    };

    REQUIRE(isMatch(hint.first, hint.second));
    viewModel.swap(hint.first, hint.second);
    REQUIRE(viewModel.busy());
    QEventLoop loop;
    QObject::connect(&viewModel, &serenethree::MainViewModel::changed, &loop, [&] {
        if (!viewModel.busy()) { loop.quit(); }
    });
    QTimer::singleShot(8000, &loop, &QEventLoop::quit);
    loop.exec();
    CHECK_FALSE(viewModel.busy());
    CHECK(viewModel.frame().state.moves == 1);
    CHECK(viewModel.frame().state.score > 0);
    CHECK(viewModel.hint().first == -1);
}

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    return Catch::Session().run(argc, argv);
}
