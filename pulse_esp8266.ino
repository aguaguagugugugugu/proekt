// ============================================================
// ESP8266: импульс заданной "амплитуды" и длительности через ШИМ
// Пин: D1 (GPIO5)  ->  резистор 330-470 Ом  ->  пин 1 оптрона PC817C
// Ввод: "амплитуда длительность" (например: "128 500")
//       128 = скважность 50% (эквивалент 1.65 В), 500 = 500 мс
//
// У ESP8266 нет ЦАП, поэтому "амплитуда" задаётся скважностью ШИМ.
// Частота ШИМ высокая (20 кГц), чтобы оптрон усреднял её, а не
// передавал как отдельные импульсы.
// ============================================================

#define PWM_PIN 4   // GPIO5

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(PWM_PIN, OUTPUT);
  analogWriteRange(255);      // амплитуда 0-255, как в версии для ESP32
  analogWriteFreq(20000);     // 20 кГц
  analogWrite(PWM_PIN, 0);

  Serial.println();
  Serial.println("=== ESP8266: ШИМ-ИМПУЛЬС ===");
  Serial.println("Пин: D1 (GPIO5)");
  Serial.println();
  Serial.println("Введите: <амплитуда> <длительность_мс>");
  Serial.println("  амплитуда: 0-255  (0 = выкл, 255 = 100% скважность)");
  Serial.println("  длительность: мс");
  Serial.println();
  Serial.println("Примеры:");
  Serial.println("  128 500   -> 50% на 500 мс (эквивалент 1.65 В)");
  Serial.println("  255 1000  -> 100% на 1 сек (3.3 В)");
  Serial.println("  64 200    -> 25% на 200 мс (эквивалент 0.83 В)");
  Serial.println();
}

void loop() {
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();

    if (input.length() == 0) return;

    // Разбираем два числа
    int space = input.indexOf(' ');
    if (space == -1) {
      Serial.println("Ошибка: нужно два числа через пробел");
      return;
    }

    int amplitude = input.substring(0, space).toInt();
    int duration  = input.substring(space + 1).toInt();

    // Проверки
    if (amplitude < 0 || amplitude > 255) {
      Serial.println("Ошибка: амплитуда 0-255");
      return;
    }
    if (duration <= 0 || duration > 60000) {
      Serial.println("Ошибка: длительность 1-60000 мс");
      return;
    }

    // Эквивалентное среднее напряжение
    float voltage = amplitude * 3.3 / 255.0;

    Serial.println();
    Serial.println("=== ИМПУЛЬС ===");
    Serial.print("Амплитуда: ");
    Serial.print(amplitude);
    Serial.print(" (");
    Serial.print(voltage, 2);
    Serial.println(" В экв.)");
    Serial.print("Длительность: ");
    Serial.print(duration);
    Serial.println(" мс");

    // Импульс
    digitalWrite(PWM_PIN,LOW);
    delay(duration);          // delay() на ESP8266 сам обслуживает WiFi-стек
    digitalWrite(PWM_PIN, HIGH);

    Serial.println("Импульс завершён");
    Serial.println();
  }
}
