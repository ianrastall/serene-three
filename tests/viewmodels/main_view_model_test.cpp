#include <serenethree/main_view_model.hpp>
#include <serenethree/version.hpp>

#include <catch2/catch_session.hpp>
#include <catch2/catch_test_macros.hpp>

#include <QCoreApplication>

TEST_CASE("main view model reports version and status")
{
    const serenethree::MainViewModel viewModel;
    CHECK(viewModel.version().toStdString() == serenethree::version());
    CHECK(viewModel.status() == QStringLiteral("Ready"));
}

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    return Catch::Session().run(argc, argv);
}
