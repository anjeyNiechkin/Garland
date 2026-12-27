// Новорічна гірлянда: Arduino Nano/Uno + WS2812B, 50 світлодіодів, 18 ефектів
// Бібліотека: FastLED (Library Manager)
//
// Підключення:
//   DIN гірлянди -> D6 через резистор 100-470 Ом
//   +5V          -> окремий блок живлення 5В (мінімум 3А для 50 LED)
//   GND          -> GND блока і GND Arduino (обов'язково разом)
//   Конденсатор 470-1000 мкФ між +5V і GND біля входу гірлянди
//   Кнопка (необов'язково): D12 -> GND (внутрішня підтяжка),
//   коротке натискання = наступний ефект

#include <FastLED.h>

#define NUM_LEDS      50
#define LED_PIN       6
#define BUTTON_PIN    12
#define BRIGHTNESS    120        // 0-255
#define CURRENT_LIMIT 2000       // мА, 0 = без обмеження
#define FRAME_MS      30
#define NUM_EFFECTS   18
#define ZONE_SIZE     20         // розмір зони для ефекту 16

CRGB leds[NUM_LEDS];
uint8_t effect = 0;
uint32_t effectTimer = 0;
uint8_t hue = 0;
bool restart = true;  // new

// тривалість кожного ефекту, с (порядок = номер case)
const uint8_t effectSec[NUM_EFFECTS] = {
  20, 20, 20, 20, 20, 20, 20, 20, 20,
  20, 20, 20, 20, 20, 20, 20, 20, 27   // 17: дихання кольорами (7 кольорів)
};

//  Вибір наступного ефекту
void nextEffect() {
  effect = (effect + 1) % NUM_EFFECTS;
  effectTimer = millis();
  FastLED.clear();
  bool restart = true;  // new
}

//  Обробка кнопки
void checkButton() {
  static bool last = HIGH;
  static uint32_t t = 0;
  bool now = digitalRead(BUTTON_PIN);
  if (now != last && millis() - t > 50) {
    t = millis();
    last = now;
    if (now == LOW) nextEffect();
  }
}

//  Ефекти
// 0: веселка
void fxRainbow() {
  fill_rainbow(leds, NUM_LEDS, hue, 5);
  hue++;
}

// 1: мерехтіння різнокольорових вогників
void fxTwinkle() {
  fadeToBlackBy(leds, NUM_LEDS, 30);
  if (random8() < 90) {
    leds[random8(NUM_LEDS)] = CHSV(random8(), 220, 255);
  }
}

// 2: червоно-зелені секції, що біжать
void fxRedGreen() {
  static uint16_t step = 0;
  step++;
  uint8_t shift = step / 8;
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    leds[i] = (((i + shift) / 3) % 2) ? CRGB::Red : CRGB::Green;
  }
}

// 3: комета, що біжить по гірлянді
void fxComet() {
  static uint8_t pos = 0;
  fadeToBlackBy(leds, NUM_LEDS, 50);
  leds[pos] = CHSV(hue, 255, 255);
  pos = (pos + 1) % NUM_LEDS;
  hue += 3;
}

// 4: тепле біле світло з іскорками
void fxWarmSparkle() {
  const CRGB base = CRGB(45, 18, 3);
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    nblend(leds[i], base, 25);
  }
  if (random8() < 100) {
    leds[random8(NUM_LEDS)] = CRGB(255, 170, 60);
  }
}

// 5: сніг
void fxSnow() {
  const CRGB base = CRGB(0, 4, 20);
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    nblend(leds[i], base, 40);
  }
  if (random8() < 50) {
    leds[random8(NUM_LEDS)] = CRGB(200, 220, 255);
  }
}

// 6: свічки (тепле мерехтіння)
void fxCandles() {
  static uint16_t t = 0;
  t += 12;
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    uint8_t n = inoise8(i * 60, t);
    uint8_t v = qadd8(40, scale8(n, 215));
    leds[i] = CHSV(14 + n / 16, 255, v);
  }
}

// 7: дихання з повільною зміною кольору
void fxBreath() {
  static uint8_t cnt = 0;
  //uint8_t v = beatsin8(10, 20, 255);
  uint8_t v = beatsin8(10, 60, 255);
  fill_solid(leds, NUM_LEDS, CHSV(hue, 255, v));
  if (++cnt >= 4) {
    cnt = 0;
    hue++;
  }
}

// 8: метеор з холодним хвостом
void fxMeteor() {
  static uint8_t pos = 0;
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    if (random8() < 128) leds[i].fadeToBlackBy(70);
  }
  for (uint8_t j = 0; j < 4; j++) {
    uint8_t p = (pos + NUM_LEDS - j) % NUM_LEDS;
    leds[p] = CRGB(200, 220, 255);
    leds[p].nscale8(255 - j * 60);
  }
  pos = (pos + 1) % NUM_LEDS;
}

// 9: біжучі вогні (кожен третій світиться, колір змінюється)
void fxChase() {
  static uint8_t step = 0, cnt = 0;
  fadeToBlackBy(leds, NUM_LEDS, 80);
  for (uint8_t i = step; i < NUM_LEDS; i += 3) {
    leds[i] = CHSV(hue, 255, 255);
  }
  if (++cnt >= 4) {
    cnt = 0;
    step = (step + 1) % 3;
    hue += 4;
  }
}

// 10: вогонь
void fxFire() {
  static uint8_t heat[NUM_LEDS];
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    heat[i] = qsub8(heat[i], random8(0, (55 * 10) / NUM_LEDS + 2));
  }
  for (uint8_t k = NUM_LEDS - 1; k >= 2; k--) {
    heat[k] = (heat[k - 1] + heat[k - 2] + heat[k - 2]) / 3;
  }
  if (random8() < 120) {
    uint8_t y = random8(5);
    heat[y] = qadd8(heat[y], random8(160, 255));
  }
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    leds[i] = HeatColor(heat[i]);
  }
}

// 11: світлодіод, що пливе вперед-назад зі шлейфом
void fxSinelon() {
  fadeToBlackBy(leds, NUM_LEDS, 40);
  uint8_t p = beatsin8(20, 0, NUM_LEDS - 1);
  leds[p] += CHSV(hue, 255, 255);
  hue += 2;
}

// 12: класична ялинкова гірлянда: червоний, зелений, золотий, зсув кольорів
void fxXmasBlink() {
  static uint8_t phase = 0, cnt = 0;
  const CRGB pal[3] = { CRGB::Red, CRGB::Green, CRGB(255, 150, 0) };
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    leds[i] = pal[(i + phase) % 3];
  }
  if (++cnt >= 25) {
    cnt = 0;
    phase = (phase + 1) % 3;
  }
}

// 13: північне сяйво (зелено-синьо-фіолетові хвилі)
void fxAurora() {
  static uint16_t t = 0;
  t += 6;
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    uint8_t n = inoise8(i * 40, t);
    leds[i] = CHSV(96 + n / 3, 255, qadd8(30, n));
  }
}

// 14: конфеті
void fxConfetti() {
  fadeToBlackBy(leds, NUM_LEDS, 12);
  leds[random8(NUM_LEDS)] += CHSV(hue + random8(64), 200, 255);
  hue++;
}

// 15: наростання кольору: один колір заповнює гірлянду від першого до останнього,
// потім коротка пауза і наступний колір
void fxFill() {
  static uint8_t count = 0, cnt = 0, wait = 0, h = 0;
  if (restart) count = cnt = wait = h = 0;
  for (uint8_t i = 0; i < count && i < NUM_LEDS; i++) {
    leds[i] = CHSV(h, 255, 255);
  }
  if (count < NUM_LEDS) {
    if (++cnt >= 2) {        // швидкість: 2 кадри на один світлодіод
      cnt = 0;
      count++;
    }
  } else if (++wait >= 40) { // пауза на повністю заповненій гірлянді
    wait = 0;
    count = 0;
    h += 43;                 // наступний колір
  }
}

// 16: зони по ZONE_SIZE світлодіодів: колір доходить до 21-го світлодіода,
// а на першому вже починається новий колір
void fxZones() {
  static uint16_t pos = 0;
  static uint8_t cnt = 0;
  if (restart) { pos = 0; cnt = 0;}
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    if (pos >= i) {
      uint16_t k = (pos - i) / ZONE_SIZE;   // номер кольору для цього світлодіода
      leds[i] = CHSV((uint8_t)(k * 43), 255, 255);
    }
  }
  if (++cnt >= 2) {          // швидкість: 2 кадри на один крок
    cnt = 0;
    pos++;
  }
}

// 17: усі світлодіоди разом: один колір плавно наростає і гасне, потім наступний колір
void fxBreathColors() {
  static const uint8_t cols[] = { 0, 24, 96, 128, 160, 192, 224 };  // червоний, оранж, зелений, бірюза, синій, фіолет, рожевий
  static uint8_t idx = 0, phase = 0;
  if (restart) idx = phase = 0;
  //uint8_t v = ease8InOutQuad(triwave8(phase));
  //uint8_t v = 25 + scale8(ease8InOutQuad(triwave8(phase)), 230);
  uint8_t v = 60 + scale8(ease8InOutQuad(triwave8(phase)), 195);
  fill_solid(leds, NUM_LEDS, CHSV(cols[idx], 255, v));
  phase += 2;                                   // швидкість: цикл = 128 кадрів (~3,8 с)
  if (phase == 0) idx = (idx + 1) % sizeof(cols);
}

void setup() {
  //  Налаштування
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, NUM_LEDS).setCorrection(TypicalLEDStrip);
  FastLED.setBrightness(BRIGHTNESS);
  if (CURRENT_LIMIT > 0) FastLED.setMaxPowerInVoltsAndMilliamps(5, CURRENT_LIMIT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  random16_add_entropy(analogRead(A0));
  FastLED.clear();
  FastLED.show();
  effectTimer = millis();
}

void loop() {
  checkButton();  //  перевірка, чи натискали кнопку

  if (millis() - effectTimer > effectSec[effect] * 1000UL) nextEffect();  //  через 20 секунд змінюємо ефект

  EVERY_N_MILLISECONDS(FRAME_MS) {
    switch (effect) {
      case 0:  fxRainbow();       break;      //  веселка
      case 1:  fxTwinkle();       break;      //  мерехтіння різнокольорових вогників
      case 2:  fxRedGreen();      break;      //  червоно-зелені секції, що біжать
      case 3:  fxComet();         break;      //  комета, що біжить по гірлянді
      case 4:  fxWarmSparkle();   break;      //  тепле біле світло з іскорками
      case 5:  fxSnow();          break;      //  сніг
      case 6:  fxCandles();       break;      //  свічки (тепле мерехтіння)
      case 7:  fxBreath();        break;      //  дихання з повільною зміною кольору
      case 8:  fxMeteor();        break;      //  метеор з холодним хвостом
      case 9:  fxChase();         break;      //  біжучі вогні (кожен третій світиться, колір змінюється)
      case 10: fxFire();          break;      //  вогонь
      case 11: fxSinelon();       break;      //  світлодіод, що пливе вперед-назад зі шлейфом
      case 12: fxXmasBlink();     break;      //  класична ялинкова гірлянда: червоний, зелений, золотий, зсув кольорів
      case 13: fxAurora();        break;      //  північне сяйво (зелено-синьо-фіолетові хвилі)
      case 14: fxConfetti();      break;      //  конфетті
      case 15: fxFill();          break;      //  наростання кольору: один колір заповнює гірлянду від першого до останнього, потім коротка пауза і наступний колір
      case 16: fxZones();         break;      //  зони по ZONE_SIZE світлодіодів: колір доходить до 21-го світлодіода, а на першому вже починається новий колір
      case 17: fxBreathColors();  break;      //  усі світлодіоди разом: один колір плавно наростає і гасне, потім наступний колір
    }
    restart = false;
    FastLED.show();
  }
}
