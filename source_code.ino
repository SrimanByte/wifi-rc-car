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