// =====================================================================
//  NovaMax Enkoderli Mikro DC Motor (6V / 150 RPM) - L298N
//  Kart: Arduino Nano ESP32
//
//  Ilk (enkodersiz) motor kodundaki kalibrasyon AYNEN korunur:
//    - ENA = D5, IN1 = D4, IN2 = D3, POT = A0
//    - Serial 115200, analogReadResolution(12)
//    - Hiz: duty = map(ADC, 0, 4095, 0, 255)  (potansiyometre)
//    - Yon: IN1 = HIGH, IN2 = LOW
//    - Guncelleme/yazdirma araligi: 150 ms
//
//  Yeni eklenenler:
//    - Buton (1-0): basinca motor RUN_TIME_MS boyunca doner (1), sonra durur (0)
//    - Enkoder: olculen RPM seri ekrana yazilir (hiz kontrolu acik cevrim
//      kalir, yani motor eskisiyle ayni duty ile surulur)
//
//  Baglanti:
//    D5 -> L298N ENA (ENA jumper'i sokulmeli)
//    D4 -> L298N IN1,  D3 -> L298N IN2
//    A0 <- Potansiyometre orta ucu (uclar 3.3V ve GND)
//    D2 <- Buton (diger ucu GND, dahili pull-up kullaniliyor)
//    D6 <- Enkoder kanal A,  D7 <- Enkoder kanal B
//    Enkoder VCC -> 3.3V (ESP32 pinleri 5V toleransli DEGIL), GND ortak
// =====================================================================

// --- Ilk motor kodundan, degistirilmedi ---
#define ENA_PIN D5
#define IN1_PIN D4
#define IN2_PIN D3
#define POT_PIN A0

#define UPDATE_MS 150          // eski koddaki delay(150)

// --- Buton ---
#define BUTTON_PIN  D2
#define DEBOUNCE_MS 50

// Butona basinca motorun donecegi sure (ms). Eski kodda bu deger yok;
// kullanilacak sureyi buraya yazin.
#define RUN_TIME_MS 0
#if RUN_TIME_MS == 0
  #error "RUN_TIME_MS ayarlanmadi: motorun butona basinca kac ms donecegini yazin."
#endif

// --- Enkoder ---
#define ENC_A_PIN D6
#define ENC_B_PIN D7
// Datasheet'te verilmiyor (N20 tipi varsayim): motor mili basina 7 darbe,
// 1:100 disli. Mili elle 1 tur cevirip "SAYAC" degerinin 700 artip
// artmadigini kontrol edin; farkliysa bu iki degeri duzeltin.
#define ENC_PPR_MOTOR     7
#define MOTOR_GEAR_RATIO  100
#define ENC_PPR_OUT       (ENC_PPR_MOTOR * MOTOR_GEAR_RATIO)

volatile int32_t encCount = 0;

void IRAM_ATTR encoderISR() {
  // Kanal A yukselen kenar; B'nin seviyesi yonu verir
  if (digitalRead(ENC_B_PIN)) encCount--;
  else                        encCount++;
}

// --- Durum ---
bool     motorOn      = false;
uint32_t motorStartMs = 0;

bool     lastReading   = HIGH;
bool     buttonState   = HIGH;
uint32_t lastChangeMs  = 0;

uint32_t lastUpdateMs = 0;
int32_t  lastCount    = 0;

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  pinMode(ENA_PIN, OUTPUT);
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);
  digitalWrite(IN1_PIN, HIGH);
  digitalWrite(IN2_PIN, LOW);
  analogWrite(ENA_PIN, 0);              // acilista motor durur (0)

  pinMode(BUTTON_PIN, INPUT_PULLUP);

  pinMode(ENC_A_PIN, INPUT);
  pinMode(ENC_B_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(ENC_A_PIN), encoderISR, RISING);

  Serial.println("ADC  | DUTY | HIZ% | MOTOR | RPM | SAYAC");
}

// Debounce'lu buton: basildigi an (HIGH -> LOW) true dondurur
bool buttonPressed() {
  bool reading = digitalRead(BUTTON_PIN);
  uint32_t now = millis();
  if (reading != lastReading) {
    lastChangeMs = now;
    lastReading  = reading;
  }
  if ((now - lastChangeMs) > DEBOUNCE_MS && reading != buttonState) {
    buttonState = reading;
    if (buttonState == LOW) return true;
  }
  return false;
}

void loop() {
  uint32_t now = millis();

  // 1: butona basildi -> motoru calistir (calisirken yeni basis yok sayilir)
  if (buttonPressed() && !motorOn) {
    motorOn      = true;
    motorStartMs = now;
    analogWrite(ENA_PIN, map(analogRead(POT_PIN), 0, 4095, 0, 255)); // hemen basla
  }

  // 0: sure doldu -> motoru durdur
  if (motorOn && (now - motorStartMs) >= RUN_TIME_MS) {
    motorOn = false;
    analogWrite(ENA_PIN, 0);
  }

  // Eski koddaki 150 ms'lik dongu (delay yerine millis: buton kacmasin)
  if (now - lastUpdateMs >= UPDATE_MS) {
    uint32_t dt = now - lastUpdateMs;
    lastUpdateMs = now;

    int potVal = analogRead(POT_PIN);
    int duty   = map(potVal, 0, 4095, 0, 255);
    analogWrite(ENA_PIN, motorOn ? duty : 0);

    int32_t count = encCount;            // 32-bit okuma ESP32'de atomik
    int32_t delta = count - lastCount;
    lastCount = count;
    int32_t rpm = (delta * 60000L) / ((int32_t)ENC_PPR_OUT * (int32_t)dt);

    Serial.print(potVal);
    Serial.print("  |  ");
    Serial.print(duty);
    Serial.print("  |  %");
    Serial.print(map(duty, 0, 255, 0, 100));
    Serial.print("  |  ");
    Serial.print(motorOn ? 1 : 0);
    Serial.print("  |  ");
    Serial.print(rpm);
    Serial.print("  |  ");
    Serial.println(count);
  }
}
