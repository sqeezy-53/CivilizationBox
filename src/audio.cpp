#include "audio.h"
#include "world.h"
#include <QtMultimedia/QAudioDevice>
#include <QtMultimedia/QMediaDevices>
#include <cmath>
void Audio::init() {
    auto d = QMediaDevices::defaultAudioOutput();
    if (d.isNull())
        return;
    QAudioFormat f;
    f.setSampleRate(48000);
    f.setChannelCount(2);
    f.setSampleFormat(QAudioFormat::Int16);
    if (!d.isFormatSupported(f))
        return;
    out = std::make_unique<QAudioSink>(d, f);
    out->setBufferSize(24576);
    io = out->start();
}
void Audio::play(int kind) {
    tone = kind;
    left = kind == 1 ? 3240 : 9600;
}
void Audio::stream(const std::array<int, 5> &v, int weather, bool water) {
    if (!io || !out)
        return;
    int n = std::min<qsizetype>(out->bytesFree() / 4, 6144);
    if (n <= 0)
        return;
    qint16 buf[12288];
    constexpr double notes[]{261.63, 329.63, 392, 493.88, 440,    392, 329.63, 293.66,
                             220,    329.63, 392, 523.25, 493.88, 392, 293.66, 246.94};
    for (int i = 0; i < n; i++) {
        double t = phase / 48000.;
        phase++;
        double beat = fmod(t, 1.8), note = notes[int(t / 1.8) % 16];
        double music =
            sin(beat * 1.74533) * (.19 * sin(6.283185 * note * t) + .09 * sin(3.141593 * note * t) +
                                   .04 * sin(12.56637 * note * t));
        seed = seed * 1664525u + 1013904223u;
        double white = seed / 2147483648. - 1;
        noise = .98 * noise + .02 * white;
        rain += ((weather == Thunderstorm || weather == Downpour ? 1.
                  : weather == Drizzle                           ? .42
                                                                 : 0.) -
                 rain) *
                .000048;
        wind += ((weather == Snowstorm || weather == Thunderstorm ? 1.
                  : weather == Overcast                           ? .23
                                                                  : 0.) -
                 wind) *
                .00003;
        low += .005 * (noise - low);
        rumble *= .999978;
        amb += (v[2] - amb) * .0004;
        double env = noise * (water ? .83 : .44) * (.75 + .25 * sin(t * 1.1)) +
                     rain * (.16 * white + .63 * noise) + wind * low * (1.9 + .7 * sin(.73 * t)) +
                     rumble * (low * 5 + .09 * sin(257 * t));
        env += shore * noise * (.58 + .45 * sin(t * 1.34)) + woods * white * (.025 + .016 * sin(t * 2.7));
        env += port * noise * .8 * pow(max(0., sin(4.5 * t)), 4) + market * low * (1 + .6 * sin(1130 * t));
        env +=
            hammer * .15 * sin(4500 * t) * exp(-32 * fmod(t, .81)) + steps * noise * exp(-19 * fmod(t, .43));
        env += nightfall * .018 * sin(13100 * t) * pow(max(0., sin(t * 19)), 3);
        if (fmod(t, 13) < .28)
            env += (.015 + woods * .08) * (1 - nightfall) *
                   sin(6.283185 * (1850 + 800 * fmod(t, 13)) * fmod(t, 13)) * sin(fmod(t, 13) * 11.22);
        double fx = left > 0 ? .25 *
                                   sin(6.283185 *
                                       (tone == 1   ? 660
                                        : tone == 2 ? 880
                                                    : 220) *
                                       left / 48000.) *
                                   left / (tone == 1 ? 3240 : 9600)
                             : 0;
        if (left > 0 && tone >= 91) {
            double envelope = left / 9600.;
            fx = envelope * (.36 * sin(6.283185 * (88 + (tone - 91) * 27 + 130 * envelope) * left / 48000.) +
                             .52 * noise + .04 * white);
        }
        if (left > 0)
            left--;
        auto value = qint16(
            clamp((v[1] * music + amb * env + v[tone == 1 ? 4 : 3] * fx) * v[0] * 2.2, -32000., 32000.));
        buf[i * 2] = buf[i * 2 + 1] = value;
    }
    io->write(reinterpret_cast<char *>(buf), n * 4);
}
