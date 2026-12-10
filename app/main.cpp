#include "main_window.hpp"

#include <serenethree/main_view_model.hpp>
#include <titania/application.hpp>

#include <QApplication>
#include <QCommandLineParser>
#include <QTimer>

int main(int argc, char* argv[])
{
    const titania::AppIdentity identity{
        QStringLiteral("Serene Three"),
        QStringLiteral("Titania.SereneThree"),
        serenethree::MainViewModel::applicationVersion(),
        QStringLiteral("MIT"),
    };
    titania::prepareProcess(identity);
    QApplication app(argc, argv);
    titania::initialize(app, identity);

    QCommandLineParser arguments;
    arguments.addHelpOption();
    arguments.addVersionOption();
    QCommandLineOption smokeTest(QStringLiteral("smoke-test"));
    smokeTest.setFlags(QCommandLineOption::HiddenFromHelp);
    arguments.addOption(smokeTest);
    arguments.process(app);

    const bool smoke = arguments.isSet(smokeTest);
    serenethree::MainViewModel viewModel(!smoke);
    serenethree::ui::MainWindow window(viewModel);
    window.show();

    if (smoke) {
        QTimer::singleShot(0, &app, [&] { app.exit(window.smokeTest() ? 0 : 1); });
    } else {
        QTimer::singleShot(0, &window, [&] { viewModel.load(window.preferredBoardWidth()); });
    }
    return app.exec();
}
