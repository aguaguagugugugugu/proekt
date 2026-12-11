// ============================================================
// ESP8266: чтение сигнала с A0 + цифровой фильтр высоких частот
// (убирает фон 50 Гц и его гармоники 100/150 Гц, оставляет тоны от ~300 Гц)
//
// Подключение (плата NodeMCU / Wemos):
//   сигнал ──[10 кОм]──[1 мкФ]──┬── A0
//                               ├──[10 кОм]── 3V3
//                               └──[10 кОм]── G
//   земля приёмника ─────────────── G платы
//
// Команды (115200): s = статистика, p = график (после фильтра),
//                   r = график без фильтра (для сравнения)
// ============================================================

#include <ESP8266WiFi.h>

const float FS     = 8000.0;   // частота дискретизации, Гц
const int   N      = 400;      // окно 50 мс
const float FC     = 300.0;    // срез фильтра, Гц (всё ниже подавляется)
const int   HYST   = 8;        // гистерезис счёта периодов (после фильтра)
const int   MIN_PP = 12;       // размах меньше этого считаем тишиной

int   buf[N];
char  mode = 's';
float A;                       // коэффициент фильтра

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_OFF);
  A = 1.0 / (1.0 + 2.0 * PI * FC / FS);   // ФВЧ 1-го порядка
  delay(500);
  Serial.println();
  Serial.println("Чтение A0 с фильтром ~300 Гц. s = статистика, p = график, r = сырой график");
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 's' || c == 'p' || c == 'r') mode = c;
  }

  // 1. отсчёты (без Serial внутри цикла)
  const unsigned long dt = (unsigned long)(1000000.0 / FS);
  unsigned long t = micros();
  for (int i = 0; i < N; i++) {
    buf[i] = analogRead(A0);
    t += dt;
    while ((long)(micros() - t) < 0) { }
  }

  // 2. проверки по сырому сигналу (до фильтра)
  int rawMin = 1023, rawMax = 0;
  long sum = 0;
  for (int i = 0; i < N; i++) {
    if (buf[i] < rawMin) rawMin = buf[i];
    if (buf[i] > rawMax) rawMax = buf[i];
    sum += buf[i];
  }
  int rawMean = sum / N;

  if (mode == 'r') {                       // сырой график
    for (int i = 0; i < N; i++) Serial.println(buf[i]);
    return;
  }

  // 3. фильтр высоких частот: y[i] = A * (y[i-1] + x[i] - x[i-1])
  float y = 0;
  int   xp = buf[0];
  for (int i = 0; i < N; i++) {
    int x = buf[i];
    y = A * (y + x - xp);
    xp = x;
    buf[i] = (int)y;                       // теперь значения около нуля
  }

  if (mode == 'p') {                       // график после фильтра
    for (int i = 0; i < N; i++) Serial.println(buf[i]);
    return;
  }

  // 4. размах и оценка частоты по отфильтрованному сигналу
  int mn = 32767, mx = -32768;
  for (int i = 0; i < N; i++) {
    if (buf[i] < mn) mn = buf[i];
    if (buf[i] > mx) mx = buf[i];
  }
  int pp = mx - mn;

  int  crossings = 0;
  bool high = (buf[0] > HYST);
  for (int i = 1; i < N; i++) {
    if (!high && buf[i] > HYST)       { high = true; crossings++; }
    else if (high && buf[i] < -HYST)  { high = false; }
  }
  float freq = crossings / (N / FS);

  // 5. вывод
  Serial.print("сырой: min="); Serial.print(rawMin);
  Serial.print(" max=");       Serial.print(rawMax);
  Serial.print(" mean=");      Serial.print(rawMean);
  Serial.print("  | после фильтра: размах="); Serial.print(pp);
  if (pp >= MIN_PP) {
    Serial.print("  частота~"); Serial.print(freq, 0); Serial.print(" Гц");
  } else {
    Serial.print("  [тишина / сигнала нет]");
  }
  if (rawMin <= 5 || rawMax >= 1018) Serial.print("  [ПЕРЕГРУЗ]");
  if (rawMean < 400 || rawMean > 620) Serial.print("  [mean далёк от 512: проверьте делитель]");
  Serial.println();

  delay(450);
}
