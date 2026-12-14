/* ESP32 implementation of NetworkInterfaceAPI
 * Copyright (c) 2017 Renesas Electronics Corporation
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef ESP32_INTERFACE_H
#define ESP32_INTERFACE_H

#include "ESP32Stack.h"

/** ESP32Interface class
 *  Implementation of the NetworkStack for the ESP32
 */
class ESP32Interface : public ESP32Stack, public WiFiInterface {
public:
    /** ESP32Interface lifetime
     * Configuration defined in mbed_lib.json
     */
    ESP32Interface();

    /** ESP32Interface lifetime
     * @param en        EN pin  (If not used this pin, please set "NC")
     * @param io0       IO0 pin (If not used this pin, please set "NC")
     * @param tx        TX pin
     * @param rx        RX pin
     * @param debug     Enable debugging
     * @param rts       RTS pin
     * @param cts       CTS pin
     * @param baudrate  The baudrate of the serial port (default = 230400).
     */
    ESP32Interface(PinName en, PinName io0, PinName tx, PinName rx, bool debug = false,
                   PinName rts = NC, PinName cts = NC, int baudrate = 230400);

    /**
     * @brief ESP32Interface default destructor
     */
    ~ESP32Interface() override;

    /** ESP32Interface lifetime
     * @param tx        TX pin
     * @param rx        RX pin
     * @param debug     Enable debugging
     */
    ESP32Interface(PinName tx, PinName rx, bool debug = false);

    nsapi_error_t set_network(
        const SocketAddress &ip_address, const SocketAddress &netmask,
        const SocketAddress &gateway) override;

    nsapi_error_t set_dhcp(bool dhcp) override;

    int connect() override;

    int connect(const char *ssid, const char *pass, nsapi_security_t security = NSAPI_SECURITY_NONE,
                uint8_t channel = 0) override;

    int set_credentials(const char *ssid, const char *pass, nsapi_security_t security = NSAPI_SECURITY_NONE) override;

    /** Join a WPA-Enterprise network (ESP-AT AT+CWJEAP)
     *
     *  @param ssid       the network name
     *  @param jeap_args  the text after "AT+CWJEAP=", already quoted and escaped
     *  @param timeout_ms how long to wait for the join result
     *  @return NSAPI_ERROR_OK, NSAPI_ERROR_PARAMETER, NSAPI_ERROR_DHCP_FAILURE, NSAPI_ERROR_DEVICE_ERROR or
     *          NSAPI_ERROR_AUTH_FAILURE (see last_eap_result())
     */
    int connect_enterprise(const char *ssid, const char *jeap_args, uint32_t timeout_ms);

    /** Result of the last connect_enterprise(): 0 ok, 1 timeout, ESP-AT error code, -1 no or unknown reply */
    int last_eap_result() const
    {
        return _last_eap_result;
    }

    /** The ESP's disconnect reasons from the last failed connect_enterprise() (AT+LMSDISC); see ESP32::last_disc() */
    bool last_eap_disc(uint16_t &count, uint16_t *reasons, uint8_t max, uint8_t &n) const;

    /** ESP clock (AT+SYSTIMESTAMP) */
    bool esp_set_timestamp(uint32_t epoch);

    /** Manufacturing NVS (AT+SYSMFG): certificates for WPA-Enterprise */
    bool esp_mfg_write(const char *ns, const char *key, const uint8_t *data, uint32_t len);
    bool esp_mfg_erase(const char *ns, const char *key);

    /** New ESP-AT firmware from url (AT+USEROTA); on success the ESP restarts by itself, see ESP32::user_ota() */
    bool esp_user_ota(const char *url, uint16_t total_s);

    int set_channel(uint8_t channel) override;

    int disconnect() override;

    /**
     * Resets ESP32 HW, re-runs startup sequence
     * Sometimes this is the only way to re-establish connection with certain AP
     */
    bool restart();

    nsapi_error_t get_ip_address(SocketAddress *sockAddr) override;

    const char *get_mac_address() override;

    nsapi_error_t get_gateway(SocketAddress *sockAddr) override;

    nsapi_error_t get_netmask(SocketAddress *sockAddr) override;

    int8_t get_rssi() override;

    int scan(WiFiAccessPoint *res, unsigned count) override;

    using NetworkInterface::gethostbyname;

    using NetworkInterface::add_dns_server;

    void attach(mbed::Callback<void(nsapi_event_t, intptr_t)> status_cb) override;

    nsapi_connection_status_t get_connection_status() const override;

    NetworkStack *get_stack() override
    {
        return this;
    }

private:

    // HW reset pin
    class ResetPin {
    public:
        ResetPin(PinName rst_pin);
        void rst_assert();
        void rst_deassert();
        bool is_connected();
    private:
        mbed::DigitalOut  _rst_pin;
    } _rst_pin;

    int _initialized;
    bool _dhcp;
    char _ap_ssid[33]; /* 32 is what 802.11 defines as longest possible name; +1 for the \0 */
    char _ap_pass[64]; /* The longest allowed passphrase */
    int _last_eap_result = -1;
    nsapi_security_t _ap_sec;
    SocketAddress _ip_address;
    SocketAddress _netmask;
    SocketAddress _gateway;
    nsapi_connection_status_t _connection_status;
    mbed::Callback<void(nsapi_event_t, intptr_t)> _connection_status_cb;

    void set_connection_status(nsapi_connection_status_t connection_status);
    void wifi_status_cb(int8_t wifi_status);
    nsapi_error_t _init(void);
    nsapi_error_t _reset(void);
};

#endif
