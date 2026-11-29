// DAC PCM5102A por I2S.
// En la fase 1 solo se arranca enviando silencio, para que los relojes
// del DAC estén estables antes de que suene nada (evita el «clac»).
#pragma once

namespace dac {
bool begin();
}
