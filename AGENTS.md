# AGENTS.md: notes for AI helpers

You are helping someone build or change **RideOnRC**: an Arduino Nano that lets a hobby RC
radio drive a kids' ride-on car as an RC car (nobody rides in it) through BTS7960 motor
controllers. Most people asking are
beginners. Use plain, short words, one step at a time, and ask what parts they have before
you give pin numbers or code.

## Files

- `RideOnRC.ino`: the whole sketch. All settings are at the top, under `SETTINGS` and `PINS`.
- `wiring.svg`: the whole wiring picture. Part 1 shows the jumper wires, part 2 the power
  wires, and part 3 a board layout. `wiring-1-signal.svg`, `wiring-2-power.svg` and
  `wiring-3-board.svg` are the same file cropped to one part each (only the `viewBox` line
  differs), shown in README steps 4, 6 and 7. Edit `wiring.svg`, then copy it over each crop,
  keeping each crop's first line.
- `README.md`: the short how-to for people.

If you change pins or default settings in `RideOnRC.ino`, check whether `README.md` or `wiring.svg` (and its three crops) also need updating.

## Safety rules (always follow)

1. **Ask the person before changing** the arming logic, the failsafe / signal timeout, or the
   speed limits (`SPEED_*`, `MOTOR_MAX_VOLTS`, `ACCEL_MS`, `DECEL_MS`). Say what changes and why.
2. `VBAT_SENSE` stays `0` unless they have fitted the divider: 47k from battery + to A1, 10k
   from A1 to GND. With A1 unconnected it reads junk.
3. Every new feature is tested with the **wheels off the ground** first.
4. The BTS7960 has **no reverse-polarity protection**. Before any battery goes on, remind them
   to check B+ / B− with a meter, fit the fuse and have the main switch in reach.
5. Never connect the battery to the Nano's VIN pin. The UBEC gives 5V. Turn the main switch
   off before plugging the Nano into a computer.
6. **No kids in modified cars.** A converted kids' ride-on car is RC only, and nobody rides
   in it. If someone asks for ride-on features for a child (a seat switch, a child driving
   it, parent override while a kid sits in it), say no and point them to this rule.
   An **adult's own sit-on build** (see "Bigger motors and sit-on builds") is their call, but
   only with the failsafe set, the kill switch in thumb reach, an emergency stop that cuts the
   battery, and first runs at the 30% speed.
7. Nothing should make the car move unless it is armed.

## Hardware (the original build)

- Arduino Nano clone (ATmega328P), often with a CH340 or fake FTDI USB chip.
- FlySky FS-i6X transmitter, FS-iA10B receiver (FS-iA6B also works), in **PPM** mode.
- 2 × BTS7960 / IBT_2: driver A = rear motor, driver B = steering motor.
- Hobbywing 3A UBEC, jumper on 5V. 18V power-tool battery (Ozito 18V 4Ah
  on a 3D-printed adapter). Fuse and main switch on battery +. In Australia, Jaycar and
  Supercheap Auto are good local shops for wire and fuses.

## Pins

| From | To |
|---|---|
| Receiver CH1 S / + / − | D2 / 5V / GND (PPM must be on D2 or D3) |
| Driver A RPWM / LPWM / R_EN + L_EN | D9 / D10 / D7 |
| Driver B RPWM / LPWM / R_EN + L_EN | D3 / D11 / D8 |
| Each driver VCC / GND | Nano 5V / GND |
| R_IS / L_IS | not used |
| UBEC output | any spare receiver port (B/VCC on the original), black/brown wire to − |
| Battery + → fuse → switch | every driver B+, UBEC + |
| Battery − | every driver B−, UBEC − |
| Optional steering pot wiper | A0 (`STEER_FEEDBACK 1`) |
| Optional battery divider | A1 (`VBAT_SENSE 1`) |

Free pins: `D4`, `D5`, `D6`, `D12`, `D13` (LED), `A2`–`A7`. `D5`/`D6` do PWM at about 980 Hz because
only the `D3`/`D9`/`D10`/`D11` timers are sped up (`TCCR1B` and `TCCR2B`). Do **not** change
Timer0 to speed up `D5`/`D6` — Timer0 drives `millis()` and `delay()`, so changing it breaks
the failsafe timeout and accel/decel ramps.

**Joint wire counts:** each motor controller adds one wire to each joint.

| Joint | Wires |
|---|---|
| Nano 5V | 1 (receiver +) + 1 per controller VCC |
| Nano GND | 1 (receiver −) + 1 per controller GND |
| Battery + after the switch | 1 (UBEC +) + 1 per controller B+ |
| Battery − | 1 (UBEC −) + 1 per controller B− |

More than 3 wires under one screw is messy: twist and solder them to one lead, or use a small
terminal block or a Wago-style joiner.

**Wire:** shielded twin-core automotive wire for battery and motor runs. The original
build uses 15A / 16 AWG, which only just fits the BTS7960 screw terminals and stays cool.
Always pick parts rated well above the load, never right at their limit. The fuse is the
exception: always rate it **below** the wire, so the fuse is the weak link (e.g. 10–12A on 15A
wire). If it keeps blowing, fit thicker wire first, then a bigger fuse to match.

## Speeds and motor volts

Most ride-on cars have 12V motors. Average motor volts = speed % × `MOTOR_MAX_VOLTS` (18).
Without `VBAT_SENSE`, the code assumes a full 21V pack (duty scale 18/21), so the real volts
drop as the pack drains: at 18V the 100% speed gives about 15.4V.

| SwC | `SPEED_*` | Volts (fresh pack) |
|---|---|---|
| Up | 70 | ~12.6V |
| Middle | 83 | ~15.0V |
| Down | 100 | ~18V: over a 12V motor's rating, so there's a burn-out and gearbox risk |

Steering runs at `STEER_POWER = 83` (~15.0V) and automatically backs off to `STEER_HOLD_POWER = 35` after `STEER_HOLD_MAX_MS = 2500` ms at full lock. Both throttle and steering snap to 100% past 80% stick (`THROTTLE_FULL_AT = 800`, `STEER_FULL_AT = 800`).

Changing these is a speed-limit change: ask first (safety rule 1).

## Build habits to suggest

- Female (covered) connectors on the power side, male on the load side.
- Twist the joints into one: 3 red (receiver +, VCC A/B), 3 black (receiver −, GND A/B), and
  2 brown (R_EN + L_EN) per driver, each soldered to one female jumper.
- Red is +, black is −, everywhere. Photograph and label the car's wiring before cutting.
- Heat shrink on before soldering, tug test every crimp, and leave a little slack.
- Keep jumper wires away from motor wires (cross at right angles). Hot glue the jumper plugs.
- Battery off whenever working on it.

## Transmitter (FS-i6X)

- Channels: CH2 = throttle (right stick up/down), CH4 = steering (left stick left/right),
  CH5 = SwA arm / kill, CH6 = SwC speed (70 / 83 / 100 %), CH7 = VrA accel (2500..0 ms, optional),
  CH8 = VrB brake (4000..0 ms, optional).
- System → Aux. switches: SwA and SwC on, Ch = 8. Functions setup → Aux. channels: CH5 = SwA,
  CH6 = SwC, CH7 = VrA, CH8 = VrB.
- The receiver must be powered and bound (e.g. on the Nano over USB) for the RX setup
  settings to save.
- System → RX setup → Output mode → PPM, then power-cycle the receiver.
- Failsafe: SwA up, sticks centred, set CH5 and CH2 failsafe On.
- To arm, flip SwA up then down with the throttle centred. SwA up stops everything.

## Upload

- Turn the **main battery switch off** (or unplug the UBEC) before plugging the Nano into USB,
  so clones don't back-feed power and the car can't move on the bench.
- Arduino IDE: Board **Arduino Nano**, Processor **ATmega328P**. If it fails with "not in
  sync", use **ATmega328P (Old Bootloader)**.
- arduino-cli: `arduino-cli compile --upload -p <COMx> --fqbn arduino:avr:nano:cpu=atmega328 RideOnRC`
  (`cpu=atmega328old` for the old bootloader).
- No COM port: install the CH340 driver from WCH.

## Serial Monitor (115200 baud, 5 lines a second)

`RX ok  1500 1500 1000 1500 1000 1500 1500 1500 | thr 0 str 0 | off   83% | acc 1500 brk 600 | A 0 B 0`

From left to right this shows:
- `RX ok` or `NO RX`;
- CH1–CH8 in µs;
- the throttle and steer values;
- `off` or `ARMED`;
- the speed limit;
- the `acc` / `brk` ramp times in ms;
- the motor A and B outputs.

**LED:** fast blink = no radio, slow blink = radio OK but not armed, solid = armed.

## Common jobs

- **Two rear motors, same speed:** wire them in parallel on driver A, or add a driver C on the
  **same** pins as driver A (D9, D10, D7). No code change is needed.
- **Tank steering:** `DRIVE_MODE MODE_TANK`. Driver A = left, driver B = right, `TURN_GAIN`
  sets how hard it turns. It's only worth it with **one driven motor per side and swivel
  (caster) front wheels**, like a wheelchair. On a normal ride-on car (one rear motor plus
  steering) it isn't worth it: the steered front wheels drag and fight the turn. Turning mode
  is the better upgrade there.
- **A third motor of its own:** use D5 / D6 for PWM and D4 for EN, on a spare channel (CH3).
  This needs new code. Add it next to the A/B motor code, give it its own ramp, and stop it
  when the car is disarmed or the signal is lost.
- **Turning mode (wanted, not built yet):** slow the inside rear wheel on a turn, so the car
  turns sharper and the back doesn't slide (a diff-lock effect). It needs:
  - **2 rear motor controllers**, one per rear motor, plus the steering one, so 3 PWM pairs.
    D5 / D6 plus D4 is the free set.
  - **A steering position sensor**, because a plain steering motor gives no angle and every
    car steers differently. The sketch already reads a pot on A0 (`STEER_FEEDBACK`,
    `POT_LEFT`, `POT_RIGHT`). Use that reading to scale the inside wheel.
  - Agree the inside-wheel percentages with the person before you write the code.
- **GPS / programmable zones (planned for a future mower build):** Not built yet. An ATmega328P Nano has tight RAM/flash and no spare hardware UART for GPS + geofencing; suggest stepping up (e.g. ESP32 or Mega) if they start building it, and always require a hardware failsafe and physical battery/blade kill switch.
- **Off-road wheelchair / mobility builds (planned separate guides):** Intentionally over-specced adult off-road builds (see "Bigger motors and sit-on builds" and safety rule 6 — never a converted kids' ride-on toy; always failsafe, thumb-reach kill switch, physical battery-cut E-stop, and magnetic brake relay).
- **Bigger motors and sit-on builds** (for example 2 × 12V 200W or 350W wheelchair-style
  motors in tank mode):

  | Motor | Controller per motor | Wire | Fuse per motor |
  |---|---|---|---|
  | Stock ride-on (12V, ~5A) | BTS7960 | 15A / 16 AWG | 10–12A |
  | 200W 12V (~17A cruising, much more starting off) | BTS7960 with heatsink + fan (at its limit) | 10 AWG / 6 mm² | 30A |
  | 350W | 40A+ controller, not a BTS7960 | 8 AWG / 10 mm² | 40A |

  - **Battery:** use a 12V battery (LiFePO4 is good) for 12V motors, or set `MOTOR_MAX_VOLTS`
    to 12 on the 18V pack.
  - **Other controllers:** if the controller isn't RPWM / LPWM / EN style (for example
    PWM + DIR), change `setMotor()` to suit it and keep the same arming and failsafe logic.
  - **24V wheelchair systems:** the BTS7960 is rated to about 27V, so a fully charged 24V
    pack is close to its limit. Change `MOTOR_MAX_VOLTS` and `VBAT_FULL` to suit. Do **not**
    use the 47k/10k divider on 24V as-is — a freshly charged 24V pack (~28–29V) puts over 5V
    on `A1` and can damage the Nano. Re-calculate `VBAT_DIVIDER` with a higher-ratio divider
    before enabling `VBAT_SENSE`.
  - **Magnetic brakes** on wheelchair motors stay locked until they get power. Release them
    only while armed, from a spare pin through a relay.
  - **If an adult rides it:** see safety rule 6.
- **Other radios:** the receiver needs PPM output and at least 6 channels. With fewer
  channels, change the `CH_*` numbers.
- **Low-battery cutoff:** fit the A1 divider, then set `VBAT_SENSE 1`. Below 16V it drops to
  the low speed, and below 15V for 3 s the motors stop.

## Troubleshooting

| Problem | Fix |
|---|---|
| `NO RX` | S wire not on D2, or the receiver isn't in PPM mode |
| Slow blink, motors don't run | Not armed: SwA up, then down, throttle centred |
| CH5 / CH6 follow a knob | Turn the switches on under Aux. switches |
| A stick works backwards | Flip `INVERT_THROTTLE` / `INVERT_STEER` |
| A motor turns the wrong way | Swap its M+ / M− wires, or flip `INVERT_MOTOR_A` / `_B` |
| The car keeps going with the transmitter off | Set the failsafe |
| Steering motor hot or buzzing at full lock | Lower `STEER_POWER` |
| Motors or gearboxes hot | Lower `MOTOR_MAX_VOLTS` (12–14 is gentler on stock 12V motors) |
