#pragma once
#include <QtMultimedia/QAudioSink>
#include <memory>
struct Audio {
    std::unique_ptr<QAudioSink> out;
    QIODevice *io = nullptr;
    double noise = 0, phase = 0;
    double rain = 0, wind = 0, rumble = 0, low = 0, amb = 0;
    double shore = 0, woods = 0, port = 0, market = 0, hammer = 0, steps = 0, nightfall = 0;
    int tone = 0, left = 0;
    unsigned seed = 99;
    void init();
    void play(int kind);
    void stream(const std::array<int, 5> &v, int weather, bool water);
};
