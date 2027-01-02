// Houdt onderdelen van de Espressif-bibliotheken uit de firmware die StickDesk nooit gebruikt: samen 74 kB. De linker haalt zo'n onderdeel alleen op zolang een functie ervan ontbreekt; staat die functie hier, dan blijft alles erachter weg.
// Hier mag alleen staan wat nooit aan de beurt komt of wat alleen tekst maakt. Heb je er toch een nodig, haal hem dan hier weg: de echte komt vanzelf terug.
// Meldt de linker na een update "multiple definition", dan is er meer uit dat onderdeel nodig: haal dan ook die functies hier weg. Doet wifi, beeld of infrarood na zo'n update vreemd, bouw dan eens zonder dit bestand.
#include <Arduino.h>
#include <chip-debug-report.h>
#include <driver/rmt_rx.h>
#include <esp_lcd_panel_io.h>
#include <esp_netif.h>
#include <mbedtls/error.h>
#include <network_provisioning/manager.h>

// ---- Alleen tekst ----------------------------------------------------------
void mbedtls_strerror(int,char* buf,size_t n){ if(n) buf[0]=0; }          // de core maakt deze zin en gooit hem weg, want meldingen staan uit
const char* esp_err_to_name(esp_err_t){ return "see esp_err.h"; }         // het getal zelf staat er bij een crash al naast
const char* esp_err_to_name_r(esp_err_t,char* buf,size_t n){ snprintf(buf,n,"see esp_err.h"); return buf; }
void printBeforeSetupInfo(){}                                             // het chiprapport van de core, dat zonder foutopsporing nooit verschijnt
void printAfterSetupInfo(){}

// ---- Komt nooit aan de beurt -----------------------------------------------
uint32_t analogReadMilliVolts(uint8_t){ return 0; }                       // spanning meten met de chip zelf: M5Unified doet dat bij andere apparaten, hier doet de voedingschip het
ESP_EVENT_DEFINE_BASE(NETWORK_PROV_EVENT);                                // wifi instellen met de app van Espressif: StickDesk heeft een eigen pagina
void network_prov_mgr_deinit(){}
extern "C" {
// Inbellen via een modem (PPP): zit vast aan esp_netif. Zonder openbare kopregels, dus hier alleen de namen.
void*     esp_netif_new_ppp(void*,const void*){ return nullptr; }
esp_err_t esp_netif_start_ppp(void*){ return ESP_ERR_NOT_SUPPORTED; }
esp_err_t esp_netif_stop_ppp(void*){ return ESP_ERR_NOT_SUPPORTED; }
void      esp_netif_destroy_ppp(void*){}
void      esp_netif_ppp_set_default_netif(void*){}
esp_err_t esp_netif_ppp_set_auth_internal(void*,int,const char*,const char*){ return ESP_ERR_NOT_SUPPORTED; }
esp_err_t esp_netif_lwip_ppp_input(void*,void*,size_t,void*){ return ESP_ERR_NOT_SUPPORTED; }
// Schermen met een parallelle bus (M5GFX): dat van de StickS3 hangt aan SPI.
esp_err_t esp_lcd_new_i80_bus(const esp_lcd_i80_bus_config_t*,esp_lcd_i80_bus_handle_t*){ return ESP_ERR_NOT_SUPPORTED; }
esp_err_t esp_lcd_del_i80_bus(esp_lcd_i80_bus_handle_t){ return ESP_ERR_NOT_SUPPORTED; }
esp_err_t esp_lcd_new_panel_io_i80(esp_lcd_i80_bus_handle_t,const esp_lcd_panel_io_i80_config_t*,esp_lcd_panel_io_handle_t*){ return ESP_ERR_NOT_SUPPORTED; }
esp_err_t esp_lcd_panel_io_tx_color(esp_lcd_panel_io_handle_t,int,const void*,size_t){ return ESP_ERR_NOT_SUPPORTED; }
// Infrarood ontvangen met RMT: hw.cpp zendt ermee, maar leert knoppen met een onderbreking.
esp_err_t rmt_new_rx_channel(const rmt_rx_channel_config_t*,rmt_channel_handle_t*){ return ESP_ERR_NOT_SUPPORTED; }
esp_err_t rmt_rx_register_event_callbacks(rmt_channel_handle_t,const rmt_rx_event_callbacks_t*,void*){ return ESP_ERR_NOT_SUPPORTED; }
esp_err_t rmt_receive(rmt_channel_handle_t,void*,size_t,const rmt_receive_config_t*){ return ESP_ERR_NOT_SUPPORTED; }
}
