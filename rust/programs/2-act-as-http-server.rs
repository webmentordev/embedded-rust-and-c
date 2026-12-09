use std::sync::{Arc, Mutex};

use esp_idf_svc::eventloop::EspSystemEventLoop;
use esp_idf_svc::hal::delay::FreeRtos;
use esp_idf_svc::hal::gpio::PinDriver;
use esp_idf_svc::hal::peripherals::Peripherals;
use esp_idf_svc::http::server::{Configuration as HttpConfig, EspHttpServer};
use esp_idf_svc::http::Method;
use esp_idf_svc::io::Write;
use esp_idf_svc::nvs::EspDefaultNvsPartition;
use esp_idf_svc::wifi::{
    AccessPointConfiguration, AuthMethod, BlockingWifi, Configuration, EspWifi,
};

// Assign Nearby permission to your Browser app if it casue connection issue
// My device's IP was 192.168.71.1. so visit webpage with http://192.168.71.1/ not just the IP
const AP_SSID: &str = "MyESP32";
const AP_PASSWORD: &str = "12345678"; // must be 8+ characters

const PAGE: &str = r#"<!DOCTYPE html>
<html><head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>ESP32 LED</title>
<style>
  body { font-family: sans-serif; text-align: center; margin-top: 60px; }
  button { font-size: 28px; padding: 20px 50px; border-radius: 12px; }
</style></head>
<body>
  <h1>ESP32 LED Control</h1>
  <h2>LED is <span id="s">...</span></h2>
  <button onclick="t()">Toggle</button>
  <script>
    async function t()  { document.getElementById('s').textContent = await (await fetch('/toggle')).text(); }
    async function st() { document.getElementById('s').textContent = await (await fetch('/state')).text(); }
    st();
  </script>
</body></html>"#;

fn main() -> Result<(), Box<dyn std::error::Error>> {
    esp_idf_svc::sys::link_patches();
    esp_idf_svc::log::EspLogger::initialize_default();

    let peripherals = Peripherals::take()?;
    let sys_loop = EspSystemEventLoop::take()?;
    let nvs = EspDefaultNvsPartition::take()?;

    // LED on GPIO 2, shared between request handlers
    let led = Arc::new(Mutex::new(PinDriver::output(peripherals.pins.gpio2)?));

    // Wi-Fi in access-point mode
    let mut wifi = BlockingWifi::wrap(
        EspWifi::new(peripherals.modem, sys_loop.clone(), Some(nvs))?,
        sys_loop,
    )?;

    wifi.set_configuration(&Configuration::AccessPoint(AccessPointConfiguration {
        ssid: AP_SSID.try_into().unwrap(),
        password: AP_PASSWORD.try_into().unwrap(),
        auth_method: AuthMethod::WPA2Personal,
        channel: 1,
        max_connections: 4,
        ..Default::default()
    }))?;

    wifi.start()?;

    let ip = wifi.wifi().ap_netif().get_ip_info()?.ip;
    log::info!("Access point '{}' is up", AP_SSID);
    log::info!("Join it, then open http://{}", ip);

    // Web server
    let mut server = EspHttpServer::new(&HttpConfig::default())?;

    server.fn_handler(
        "/",
        Method::Get,
        |req| -> Result<(), Box<dyn std::error::Error>> {
            log::info!("GET / received");
            req.into_ok_response()?.write_all(PAGE.as_bytes())?;
            Ok(())
        },
    )?;

    let led_state = led.clone();
    server.fn_handler(
        "/state",
        Method::Get,
        move |req| -> Result<(), Box<dyn std::error::Error>> {
            let on = led_state.lock().unwrap().is_set_high();
            req.into_ok_response()?
                .write_all(if on { b"ON" } else { b"OFF" })?;
            Ok(())
        },
    )?;

    let led_toggle = led.clone();
    server.fn_handler(
        "/toggle",
        Method::Get,
        move |req| -> Result<(), Box<dyn std::error::Error>> {
            let mut pin = led_toggle.lock().unwrap();
            pin.toggle()?;
            let on = pin.is_set_high();
            req.into_ok_response()?
                .write_all(if on { b"ON" } else { b"OFF" })?;
            Ok(())
        },
    )?;

    // Keep Wi-Fi and the server alive
    loop {
        FreeRtos::delay_ms(1000);
    }
}
