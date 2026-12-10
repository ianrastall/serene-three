#pragma once

#include <QByteArray>

#include <array>

namespace serenethree::ui {

class Chimes {
public:
    Chimes();
    ~Chimes();
    void play(int tone) const;
    void stop() const;

private:
    std::array<QByteArray, 10> waves_;
};

}
