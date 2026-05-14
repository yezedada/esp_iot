#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <esp_wifi.h>
#include <esp_event.h>
#include <string_view>

namespace Network {

	enum class WifiState {
		Disconnected,	// 断开连接
		Connecting,		// 连接中
		Connected,		// 连接成功
		Failed,			// 连接失败
	};

	using WifiCallback = std::function<void(WifiState, std::string_view ip)>;

	class WifiSTA {
	public:
		static WifiSTA& getInstance() {
			static WifiSTA inst;
			return inst;
		}

		WifiSTA(const WifiSTA&)            = delete;
		WifiSTA& operator=(const WifiSTA&) = delete;

		void setCallback(WifiCallback cb) { m_cb = std::move(cb); }
		WifiState getState()  const { return m_state; }
		std::string_view getIp()    const { return m_ip; }
		bool isConnected() const { return m_state == WifiState::Connected; }
		int8_t getRssi();
		void connect(const char* ssid, const char* password);
		void disconnect();
		void reconnect();
		void setRetryMaxCount(int maxCount) { m_retryMaxCount = maxCount; }
		void setMaxTxPower(int8_t power);
	
		private:
		void init();
		void deinit(); // 暂未实现
	private:
		WifiSTA() = default;

		WifiState   	m_state{WifiState::Disconnected};
		std::string 	m_ip;
		WifiCallback 	m_cb;
		int          	m_retryCount {0};
		int          	m_retryMaxCount {-1};
		int8_t			m_txMaxPower {84};

		static void eventHandler(void* arg, esp_event_base_t base,
								  int32_t id, void* data);
	};

} // namespace Network       