#include "wifi_sta.hpp"
#include <esp_log.h>
#include <esp_netif.h>
#include <cstring>

static const char* TAG = "Wifi STA";

namespace Network {

int8_t WifiSTA::getRssi() {
    wifi_ap_record_t ap_info;
    if (esp_wifi_sta_get_ap_info(&ap_info) == ESP_OK) {
        return ap_info.rssi;
    }
    return 0;
}

void WifiSTA::connect(const char* ssid, const char* password) {
    init();
    wifi_config_t wifiCfg{};
    wifiCfg.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    wifiCfg.sta.sae_pwe_h2e        = WPA3_SAE_PWE_UNSPECIFIED;
    wifiCfg.sta.pmf_cfg.capable  = false;
    wifiCfg.sta.pmf_cfg.required = false;

    strncpy(reinterpret_cast<char*>(wifiCfg.sta.ssid), ssid, sizeof(wifiCfg.sta.ssid));
    strncpy(reinterpret_cast<char*>(wifiCfg.sta.password), password, sizeof(wifiCfg.sta.password));

    esp_wifi_set_config(WIFI_IF_STA, &wifiCfg);
    esp_wifi_connect();

    m_state = WifiState::Connecting;
    ESP_LOGI(TAG, "连接Wi-Fi网络: %s", ssid);
}

void WifiSTA::disconnect() {
    esp_wifi_disconnect();
    m_state = WifiState::Disconnected;
    ESP_LOGI(TAG, "断开Wi-Fi网络");
}

void WifiSTA::reconnect() {
    esp_wifi_connect();
    m_state = WifiState::Connecting;
    ESP_LOGI(TAG, "重新连接Wi-Fi网络 Retry %d/%d", m_retryCount, m_retryMaxCount);
}

void WifiSTA::setMaxTxPower(int8_t power) {
    esp_wifi_set_max_tx_power(power);
}

void WifiSTA::init() {
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // 注册事件
    ESP_ERROR_CHECK(esp_event_handler_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID, eventHandler, this));
    ESP_ERROR_CHECK(esp_event_handler_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP, eventHandler, this));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));
    ESP_ERROR_CHECK(esp_wifi_set_max_tx_power(m_txMaxPower));
}

void WifiSTA::eventHandler(void* arg, esp_event_base_t base,
                                int32_t id, void* data) {
    auto* self = static_cast<WifiSTA*>(arg);

    // WIFI STA连接事件
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        self->reconnect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        // WIFI 断开连接事件
        self->m_ip.clear();
        self->m_state = WifiState::Disconnected;

        if (self->m_cb) {
            self->m_cb(WifiState::Disconnected, "");
        }

        // 尝试重连
        if (self->m_retryCount < self->m_retryMaxCount || self->m_retryMaxCount == -1) {
            self->m_retryCount++;
            self->reconnect();
        } else { 
            self->m_state = WifiState::Failed;
            ESP_LOGE(TAG, "Connection failed");
            if (self->m_cb) {
                self->m_cb(WifiState::Failed, "");
            }
        }
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        // 获取IP事件

        auto* event = static_cast<ip_event_got_ip_t*>(data);
        char ipBuf[16]{};
        esp_ip4addr_ntoa(&event->ip_info.ip, ipBuf, sizeof(ipBuf));

        self->m_ip         = std::string(ipBuf);
        self->m_state      = WifiState::Connected;
        self->m_retryCount = 0;

        ESP_LOGI(TAG, "Connected! IP: %s", ipBuf);
        if (self->m_cb) {
            self->m_cb(WifiState::Connected, self->m_ip);
        }
    }
}

} // namespace Network
