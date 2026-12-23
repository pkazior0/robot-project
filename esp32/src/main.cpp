#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "secrets.h"

// ESP32 = WiFi access point + web page (R"rawliteral(...)rawliteral"):, const)
// The phone connects directly to the robot:
// WiFi "robot", password "robot1234", page http://192.168.4.1
// Buttons on the page -> "v <l> <r>" / "s" to the STM32 over Serial2.

static const char *AP_SSID = "robot";
static const char *AP_PASS = "robot1234"; // at least 8 chars

static const int STM32_RX_PIN = 16; // ESP32 RX <- STM32 PA9 (TX)
static const int STM32_TX_PIN = 17; // ESP32 TX -> STM32 PA10 (RX)
static const int RPM_LIMIT = 200; // the same as CMD_RPM_LIMIT in the STM32

WebServer server(80);

// MQTT telemetry to the PC, no mutex needed
static WiFiClient s_net;
static PubSubClient s_mqtt(s_net);

// Telemetry from STM32, Mutex protected
static SemaphoreHandle_t s_mutex;
static String s_telemetry = ""; // the last full telemetry line
static unsigned long s_telemetry_ms = 0; // when it came

// The whole web page (HTML + JavaScript) stored in flash
// !!!!!writen by AI
static const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1, user-scalable=no">
<title>Robot</title>
<style>
  body { font-family: sans-serif; text-align: center; background: #222; color: #eee;
         user-select: none; -webkit-user-select: none; touch-action: none; }
  .pad { display: grid; grid-template-columns: repeat(3, 90px); gap: 10px;
         justify-content: center; margin-top: 30px; }
  button { height: 90px; font-size: 32px; border: none; border-radius: 12px;
           background: #444; color: #eee; }
  .telem { margin: 15px auto; padding: 10px; width: 290px; text-align: left;
           background: #333; border-radius: 12px; line-height: 1.6; }
  .wide { width: 290px; height: 60px; font-size: 20px; margin-top: 20px; }
  button:active { background: #2a7; }
  #stop { background: #a33; }
</style>
</head>
<body>
  <h2>Robot</h2>
  <div>Speed: <span id="val">100</span> rpm</div>
  <input id="spd" type="range" min="40" max="150" value="100"
         oninput="document.getElementById('val').innerText = this.value">

  <div class="telem">
    <div>Battery: <b id="bat">-</b> V</div>
    <div>State: <b id="state">-</b></div>
    <div>Reason: <b id="reason">-</b></div>
    <div>Distance: <b id="dist">-</b> cm</div>
    <div>Heading: <b id="head">-</b>&deg;</div>
    <div>Wheels: <b id="rpm">-</b> rpm</div>
  </div>

  <div class="pad">
    <div></div><button id="fwd">&#9650;</button><div></div>
    <button id="left">&#9664;</button><button id="stop">&#9632;</button><button id="right">&#9654;</button>
    <div></div><button id="back">&#9660;</button><div></div>
  </div>

  <button id="reset" class="wide">Reset fault</button>

<script>
  let timer = null;

  // one command to the robot: wheel speeds in rpm
  function send(l, r) {
    fetch('/cmd?l=' + l + '&r=' + r).catch(() => {});
  }

  // button pressed: send the command now and then every 150 ms
  function start(dl, dr) {
    const v = Number(document.getElementById('spd').value);
    const l = Math.round(dl * v);
    const r = Math.round(dr * v);
    stopTimer();
    send(l, r);
    timer = setInterval(() => send(l, r), 150);
  }

  // button released: stop sending and stop the robot
  function stop() {
    stopTimer();
    fetch('/stop').catch(() => {});
  }

  function stopTimer() {
    if (timer !== null) {
      clearInterval(timer);
      timer = null;
    }
  }

  // dl, dr: direction of the left and right wheel (turn in place at half speed)
  const buttons = { fwd: [1, 1], back: [-1, -1], left: [-0.5, 0.5], right: [0.5, -0.5] };
  for (const id in buttons) {
    const b = document.getElementById(id);
    b.addEventListener('pointerdown', () => start(buttons[id][0], buttons[id][1]));
    b.addEventListener('pointerup', stop);
    b.addEventListener('pointerleave', stop);
    b.addEventListener('pointercancel', stop);
  }
  document.getElementById('stop').addEventListener('pointerdown', stop);
  document.getElementById('reset').addEventListener('click', () => fetch('/reset').catch(() => {}));

    // show one value on the page
  function show(id, text) {
    document.getElementById(id).innerText = text;
  }

  // ask the ESP32 every 300 ms for the last line from the robot
  function readTelemetry() {
    fetch('/telemetry')
      .then(response => response.text())
      .then(text => {
        // "T,7650,DRIVE,42,93,100,98,command v" -> parts[0] = "T", parts[1] = "7650", ...
        const parts = text.split(',');
        if (parts.length < 8) {
          show('state', 'no data'); // the STM32 does not answer
          return;
        }
        show('bat', (Number(parts[1]) / 1000).toFixed(2)); // mV -> V, 2 decimals
        show('state', parts[2]);
        show('dist', parts[3] === '0' ? '-' : parts[3]); // 0 = no measurement
        show('head', parts[4]);
        show('rpm', parts[5] + ' / ' + parts[6]);
        show('reason', parts[7]);

        // FAULT in red, so you see it at once
        document.getElementById('state').style.color = (parts[2] === 'FAULT') ? '#f55' : '#eee';
      })
      .catch(() => show('state', 'no WiFi'));
  }
  setInterval(readTelemetry, 300);
</script>
</body>
</html>
)rawliteral";

// Checksum to STM32
static uint8_t checksum(const String &text)
{
    uint8_t sum = 0;
    for (unsigned int i = 0; i < text.length(); i++) {
        sum = sum ^ (uint8_t)text[i];
    }
    return sum;
}

// 0..15 -> '0'..'9', 'A'..'F'
static char to_hex(uint8_t value)
{
    if (value < 10) {
        return '0' + value;
    }
    return 'A' + (value - 10);
}

// Checksum get chars
static void to_chars(uint8_t sum, char &first, char &second)
{
    first = to_hex(sum >> 4);
    second = to_hex(sum & 0x0F);
}

// Send command to STM32 with the checksum
static void send_to_stm32(const String &text)
{
    char first;
    char second;
    to_chars(checksum(text), first, second);

    Serial2.print(text);
    Serial2.print('*');
    Serial2.print(first);
    Serial2.print(second);
    Serial2.print('\n');
}

// Telemetry "T,...,command v*XX"
// On success the "*XX" is cut off
static bool check_line(String &line)
{
    int star = line.indexOf('*');
    if (star < 0) {
        return false; // no '*'
    }
    if ((int)line.length() != star + 3) {
        return false; // not exactly 2 chars behind the '*'
    }

    String text = line.substring(0, star); // everything before the '*'
    char first;
    char second;
    to_chars(checksum(text), first, second);

    if ((line[star + 1] != first) || (line[star + 2] != second)) {
        return false; // damaged line
    }
    line = text;
    return true;
}

// "/" -> the page
static void handle_root()
{
    server.send_P(200, "text/html", PAGE);
}

// "/cmd?l=100&r=100" -> "v 100 100" to the STM32
static void handle_cmd()
{
    int l = server.arg("l").toInt();
    int r = server.arg("r").toInt();

    // never send more than the STM32 accepts
    l = constrain(l, -RPM_LIMIT, RPM_LIMIT);
    r = constrain(r, -RPM_LIMIT, RPM_LIMIT);

    send_to_stm32("v " + String(l) + " " + String(r));
    server.send(200, "text/plain", "ok");
}

// "/stop" -> "s" to the STM32
static void handle_stop()
{
    send_to_stm32("s");
    server.send(200, "text/plain", "ok");
}

// "/reset" -> "r" to the STM32
static void handle_reset()
{
    send_to_stm32("r");
    server.send(200, "text/plain", "ok");
}

// /telemetry -> the last line from the STM32
static void handle_telemetry()
{
    // copy shared data under mutex -> let it go 
    xSemaphoreTake(s_mutex, portMAX_DELAY); // wait how long it needs
    String copy = s_telemetry;
    unsigned long age = millis() - s_telemetry_ms;
    xSemaphoreGive(s_mutex);

    if (age > 1000) {
        copy = ""; // nothing for 1s = no connection
    }
    server.send(200, "text/plain", copy);
}

// Line from STM32
static void handle_line(String &line)
{
    if (!line.startsWith("T,")) {
        Serial.println(line); // no telemetry -> show in the monitor
        return;
    }
    if (!check_line(line)) {
        Serial.println("bad checksum: " + line); // damaged -> drop it
        return;
    }

    // correct telemetry -> store it for the page
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    s_telemetry = line;
    s_telemetry_ms = millis();
    xSemaphoreGive(s_mutex);
}

// TASK 1: read STM32 line
static void task_link(void *param)
{
    String line = ""; // chars from STM32 until '\n'

    while (true) {
        while (Serial2.available() > 0) {
            char c = (char)Serial2.read();

            if (c == '\n') {
                handle_line(line);
                line = "";
            } else if (c != '\r') {
                line += c; // add char to the line
            }

            if (line.length() > 100) {
                line = ""; // line too long
            }
        }
        vTaskDelay(pdMS_TO_TICKS(5)); // sleep 5 ms, the other task can work
    }
}

// TASK 2: answer the phone
static void task_web(void *param)
{
    while (true) {
        server.handleClient();
        vTaskDelay(pdMS_TO_TICKS(2)); // sleep 2 ms
    }
}

// field is looking for subsequent commas
// n = 0 -> "T", n = 1 -> "7650", n = 2 -> "DRIVE" ...
static String field(const String &line, int n)
{
    int start = 0;
    for (int i = 0; i < n; i++) {
        start = line.indexOf(',', start) + 1; // go behind next comma
        if (start == 0) {
            return ""; // fewer fields than n
        }
    }
    int end = line.indexOf(',', start);
    if (end < 0) {
        end = line.length(); // last field until end
    }
    return line.substring(start, end);
}

// Send telemetry to broker as JSON
static void publish_telemetry()
{
    // copy shared data under the mutex
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    String t = s_telemetry;
    unsigned long age = millis() - s_telemetry_ms;
    xSemaphoreGive(s_mutex);

    if ((age > 1000) || (t.length() == 0)) {
        return; // no fresh data
    }

    // {"battery_mv":7650,"state":"DRIVE",...}
    String json = "{";
    json += "\"battery_mv\":" + field(t, 1) + ",";
    json += "\"state\":\"" + field(t, 2) + "\",";
    json += "\"distance_cm\":" + field(t, 3) + ",";
    json += "\"heading_deg\":" + field(t, 4) + ",";
    json += "\"rpm_left\":" + field(t, 5) + ",";
    json += "\"rpm_right\":" + field(t, 6) + ",";
    json += "\"reason\":\"" + field(t, 7) + "\"";
    json += "}";

    s_mqtt.publish("robot/telemetry", json.c_str());
}

// TASK 3: connect to the broker and send telemetry every 500 ms
static void task_mqtt(void *param)
{
    unsigned long last_try = 0;

    while (true) {
        if (WiFi.status() != WL_CONNECTED) {
            // not connected to router
        } else if (!s_mqtt.connected()) {
            // try to connect again
            if ((millis() - last_try) > 5000) {
                last_try = millis();
                Serial.print("MQTT: connecting, my IP ");
                Serial.println(WiFi.localIP());
                if (s_mqtt.connect("robot")) {
                    Serial.println("MQTT: connected");
                } else {
                    Serial.println("MQTT: failed");
                }
            }
        } else {
            publish_telemetry();
            s_mqtt.loop(); // keep the connection alive
        }
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void setup()
{
    Serial.begin(115200); // USB: debug
    Serial2.begin(115200, SERIAL_8N1, STM32_RX_PIN, STM32_TX_PIN);

    WiFi.mode(WIFI_AP_STA); // network "robot" + connection to router
    WiFi.softAP(AP_SSID, AP_PASS); // phone -> 192.168.4.1
    WiFi.begin(HOME_WIFI_SSID, HOME_WIFI_PASS); // home router -> MQTT
    s_mqtt.setServer(MQTT_HOST, 1883);
    WiFi.setTxPower(WIFI_POWER_19_5dBm); // maximum transmit power
    WiFi.setSleep(false); // no power saving: faster answers  
    Serial.print("WiFi \"");
    Serial.print(AP_SSID);
    Serial.print("\", page: http://");
    Serial.println(WiFi.softAPIP());

    s_mutex = xSemaphoreCreateMutex();

    server.on("/", handle_root);
    server.on("/cmd", handle_cmd);
    server.on("/stop", handle_stop);
    server.on("/reset", handle_reset);
    server.on("/telemetry", handle_telemetry);
    server.begin();

    // start tasks: function, name, stack size, parameter, priority, handle, core
    xTaskCreatePinnedToCore(task_link, "link", 4096, NULL, 2, NULL, 1); // more important
    xTaskCreatePinnedToCore(task_web, "web", 8192, NULL, 1, NULL, 1);
    xTaskCreatePinnedToCore(task_mqtt, "mqtt", 6144, NULL, 1, NULL, 1);

    // check program left setup
    pinMode(2, OUTPUT);
    digitalWrite(2, HIGH); // LED on = setup finished, WiFi started
}

void loop()
{
    vTaskDelete(NULL); // everything runs in 2 tasks
}