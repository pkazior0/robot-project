#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>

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

// telemetry from STM32
static String s_line = ""; // chars from the STM32, until '\n'
static String s_telemetry = ""; // the last full telemetry line
static unsigned long s_telemetry_ms = 0; // when it came

// The whole web page (HTML + JavaScript) stored in flash
// !!!!!writen by CLAUDE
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

// "/telemetry" -> the last line from the STM32, splited by commas
static void handle_telemetry()
{
    // timeout 1s
    if ((millis() - s_telemetry_ms) > 1000) {
        server.send(200, "text/plain", "");
        return;
    }
    server.send(200, "text/plain", s_telemetry);
}

void setup()
{
    Serial.begin(115200); // USB: debug
    Serial2.begin(115200, SERIAL_8N1, STM32_RX_PIN, STM32_TX_PIN);

    WiFi.softAP(AP_SSID, AP_PASS, 6); // channel 6, ESP32 is access point 192.168.4.1
    WiFi.setTxPower(WIFI_POWER_19_5dBm); // maximum transmit power
    WiFi.setSleep(false); // no power saving: faster answers  
    Serial.print("WiFi \"");
    Serial.print(AP_SSID);
    Serial.print("\", page: http://");
    Serial.println(WiFi.softAPIP());

    server.on("/", handle_root);
    server.on("/cmd", handle_cmd);
    server.on("/stop", handle_stop);
    server.on("/reset", handle_reset);
    server.on("/telemetry", handle_telemetry);
    server.begin();

    // check program left setup
    pinMode(2, OUTPUT);
    digitalWrite(2, HIGH); // LED on = setup finished, WiFi started
}

void loop()
{
    server.handleClient(); // answer requests from the phone

    // read the STM32 line by line
    while (Serial2.available() > 0) {
        char c = (char)Serial2.read();

        if (c == '\n') {
            if (s_line.startsWith("T,")) {
                if (check_line(s_line)) {
                    s_telemetry = s_line; // correct: show it on the page
                    s_telemetry_ms = millis();
                } else {
                    Serial.println("bad checksum: " + s_line); // damaged: drop it
                }
            } else {
                Serial.println(s_line); // if not "T," print on UART
            }
            s_line = "";
        } else if (c != '\r') {
            s_line += c; // add the char to the line
        }

        if (s_line.length() > 100) {
            s_line = ""; // line too long
        }
    }
}