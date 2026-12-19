/*
  RideOnRC.ino
  Kids' ride-on car RC conversion (RC only — nobody rides in a modified car)

  Hardware:
    - Arduino Nano (ATmega328P)
    - 2x BTS7960 43A H-bridge driver
    - FlySky FS-i6X transmitter + FS-iA6B or FS-iA10B receiver, set to PPM output
    - 18V power-tool battery (stock 12V motors, voltage capped in software)

  What it does:
    - Reads all receiver channels from one wire (PPM) on D2
    - Arm/kill switch (SWA) and a 3-position speed limit (SWC: 30% / 60% / 100%)
    - Smooth acceleration and braking, so the plastic gearboxes aren't jerked around
    - Stops the car if the radio signal is lost
    - Two layouts: drive motor + steering motor, or left/right (tank) motors

  First tests: put the car on blocks with the wheels off the ground.
*/

// ============================ SETTINGS ============================

// How the two BTS7960 drivers are used:
//   MODE_DRIVE_STEER: driver A = rear drive motor(s), driver B = steering motor
//   MODE_TANK:        driver A = left motor,          driver B = right motor
#define MODE_DRIVE_STEER 0
#define MODE_TANK        1
#define DRIVE_MODE       MODE_DRIVE_STEER

// 1 = the steering motor has a position potentiometer wired to A0
//     (DRIVE_STEER mode only). 0 = plain motor, no position sensing.
#define STEER_FEEDBACK 0

// 1 = print receiver channels and motor outputs to the Serial Monitor (115200 baud)
#define DEBUG 1

// Transmitter channels, numbered as on the FS-i6X screen
const uint8_t CH_STEER    = 4;   // left stick left/right (springs back to centre)
const uint8_t CH_THROTTLE = 2;   // right stick up/down (springs back to centre)
const uint8_t CH_ARM      = 5;   // SWA: down = armed, up = motors off
const uint8_t CH_SPEED    = 6;   // SWC: up = slow, middle = medium, down = fast
const uint8_t CH_ACCEL    = 7;   // VrA: left = 2500 ms soft-start, right = 0 ms instant power & reverse
const uint8_t CH_DECEL    = 8;   // VrB: left = 4000 ms slow roll-out, mid = 2000 ms, right = 0 ms instant brake

// Top speed for each SWC position, in percent
const uint8_t SPEED_LOW  = 70;   // ~12.6V on fresh pack
const uint8_t SPEED_MID  = 83;   // ~15.0V on fresh pack
const uint8_t SPEED_HIGH = 100;  // ~18.0V on fresh pack

// Ramping fallback (when CH7/CH8 aren't assigned) and VrA/VrB knob max ranges
const uint16_t ACCEL_MS     = 1500;
const uint16_t DECEL_MS     = 600;
const uint16_t ACCEL_MAX_MS = 2500;
const uint16_t DECEL_MAX_MS = 4000;

const int16_t  STICK_DEADBAND    = 40;    // out of 1000; ignore tiny stick movement
const int16_t  THROTTLE_FULL_AT  = 800;   // out of 1000 (80%); stick past this snaps to 100%
const int16_t  STEER_FULL_AT     = 800;   // out of 1000 (80%); stick past this snaps to 100%
const uint16_t SIGNAL_TIMEOUT_MS = 250;   // no radio for this long = stop

// Flip these if a stick or motor works backwards
const bool INVERT_THROTTLE = false;
const bool INVERT_STEER    = false;
const bool INVERT_MOTOR_A  = false;
const bool INVERT_MOTOR_B  = false;

// MODE_DRIVE_STEER: steering motor power in percent. A plain steering motor keeps
// pushing against the end stop while the stick is held, so keep this moderate.
const uint8_t  STEER_POWER       = 83;    // ~15.0V full time
const uint16_t STEER_HOLD_MAX_MS = 2500;  // back off after holding full lock for 2.5 s
const uint8_t  STEER_HOLD_POWER  = 35;    // cooler hold power to protect steering motor

// MODE_TANK: how hard the car turns, in percent
const uint8_t TURN_GAIN = 60;

// ---- Battery: 18V power-tool pack (5 Li-ion cells: 21V full, 18V nominal, 15V empty) ----

// 1 = battery voltage divider wired to A1: 47k from battery + to A1, 10k from A1 to GND.
// 0 = no resistors fitted (A1 left unconnected would read random values). The motor
//     voltage is then capped assuming a full 21V pack, and there is NO flat-battery cutoff.
#define VBAT_SENSE 0

// Highest average voltage the motors get at full throttle. The PWM is scaled to
// suit the battery's charge, so top speed stays the same from full to nearly flat.
//   18.0 = the full 18V upgrade (fresh 21V pack is trimmed down to 18V)
//   12-14 = gentler on stock 12V motors and gearboxes
const float MOTOR_MAX_VOLTS = 18.0;

const float VBAT_FULL    = 21.0;   // assumed battery voltage when it can't be measured
const float VBAT_DIVIDER = 5.7;    // (47k + 10k) / 10k
const float VBAT_LOW     = 16.0;   // below this for 3 s: top speed drops to SPEED_LOW
const float VBAT_CUTOFF  = 15.0;   // below this for 3 s: motors off until power is cycled

// Steering potentiometer (only used when STEER_FEEDBACK is 1).
// Turn the wheels by hand to each lock and read "pot" in the Serial Monitor.
const int POT_LEFT  = 300;    // A0 reading at full left lock
const int POT_RIGHT = 700;    // A0 reading at full right lock
const int STEER_KP  = 5;      // motor output per count of position error
const int STEER_HOLD_BAND = 6;  // close enough: stop pushing

// ============================ PINS ============================
// D9/D10 and D3/D11 are used for PWM because their timers can be sped up
// without upsetting millis(). D5/D6 would work but stay at ~980 Hz.

const uint8_t PIN_PPM = 2;    // receiver "CH1" signal pin in PPM mode (must be D2 or D3)

const uint8_t A_RPWM = 9;     // driver A RPWM
const uint8_t A_LPWM = 10;    // driver A LPWM
const uint8_t A_EN   = 7;     // driver A R_EN and L_EN joined together

const uint8_t B_RPWM = 3;     // driver B RPWM
const uint8_t B_LPWM = 11;    // driver B LPWM
const uint8_t B_EN   = 8;     // driver B R_EN and L_EN joined together

const uint8_t PIN_POT = A0;   // steering pot wiper (optional)
const uint8_t PIN_VBAT = A1;  // battery voltage divider (optional)
const uint8_t PIN_LED = LED_BUILTIN;

const uint16_t LOOP_MS = 10;  // control loop runs 100 times a second

// ============================ RECEIVER (PPM) ============================

const uint8_t MAX_CH = 10;
volatile uint16_t ppmValue[MAX_CH];
volatile uint8_t  ppmChannels = 0;
volatile uint32_t ppmFrameMs  = 0;

// Runs on every rising edge of the PPM signal. The time between edges is the
// channel value in microseconds (1000-2000); a gap over ~2.7 ms marks a new frame.
void ppmISR() {
  static uint32_t lastUs = 0;
  static uint16_t buf[MAX_CH];
  static uint8_t  ch  = 0;
  static bool     bad = false;

  uint32_t now   = micros();
  uint32_t width = now - lastUs;
  lastUs = now;

  if (width > 2700) {
    if (!bad && ch >= 4) {          // only keep complete, sane frames
      for (uint8_t i = 0; i < ch; i++) ppmValue[i] = buf[i];
      ppmChannels = ch;
      ppmFrameMs  = millis();
    }
    ch  = 0;
    bad = false;
  } else if (ch < MAX_CH) {
    if (width < 750 || width > 2250) bad = true;
    buf[ch++] = (uint16_t)width;
  } else {
    bad = true;
  }
}

uint16_t rc[MAX_CH];
uint8_t  rcCount  = 0;
bool     signalOk = false;

void readReceiver() {
  noInterrupts();
  uint8_t n = ppmChannels;
  for (uint8_t i = 0; i < n; i++) rc[i] = ppmValue[i];
  uint32_t lastFrame = ppmFrameMs;
  interrupts();

  rcCount  = n;
  signalOk = (n > 0) && (millis() - lastFrame < SIGNAL_TIMEOUT_MS);
}

bool hasChannel(uint8_t ch) { return ch >= 1 && ch <= rcCount; }

// Channel in microseconds; 1500 (centre) if that channel isn't being sent
uint16_t channelUs(uint8_t ch) { return hasChannel(ch) ? rc[ch - 1] : 1500; }

// Stick as -1000..+1000 with the deadband removed
int16_t stick(uint8_t ch, bool invert) {
  int32_t v = ((int32_t)channelUs(ch) - 1500) * 2;
  v = constrain(v, -1000, 1000);
  if (abs(v) <= STICK_DEADBAND) return 0;
  v = (v > 0) ? v - STICK_DEADBAND : v + STICK_DEADBAND;
  v = v * 1000 / (1000 - STICK_DEADBAND);   // still reaches full at the stick end
  return invert ? -v : v;
}

// ============================ BATTERY ============================

float    vbat          = 0;      // smoothed battery voltage (under 5 = not measured)
bool     batteryLow    = false;  // latched until power is cycled
bool     batteryCutoff = false;  // latched until power is cycled
uint16_t dutyScale     = 1000;   // full throttle = this many thousandths of full PWM

uint16_t scaleFor(float volts) {
  float s = MOTOR_MAX_VOLTS / volts;
  return s >= 1.0 ? 1000 : (uint16_t)(s * 1000);
}

// Called every loop. Voltage sags while the motors pull hard, so the low and
// cutoff levels only count after 3 seconds in a row below them.
void updateBattery() {
#if VBAT_SENSE
  static uint16_t lowTicks = 0, cutTicks = 0;
  const uint16_t HOLD_TICKS = 3000 / LOOP_MS;

  float raw = analogRead(PIN_VBAT) * (5.0 / 1023.0) * VBAT_DIVIDER;
  vbat += (raw - vbat) * 0.05;   // smoothing

  if (vbat < 5.0) {              // on USB only, or divider not wired
    dutyScale = scaleFor(VBAT_FULL);
    lowTicks = cutTicks = 0;
    return;
  }
  dutyScale = scaleFor(vbat);

  if (vbat < VBAT_LOW)    { if (++lowTicks >= HOLD_TICKS) batteryLow = true; }    else lowTicks = 0;
  if (vbat < VBAT_CUTOFF) { if (++cutTicks >= HOLD_TICKS) batteryCutoff = true; } else cutTicks = 0;
#else
  dutyScale = scaleFor(VBAT_FULL);
#endif
}

uint8_t speedLimit() {
  uint8_t limit;
  if (!hasChannel(CH_SPEED)) limit = SPEED_LOW;   // switch not set up: play safe
  else {
    uint16_t us = channelUs(CH_SPEED);
    if (us < 1300)      limit = SPEED_LOW;
    else if (us < 1700) limit = SPEED_MID;
    else                limit = SPEED_HIGH;
  }
  if (batteryLow && limit > SPEED_LOW) limit = SPEED_LOW;   // limp home
  return limit;
}

bool armSwitchOn() { return hasChannel(CH_ARM) && channelUs(CH_ARM) > 1700; }

// Maps a 1000..2000 us knob to maxMs..0 ms (full right >=1950 us = 0 ms instant).
uint16_t knobRampMs(uint8_t ch, uint16_t maxMs, uint16_t fallbackMs) {
  if (!hasChannel(ch)) return fallbackMs;
  int32_t us = constrain((int32_t)channelUs(ch), 1000, 2000);
  if (us >= 1950) return 0;
  return (uint16_t)((uint32_t)(1950 - us) * maxMs / 950);
}

// ============================ MOTORS ============================

// Change towards target by at most one step per loop. Slowing down uses the
// (faster) decel step, and a change of direction always passes through zero.
int16_t rampToward(int16_t cur, int16_t target, int16_t accelStep, int16_t decelStep) {
  if (target > cur) {
    int16_t next = cur + (cur < 0 ? decelStep : accelStep);
    if (cur < 0 && next > 0) next = 0;
    return next > target ? target : next;
  }
  if (target < cur) {
    int16_t next = cur - (cur > 0 ? decelStep : accelStep);
    if (cur > 0 && next < 0) next = 0;
    return next < target ? target : next;
  }
  return cur;
}

// speed: -1000..+1000. Zero holds both sides low, which brakes the motor.
void setMotor(uint8_t rpwm, uint8_t lpwm, int16_t speed, bool invert) {
  if (invert) speed = -speed;
  uint8_t duty = (uint32_t)abs(speed) * 255 * dutyScale / 1000000UL;
  if (speed > 0) {
    analogWrite(lpwm, 0);
    analogWrite(rpwm, duty);
  } else if (speed < 0) {
    analogWrite(rpwm, 0);
    analogWrite(lpwm, duty);
  } else {
    analogWrite(rpwm, 0);
    analogWrite(lpwm, 0);
  }
}

int potReading = -1;

int16_t steeringOutput(int16_t steer) {
#if STEER_FEEDBACK
  potReading = analogRead(PIN_POT);
  if (potReading < 20 || potReading > 1003) return 0;   // pot wire broken: don't steer
  int32_t target = map(steer, -1000, 1000, POT_LEFT, POT_RIGHT);
  int32_t error  = target - potReading;
  if (abs(error) <= STEER_HOLD_BAND) return 0;
  int32_t limit = (int32_t)STEER_POWER * 10;
  return constrain(error * STEER_KP, -limit, limit);
#else
  static int8_t   holdDir = 0;
  static uint16_t holdMs  = 0;
  int8_t dir = (steer > 0) ? 1 : (steer < 0 ? -1 : 0);
  if (dir == 0 || dir != holdDir) {
    holdDir = dir;
    holdMs  = 0;
  } else if (holdMs < STEER_HOLD_MAX_MS) {
    holdMs += LOOP_MS;
  }
  uint8_t pwr = (holdMs >= STEER_HOLD_MAX_MS) ? STEER_HOLD_POWER : STEER_POWER;
  return (int32_t)steer * pwr / 100;
#endif
}

// ============================ MAIN ============================

bool     armed            = false;
bool     armSwitchSeenOff = false;   // after power-up, SWA must be seen off before arming
uint16_t curAccelMs       = ACCEL_MS;
uint16_t curDecelMs       = DECEL_MS;
int16_t outA = 0, outB = 0;
int16_t thr = 0, str = 0;

void setup() {
  // Drivers stay disabled until the pins are set up
  pinMode(A_EN, OUTPUT); digitalWrite(A_EN, LOW);
  pinMode(B_EN, OUTPUT); digitalWrite(B_EN, LOW);
  pinMode(A_RPWM, OUTPUT); pinMode(A_LPWM, OUTPUT);
  pinMode(B_RPWM, OUTPUT); pinMode(B_LPWM, OUTPUT);
  pinMode(PIN_LED, OUTPUT);

  // PWM ~3.9 kHz instead of ~490 Hz: smoother and quieter motors.
  TCCR1B = (TCCR1B & 0b11111000) | 0x02;   // Timer1: D9, D10
  TCCR2B = (TCCR2B & 0b11111000) | 0x02;   // Timer2: D3, D11

  setMotor(A_RPWM, A_LPWM, 0, false);
  setMotor(B_RPWM, B_LPWM, 0, false);
  digitalWrite(A_EN, HIGH);
  digitalWrite(B_EN, HIGH);

  pinMode(PIN_PPM, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_PPM), ppmISR, RISING);

#if DEBUG
  Serial.begin(115200);
  Serial.println(F("RideOnRC ready. Flick SWA up, then down to arm."));
#endif
}

void updateLed(uint32_t now) {
  bool on;
  if (batteryCutoff)  on = (now % 1000) < 100;  // short blip each second: battery flat
  else if (!signalOk) on = (now / 100) % 2;     // fast blink: no radio
  else if (!armed) on = (now / 500) % 2;   // slow blink: radio OK, not armed
  else             on = true;              // solid: armed
  digitalWrite(PIN_LED, on);
}

#if DEBUG
void printStatus() {
  Serial.print(signalOk ? F("RX ok  ") : F("NO RX  "));
  for (uint8_t i = 1; i <= 8; i++) {
    Serial.print(channelUs(i));
    Serial.print(' ');
  }
  Serial.print(F("| thr "));  Serial.print(thr);
  Serial.print(F(" str "));   Serial.print(str);
  Serial.print(armed ? F(" | ARMED ") : F(" | off   "));
  Serial.print(speedLimit()); Serial.print('%');
  Serial.print(F(" | acc ")); Serial.print(curAccelMs);
  Serial.print(F(" brk "));   Serial.print(curDecelMs);
  Serial.print(F(" | A "));   Serial.print(outA);
  Serial.print(F(" B "));     Serial.print(outB);
#if VBAT_SENSE
  Serial.print(F(" | "));     Serial.print(vbat, 1); Serial.print('V');
  if (batteryCutoff)   Serial.print(F(" FLAT-motors off"));
  else if (batteryLow) Serial.print(F(" LOW-speed limited"));
#endif
#if STEER_FEEDBACK
  Serial.print(F(" | pot ")); Serial.print(potReading);
#endif
  Serial.println();
}
#endif

void loop() {
  static uint32_t lastTick  = 0;
  static uint32_t lastPrint = 0;
  uint32_t now = millis();
  if (now - lastTick < LOOP_MS) return;
  lastTick = now;

  readReceiver();
  updateBattery();
  thr = stick(CH_THROTTLE, INVERT_THROTTLE);
  if (thr > THROTTLE_FULL_AT)       thr = 1000;
  else if (thr < -THROTTLE_FULL_AT) thr = -1000;
  str = stick(CH_STEER, INVERT_STEER);
  if (str > STEER_FULL_AT)       str = 1000;
  else if (str < -STEER_FULL_AT) str = -1000;

  // Arming: switch on, stick centred, and (after power-up) the switch was seen off.
  // Losing the signal, flicking SWA up or a flat battery disarms immediately.
  if (signalOk && !armSwitchOn()) armSwitchSeenOff = true;
  if (!signalOk || !armSwitchOn() || batteryCutoff) {
    armed = false;
  } else if (!armed && armSwitchSeenOff && thr == 0) {
    armed = true;
  }

  curAccelMs = knobRampMs(CH_ACCEL, ACCEL_MAX_MS, ACCEL_MS);
  curDecelMs = knobRampMs(CH_DECEL, DECEL_MAX_MS, DECEL_MS);
  const int16_t accelStep = (curAccelMs == 0) ? 2000 : (int16_t)((int32_t)1000 * LOOP_MS / curAccelMs + 1);
  const int16_t decelStep = (curDecelMs == 0) ? 2000 : (int16_t)((int32_t)1000 * LOOP_MS / curDecelMs + 1);

  if (!armed) {
    outA = 0;     // stop now (motor braked), no ramp
    outB = 0;
  } else {
    uint8_t limit = speedLimit();
#if DRIVE_MODE == MODE_TANK
    int32_t turn  = (int32_t)str * TURN_GAIN / 100;
    int32_t left  = thr + turn;
    int32_t right = thr - turn;
    int32_t biggest = max(abs(left), abs(right));
    if (biggest > 1000) {
      left  = left  * 1000 / biggest;
      right = right * 1000 / biggest;
    }
    int16_t tgtA = left  * limit / 100;
    int16_t tgtB = right * limit / 100;
    outA = (tgtA != 0 && curAccelMs == 0) ? tgtA : rampToward(outA, tgtA, accelStep, decelStep);
    outB = (tgtB != 0 && curAccelMs == 0) ? tgtB : rampToward(outB, tgtB, accelStep, decelStep);
#else
    int16_t tgtA = (int32_t)thr * limit / 100;
    outA = (tgtA != 0 && curAccelMs == 0) ? tgtA : rampToward(outA, tgtA, accelStep, decelStep);
    outB = steeringOutput(str);   // steering responds straight away
#endif
  }

  setMotor(A_RPWM, A_LPWM, outA, INVERT_MOTOR_A);
  setMotor(B_RPWM, B_LPWM, outB, INVERT_MOTOR_B);
  updateLed(now);

#if DEBUG
  if (now - lastPrint >= 200) {
    lastPrint = now;
    printStatus();
  }
#endif
}
