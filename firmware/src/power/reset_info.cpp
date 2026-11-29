#include "power/reset_info.h"
#include <Preferences.h>
#include <esp_system.h>
#include "system/log.h"

namespace {
const char* nombre(int causa) {
    switch ((esp_reset_reason_t)causa) {
        case ESP_RST_POWERON:   return "ENCENDIDO";
        case ESP_RST_EXT:       return "PIN RESET";
        case ESP_RST_SW:        return "SOFTWARE";
        case ESP_RST_PANIC:     return "PANIC (fallo del firmware)";
        case ESP_RST_INT_WDT:
        case ESP_RST_TASK_WDT:
        case ESP_RST_WDT:       return "WATCHDOG";
        case ESP_RST_DEEPSLEEP: return "DEEP SLEEP";
        case ESP_RST_BROWNOUT:  return "BROWNOUT (bajada de tension)";
        case ESP_RST_SDIO:      return "SDIO";
        // El reset por USB (al grabar o al abrir el monitor) sale como desconocido
        case ESP_RST_UNKNOWN:   return "USB / DESCONOCIDA";
        default:                return "OTRA";
    }
}
}  // namespace

namespace reset_info {

void registrar() {
    int actual = (int)esp_reset_reason();

    Preferences prefs;
    prefs.begin("reset", false);
    int anterior = prefs.getInt("ultima", -1);
    uint32_t brownouts = prefs.getUInt("brownouts", 0);
    if (actual == ESP_RST_BROWNOUT) prefs.putUInt("brownouts", ++brownouts);
    prefs.putInt("ultima", actual);
    prefs.end();

    LOG("Reinicio: %s | anterior: %s | brownouts totales: %lu",
        nombre(actual), anterior < 0 ? "-" : nombre(anterior),
        (unsigned long)brownouts);
}

}  // namespace reset_info
