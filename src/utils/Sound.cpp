#include "Sound.h"

#include <CHGame.h>
#include "Constants.h"

namespace Sound {

    namespace {

        // Every sound is a note made up on the spot (audio::blip), so no
        // effect is ever played. The library still needs a table, though:
        // without one, audio::setOn(true) leaves the sound off.

        const audio::Step Silence[] = { { 0, 0, 1 } };
        const audio::Effect Effects[] = { AUDIO_EFFECT(Silence, 0) };

    }

    void begin(bool on) {

        audio::begin(Effects, 1, on);

    }

    void setOn(bool on) {

        audio::setOn(on);

    }

    bool isOn() {

        return audio::on();

    }

    void tone(uint16_t hz, uint8_t frames) {

        if (audio::on()) {
            audio::blip(hz, (uint16_t)frames * 1000 / Constants::FrameRate);
        }

    }

}
