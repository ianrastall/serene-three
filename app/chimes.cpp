#include "chimes.hpp"

#include <Windows.h>
#include <mmsystem.h>

#include <cmath>
#include <numbers>

namespace serenethree::ui {
namespace {

void littleEndian(QByteArray& bytes, uint32_t number, int size)
{
    for (int i = 0; i < size; ++i) {
        bytes.append(static_cast<char>((number >> (8 * i)) & 0xff));
    }
}

QByteArray tone(double frequency, double duration, double decay, double overtone, double volume)
{
    constexpr uint32_t rate = 44100;
    const auto count = static_cast<uint32_t>(rate * duration);
    QByteArray wave("RIFF", 4);
    wave.reserve(44 + 2 * count);
    littleEndian(wave, 36 + 2 * count, 4);
    wave.append("WAVEfmt ", 8);
    littleEndian(wave, 16, 4);
    littleEndian(wave, 1, 2);
    littleEndian(wave, 1, 2);
    littleEndian(wave, rate, 4);
    littleEndian(wave, rate * 2, 4);
    littleEndian(wave, 2, 2);
    littleEndian(wave, 16, 2);
    wave.append("data", 4);
    littleEndian(wave, 2 * count, 4);
    for (uint32_t i = 0; i < count; ++i) {
        const double t = static_cast<double>(i) / rate;
        const double attack = (std::min)(t / 0.018, 1.0);
        const double release = (std::min)((duration - t) / 0.032, 1.0);
        const double phase = 2 * std::numbers::pi * frequency * t;
        const double harmonic = (1 - overtone) * std::sin(phase) + overtone * std::sin(phase * 2);
        const auto sample = static_cast<int16_t>(
            harmonic * std::exp(-t * decay) * attack * release * 32767 * volume * 0.5);
        littleEndian(wave, static_cast<uint16_t>(sample), 2);
    }
    return wave;
}

}

Chimes::Chimes()
{
    waves_[0] = tone(146.83, 0.07, 45, 0, 0.066);
    waves_[1] = tone(164.81, 0.10, 34, 0.04, 0.077);
    waves_[2] = tone(110, 0.09, 40, 0, 0.066);
    waves_[3] = tone(329.63, 0.48, 5.5, 0.08, 0.121);
    constexpr std::array notes{196.00, 220.00, 246.94, 293.66, 329.63, 392.00};
    for (size_t i = 0; i < notes.size(); ++i) {
        waves_[i + 4] = tone(notes[i], 0.40, 7.5, 0.05, 0.11);
    }
}

Chimes::~Chimes()
{
    stop();
}

void Chimes::play(int index) const
{
    if (index < 0 || index >= static_cast<int>(waves_.size())) { return; }
    PlaySoundA(waves_[static_cast<size_t>(index)].constData(), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

void Chimes::stop() const
{
    PlaySoundA(nullptr, nullptr, 0);
}

}
