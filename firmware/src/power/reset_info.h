// Causa del último reinicio (para detectar brownouts por la batería).
// Guarda en flash (NVS) la causa anterior y cuántos brownouts ha habido,
// porque si se cuelga con batería no hay monitor serie conectado.
#pragma once

namespace reset_info {
void registrar();   // escribe en el log: causa actual, anterior y brownouts
}
