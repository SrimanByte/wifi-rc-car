# Wi-Fi RC Car – Project Document

T. Naga Surya Sriman (24221A04F6) · Third-year ECE, BVC Engineering College, Odalarevu · December 2026

## Abstract

This project is a small robot car driven from a phone or laptop browser over Wi-Fi. An Arduino UNO R4 WiFi creates its own wireless network, serves a control page and drives the motors through an L298N dual H-bridge. No internet connection, router or mobile app is needed.

## Objectives

- Control forward, reverse, left, right and stop from a web page.
- Control motor speed using PWM.
- Stop the car automatically if commands stop arriving.

## Components

| Component | Quantity | Purpose |
| --- | --- | --- |
| Arduino UNO R4 WiFi | 1 | Controller and web server |
| L298N motor driver module | 1 | Drives left and right motors |
| DC geared motors with wheels | 2 or 4 | Motion |
| Car chassis (with caster if 2WD) | 1 | Frame |
| 18650 Li-ion cells with holder (2 in series) | 1 set | Power, about 7.4 V |
| Power switch and jumper wires | As needed | Wiring |

## Block diagram

```
Phone browser --Wi-Fi--> UNO R4 WiFi --6 signals--> L298N --> Left and right motors
                              ^                        ^
                              +------ 7.4 V battery ---+
```

## Circuit connections

| From | To |
| --- | --- |
| Arduino D5 (PWM) | L298N ENA |
| Arduino D7 | L298N IN1 |
| Arduino D8 | L298N IN2 |
| Arduino D9 | L298N IN3 |
| Arduino D10 | L298N IN4 |
| Arduino D6 (PWM) | L298N ENB |
| L298N OUT1, OUT2 | Left motor(s) |
| L298N OUT3, OUT4 | Right motor(s) |
| Battery + (through switch) | L298N 12V terminal and Arduino VIN |
| Battery − | L298N GND and Arduino GND |

Remove the ENA and ENB jumpers so PWM can control speed. Keep the on-board 5V regulator jumper fitted. All grounds must be common.

## Working principle

1. The board starts an access point and a web server.
2. The user joins the network and opens the board's address, normally `http://192.168.4.1`.
3. Holding a button sends a command repeatedly; releasing it sends stop.
4. The Arduino sets the L298N direction pins and PWM duty.
5. If no command arrives for 600 ms, the motors stop.

| Command | Left motors | Right motors |
| --- | --- | --- |
| Forward | Forward | Forward |
| Reverse | Backward | Backward |
| Left | Backward | Forward |
| Right | Forward | Backward |
| Stop | Off | Off |

## Source code

```cpp
#include <WiFiS3.h>

const char ssid[] = "RC_Car";
const char pass[] = "drive1234";   // at least 8 characters

const int ENA = 5, IN1 = 7, IN2 = 8, IN3 = 9, IN4 = 10, ENB = 6;
const int SPEED = 200;             // 0-255
unsigned long lastCmd = 0;
WiFiServer server(80);

const char PAGE[] = R"HTML(
<!DOCTYPE html><html><head>
<meta name="viewport" content="width=device-width,initial-scale=1">
<style>body{font-family:sans-serif;text-align:center;user-select:none}
button{width:90px;height:70px;margin:6px;font-size:18px;touch-action:none}</style>
</head><body><h2>Wi-Fi RC Car</h2>
<button data-c="F">Forward</button><br>
<button data-c="L">Left</button><button data-c="S">Stop</button><button data-c="R">Right</button><br>
<button data-c="B">Reverse</button>
<script>
let t;
const send=c=>fetch('/'+c);
function stop(){clearInterval(t);send('S');}
document.querySelectorAll('button').forEach(b=>{
  b.onpointerdown=()=>{clearInterval(t);send(b.dataset.c);t=setInterval(()=>send(b.dataset.c),200);};
  b.onpointerup=b.onpointerleave=b.onpointercancel=stop;
});
</script></body></html>
)HTML";

void drive(int a, int b, int c, int d, int speed) {
  digitalWrite(IN1, a); digitalWrite(IN2, b);
  digitalWrite(IN3, c); digitalWrite(IN4, d);
  analogWrite(ENA, speed); analogWrite(ENB, speed);
}

void stopCar() { drive(LOW, LOW, LOW, LOW, 0); }

void setup() {
  int pins[] = {ENA, IN1, IN2, IN3, IN4, ENB};
  for (int p : pins) pinMode(p, OUTPUT);
  stopCar();
  Serial.begin(115200);
  if (WiFi.beginAP(ssid, pass) != WL_AP_LISTENING) {
    Serial.println("Access point failed");
    while (true);
  }
  delay(2000);
  server.begin();
  Serial.println(WiFi.localIP());
}

void loop() {
  if (millis() - lastCmd > 600) stopCar();

  WiFiClient client = server.available();
  if (!client) return;
  client.setTimeout(100);
  String req = client.readStringUntil('\n');
  while (client.available()) client.read();

  bool isCmd = true;
  if      (req.startsWith("GET /F ")) drive(HIGH, LOW, HIGH, LOW, SPEED);
  else if (req.startsWith("GET /B ")) drive(LOW, HIGH, LOW, HIGH, SPEED);
  else if (req.startsWith("GET /L ")) drive(LOW, HIGH, HIGH, LOW, SPEED);
  else if (req.startsWith("GET /R ")) drive(HIGH, LOW, LOW, HIGH, SPEED);
  else if (req.startsWith("GET /S ")) stopCar();
  else isCmd = false;

  if (isCmd) {
    lastCmd = millis();
    client.print("HTTP/1.1 204 No Content\r\nConnection: close\r\n\r\n");
  } else {
    client.print("HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nConnection: close\r\n\r\n");
    client.print(PAGE);
  }
  client.stop();
}
```

## Testing plan

Lift the wheels off the ground for the first test. If a side spins the wrong way, swap that motor's two wires.

| Test | Expected result | Observed result |
| --- | --- | --- |
| Power on | RC_Car network appears | |
| Open control page | Buttons load | |
| Each direction button | Motion matches the command table | |
| Release button | Car stops | |
| Disconnect phone while driving | Car stops within about 1 s | |

## Limitations

- Range is limited to the board's Wi-Fi coverage.
- The L298N drops about 2 V, so motors get less than battery voltage and the driver warms up.
- There is no obstacle detection or speed feedback.

## Applications and future scope

The design suits robotics learning and remote inspection prototypes. Possible additions are a speed slider, ultrasonic obstacle avoidance, a camera module and a more efficient driver such as the TB6612FNG.

## Conclusion

The design combines embedded programming, PWM motor control and Wi-Fi networking in one low-cost system that can be driven from any modern browser.
