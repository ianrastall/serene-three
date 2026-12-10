#include <serenethree/main_view_model.hpp>
#include <serenethree/version.hpp>

serenethree::MainViewModel::MainViewModel(QObject* parent)
    : QObject(parent)
    , status_(QStringLiteral("Ready"))
{
}

QString serenethree::MainViewModel::applicationVersion()
{
    const auto value = serenethree::version();
    return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size()));
}

QString serenethree::MainViewModel::version() const
{
    return applicationVersion();
}

QString serenethree::MainViewModel::status() const
{
    return status_;
}

void serenethree::MainViewModel::setStatus(const QString& status)
{
    if (status_ != status) {
        status_ = status;
        emit statusChanged();
    }
}
