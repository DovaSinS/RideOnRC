<div align="center">

<p>
  <img src="hero.svg" alt="RideOnRC — 4x4 radio-controlled ride-on car" width="100%">
</p>

<p>
  <img src="https://img.shields.io/badge/Arduino-Nano-00979D?style=for-the-badge&logo=arduino&logoColor=white" alt="Arduino Nano">
  <img src="https://img.shields.io/badge/Radio-FlySky%20FS--i6X%20(PPM)-1F6FEB?style=for-the-badge" alt="FlySky FS-i6X">
  <img src="https://img.shields.io/badge/Drivers-2%20%C3%97%20BTS7960-D97706?style=for-the-badge" alt="2x BTS7960">
  <img src="https://img.shields.io/badge/Licence-MIT-6E7681?style=for-the-badge" alt="MIT Licence">
</p>

<p>
  <a href="#overview">Overview</a> ·
  <a href="#1-get-the-parts">Parts&nbsp;List</a> ·
  <a href="#build-guide">Build&nbsp;Guide</a> ·
  <a href="#6-wire-it-up">Wiring</a> ·
  <a href="#quick-troubleshooting">Troubleshooting</a> ·
  <a href="#future-plans">Future&nbsp;Plans</a> ·
  <a href="#want-more-ask-an-ai">Ask&nbsp;an&nbsp;AI</a>
</p>

</div>

---

> [!CAUTION]
> **This is only for converting the car to RC — please don't put your kids in a modified car.**
> Once it's converted, nobody rides in it. It's driven from the transmitter only, as an RC car. The new parts run it faster and harder than it was built for, and none of it is tested for a child sitting in it.

> [!IMPORTANT]
> **Disclaimer:** This is a hobby project, not a tested product. The code and this guide were written with AI. I built it, tested it on my car and it works well, but you build and use it at your own risk. Test everything with the wheels off the ground first, and check the battery wiring before it goes on. I'm not responsible for damage or injury.

---

## Overview

**Why a hobby RC radio instead of Bluetooth or an Xbox controller?**
I wanted something reliable. A proper RC radio gives you real range, a hardware failsafe, and plenty of switches — plus one transmitter can run multiple projects, and extra receivers are only about **$20** each.

### What it does

- **Smooth throttle:** push the stick a little to go slow, and push past **80%** to snap straight to **100%** for quick full-power bursts.
- **3 top speeds on one switch (`SwC`):** **70%** (~12.6V), **83%** (~15V), and **100%** (~18V) *(easy to change in the code, or ask an AI)*. Steering runs at **83%** (~15V, `STEER_POWER`), snaps to **100%** past 80% stick, and automatically backs off to **35%** after **2.5 s** at full lock so the motor stays cool.
- **Arm / kill switch (`SwA`):** flip it up and everything stops at once.
- **Live soft-start & brake dials (`VrA` / `VrB`):** tune ramp times on the fly — **`VrA` (`CH7`)** dials soft-start from **2.5 s** (left) down to **0 s** instant power & reverse (right), and **`VrB` (`CH8`)** dials braking/coast from **4 s** slow roll-out (left) through **2 s** (middle) to **0 s** instant brake (right). *(If `CH7`/`CH8` aren't assigned, it safely falls back to 1.5 s accel / 0.6 s brake.)*
- **Failsafe:** stops by itself if the radio signal is lost.

### Speed switch & motor voltage

Most kids' ride-on cars have **12V** motors. This build runs them on an **18V** battery, so here's roughly what the rear motor gets at full throttle (fresh battery):

| Speed switch (`SwC`) | Top speed | Motor gets about | What it's like |
| :--- | :---: | :---: | :--- |
| **Up** | **70%** | ~12.6V | Stock 12V motor speed — good for testing & cruising |
| **Middle** | **83%** | ~15V | Brisk everyday driving (slight boost over 12V) |
| **Down** | **100%** | ~18V | ⚠️ **Danger zone:** 50% over a 12V motor — overheats quickly and can burn out motors or strip gearboxes. Best saved for short full-throttle bursts |

<details>
<summary><b>How does voltage capping work?</b> (optional)</summary>

The Nano switches battery power on and off thousands of times a second, and the motor feels the average. The code caps full power at `18V` (`MOTOR_MAX_VOLTS`), and each switch position is a percentage of that. As the battery runs down, these numbers drop a bit. Want it gentler? Set `MOTOR_MAX_VOLTS` to `12.0` and `100%` becomes `12V`.

</details>

---

## Build guide

The first half is done **safely on your desk over USB** — no battery or motors needed until Step 5.

| Step | What you do | Where |
| :---: | :--- | :--- |
| **1** | [Get the parts](#1-get-the-parts) — radio, Nano, drivers, wires, tools | — |
| **2** | [Load the code](#2-load-the-code) — upload `RideOnRC.ino` to the Nano | Desk (USB only) |
| **3** | [Set up the radio](#3-set-up-the-radio) — switches, PPM mode, failsafe | Desk (USB only) |
| **4** | [Quick bench test](#4-quick-bench-test) — check sticks & kill switch in Serial Monitor | Desk (USB only) |
| **5** | [Strip the car](#5-strip-the-car) — find & label rear + steering motor wires | In the car |
| **6** | [Wire it up](#6-wire-it-up) — thin jumper wires first, thick power wires second | On the bench |
| **7** | [Mount it](#7-mount-it) — screw down, separate signal & power, hot-glue plugs | On the board |
| **8** | [Safety check and first drive](#8-safety-check-and-first-drive) — polarity check, wheels off ground, test | Driveway |

---

## 1. Get the parts

| Car (Amazon) | First build (eBay parts) | My order (with spares) | Build #2+ (reuse radio) |
| :---: | :---: | :---: | :---: |
| **~$150** | **~$173** *(+ wire, fuse, switch)* | **$226.82** on eBay *(~$250 w/ local parts)* | **~$70** *(or ~$45 using spares)* |

### ⚡ Electronics

| Photo | Part | What it's for | My order | Buy |
| :---: | :--- | :--- | :---: | :---: |
| <img src="images/rc-radio.jpg" width="64" alt="RC transmitter and receiver"> | **FlySky FS-i6X** + **FS-iA10B** or **FS-iA6B** receiver | Driving the car | **Need 1 set** *(I bought `FS-iA10B` · $119.89)* | [**eBay&nbsp;↗**](https://www.ebay.com.au/sch/i.html?_nkw=flysky+fs-i6x+receiver) |
| <img src="images/arduino-nano.jpg" width="64" alt="Arduino Nano"> | **Arduino Nano** *(soldered pins)* | The brain | **Need 1** *(I bought pack of 5 · $34.95, ~$7 ea)* | [**eBay&nbsp;↗**](https://www.ebay.com.au/sch/i.html?_nkw=arduino+nano+v3) |
| <img src="images/bts7960.jpg" width="64" alt="BTS7960 motor controller"> | **BTS7960 motor controller** *(IBT_2)* | 1 rear motor, 1 steering | **Need 2** *(I bought pack of 5 · $43.42, ~$8.70 ea)* | [**eBay&nbsp;↗**](https://www.ebay.com.au/sch/i.html?_nkw=bts7960+motor+driver) |
| <img src="images/ubec.jpg" width="64" alt="5V 3A UBEC"> | **5V UBEC** *(Hobbywing 3A)* | Powers Nano & receiver safely | **Need 1** *($9.50)* | [**eBay&nbsp;↗**](https://www.ebay.com.au/sch/i.html?_nkw=hobbywing+3a+ubec) |
| <img src="images/screw-terminal.jpg" width="64" alt="Nano screw-terminal board"> | **Nano screw-terminal board** *(optional)* | Pop Nano out easily | **Need 1** *(optional · $9.21)* | [**eBay&nbsp;↗**](https://www.ebay.com.au/sch/i.html?_nkw=nano+screw+terminal+adapter) |

### 🔋 Power

| Photo | Part | What it's for | My order | Buy |
| :---: | :--- | :--- | :---: | :---: |
| <img src="images/battery-adapter.jpg" width="64" alt="18V tool battery and adapter"> | **18V tool battery + adapter** | 3D printed for my Ozito 4Ah — great range, lasts ages | Already had | [**Printables&nbsp;↗**](https://www.printables.com/search/models?q=ozito%20battery%20adapter)<br>[**eBay&nbsp;↗**](https://www.ebay.com.au/sch/i.html?_nkw=18v+battery+adapter+power+wheels) |
| <img src="images/blade-fuses.jpg" width="64" alt="Inline blade fuse holder and fuses"> | **Fuse holder + 10–12A blade fuse** | Blows before the wire can melt *(budget trick: skip the holder and plug a blade fuse into 2 female spade connectors with heat shrink + tape)* | 1 | [**eBay&nbsp;↗**](https://www.ebay.com.au/sch/i.html?_nkw=inline+blade+fuse+holder) |
| <img src="images/toggle-switch.jpg" width="64" alt="20A toggle switch"> | **Main switch** *(20A toggle)* | Cuts all battery power | 1 | [**eBay&nbsp;↗**](https://www.ebay.com.au/sch/i.html?_nkw=20a+toggle+switch) |

### 🔌 Wires

| Photo | Part | What it's for | My order | Buy |
| :---: | :--- | :--- | :---: | :---: |
| <img src="images/twin-core-wire.jpg" width="64" alt="Shielded twin-core wire"> | **Shielded twin-core wire**, 15A (16 AWG), 5 m+ | Battery & motors (shielding blocks radio noise) | 5 m+ | [**eBay&nbsp;↗**](https://www.ebay.com.au/sch/i.html?_nkw=shielded+twin+core+automotive+wire) |
| <img src="images/jumper-wires.jpg" width="64" alt="Female jumper wires"> | **Jumper wires** — get **all 3 kinds** (`F–F`, `M–F`, `M–M`) in 10, 20 & 30 cm | **Solder-free option** on Nano & driver pins *(fully solder-free with the screw-terminal board)* — also makes **bench testing** way nicer; use hook-up wire rolls below for longer runs | 120 × M–F, 20 cm · $9.85 | [**eBay&nbsp;↗**](https://www.ebay.com.au/sch/i.html?_nkw=dupont+jumper+wires+kit+male+female) |
| <img src="images/hookup-wire-rolls.jpg" width="64" alt="8-colour light-duty hook-up wire rolls"> | **Light-duty hook-up wire rolls** *(optional swap for jumpers)* | Cut your own lengths for longer **signal** runs (rated **~1A max** — signal/5V only, never battery or motor power). Heaps left over for future projects | Optional *(25 m rolls · ~$30)* | [**Jaycar&nbsp;↗**](https://www.jaycar.com.au/light-duty-hook-up-wire-pack-8-colours/p/WH3009) |
| <img src="images/usb-cable.jpg" width="64" alt="USB cable for Arduino Nano"> | **USB cable for the Nano** | Loading the code (Mini-B or USB-C — check your Nano) | Already had | — |

### 🛠️ Tools & Tidy-up

| Photo | Part | What it's for | My order | Buy |
| :---: | :--- | :--- | :---: | :---: |
| <img src="images/multimeter.jpg" width="64" alt="Digital multimeter"> | **Cheap multimeter** *(optional)* | Handy for double-checking `+` and `−` before power-on | Didn't use one | [**eBay&nbsp;↗**](https://www.ebay.com.au/sch/i.html?_nkw=digital+multimeter) |
| <img src="images/crimper.jpg" width="64" alt="Wire crimper and crimp connectors"> | **Crimper + crimp connectors** | Joining thick wires with no soldering (spade, butt & ring connectors) | Already had | [**eBay&nbsp;↗**](https://www.ebay.com.au/sch/i.html?_nkw=crimp+connector+kit+crimper) |
| 🧰 | **Basic hand tools** *(screwdriver, drill, wire cutters, pliers)* | Tightening terminals, cutting/stripping wire, and drilling mounting holes | Already had | Hardware shop |
| <img src="images/heat-shrink.jpg" width="64" alt="Heat shrink tubing"> | **Cable sleeve** (12 & 25 mm), **heat shrink**, zip ties | Making it look neat | Rolls | [**eBay&nbsp;↗**](https://www.ebay.com.au/sch/i.html?_nkw=braided+cable+sleeve)<br>[**Heat&nbsp;Shrink&nbsp;↗**](https://www.ebay.com.au/sch/i.html?_nkw=heat+shrink+kit) |
| <img src="images/mounting-board.jpg" width="64" alt="Acrylic mounting board with standoffs and zip ties"> | **Mounting board or box** *(ABS sheet, ABS project box, plexiglass, MDF — even a cardboard box to start)* | Holds or houses the controller | 1 sheet | Hardware shop |

### Cost breakdown, cheaper swaps & future projects

**Why the parts pay off on future builds:**
- **One radio, many projects (~$120 once):** The FlySky transmitter works across all your future builds (FPV drones, boats, an RC lawn mower, or off-road mobility builds) — just add a **~$20 receiver** for each new project.
- **Spares included:** Buying 5-packs of Nanos (~$7 ea) and BTS7960 drivers (~$8.70 ea) left **4 spare Nanos and 3 spare drivers** ready for the next build.
- **One-time tools:** The crimper, hand tools, 5 m+ wire roll (and a multimeter if you grab one) carry over to every DIY electronics project.
- **Build #2 and beyond (~$70, or ~$45 using spares):** Once you own the radio and tools, a fresh build only needs a ~$20 receiver, Nano (~$7), 2 drivers (~$17), UBEC (~$10), and fuse/switch/wire (~$15) — and even less if you use your leftover spare Nano and drivers.

**How to build it cheaper (easy swaps):**
- **Radio:** Pick the cheaper **FS-iA6B** bundle, or a basic **~$50 pistol-grip RC car radio** — much cheaper if you only want to drive cars, just fewer switches/channels so less useful for other projects like FPV drones.
- **Single parts:** Buy 1 Nano + 2 drivers instead of 5-packs, and skip the optional screw-terminal board.
- **Fuse holder:** Skip the inline holder and plug a blade fuse straight into **2 female spade connectors** (crimp or solder, cover with heat shrink, and tape the wires together so nothing comes loose or touches metal).
- **Signal wires:** Grab a pack of **light-duty hook-up wire rolls** (like [Jaycar WH3009](https://www.jaycar.com.au/light-duty-hook-up-wire-pack-8-colours/p/WH3009) — 25 m rolls for ~$30, rated ~1A max, with heaps left for future projects) for longer permanent runs, and keep a few **jumper wires** handy because they make bench testing much nicer.
- **Car & battery:** Use a second-hand or free ride-on car and whatever 12V–18V tool battery you already own.
- **Mount:** Use scrap MDF, an ABS box, or a sturdy cardboard box instead of buying plexiglass.

> 🛒 Links are plain eBay searches, no kickbacks *(order totals from November 2026)*. In Australia, **Jaycar** and **Supercheap Auto** are often better for wire and fuses, and you get them the same day.

> [!TIP]
> **Buy wire bigger than you need.** My 15A wire only just fits the motor controller screws, and it never gets hot.
>
> **Except the fuse:** always rate the fuse *lower* than the wire (e.g. 10–12A fuse on 15A wire), so the fuse blows first.

<sub>Jumper wires and heat shrink photos via Wikimedia Commons:
<a href="https://commons.wikimedia.org/wiki/File:F-F_jumper_wires.jpg">jumper wires</a> by Limor from New York City (CC BY 2.0);
<a href="https://commons.wikimedia.org/wiki/File:Heat-shrink_tubing.jpg">heat shrink</a> by oomlout (CC BY-SA 2.0). Other part images are reference illustrations.</sub>

---

## 2. Load the code

1. Click the green **Code** button at the top of this page, click **Download ZIP**, and unzip it.
2. Install the free [Arduino IDE](https://www.arduino.cc/en/software).
3. Open `RideOnRC.ino` (click **OK** if it asks to put it in a folder).
4. Plug the Nano into your computer with USB (nothing else attached yet).
5. Under **Tools**:
   - **Board:** `Arduino Nano`
   - **Processor:** `ATmega328P`
   - **Port:** pick the new `COM` port that appeared when you plugged the Nano in.
6. Click the **→** (Upload) button and wait for **Done uploading**.

> [!NOTE]
> - **"Not in sync" error?** Change **Tools → Processor** to **ATmega328P (Old Bootloader)** and try again.
> - **No COM port appears?** Most Nano clones need the free **CH340** USB driver from WCH.

> [!TIP]
> **Want to tweak the code or make your own version?** You can upload `RideOnRC.ino` as-is, or open `RideOnRC.ino` and [`AGENTS.md`](AGENTS.md) with an AI helper to customise speeds, pins, motors, or radio channels — see [Want more? Ask an AI](#want-more-ask-an-ai) for examples.

---

## 3. Set up the radio

![FlySky FS-i6X controller and menu guide](controls.svg)

First, **power the receiver** so it can save settings: plug its `CH1` port into the Nano (`S → D2`, `+ → 5V`, `− → GND`) and plug the Nano into USB, just like in [step 4](#4-quick-bench-test). Turn the transmitter on and check the receiver's red LED goes solid (if it blinks fast, pair them using the bind plug that came in the box).

On the **FlySky FS-i6X**, hold **OK** to open the menu:

1. **System → Aux. switches:** turn on **SwA** and **SwC**, and set **Ch** to **8** *(so `VrA` and `VrB` work on CH7–CH8 — optional)*.
2. **Functions setup → Aux. channels:**
   - **Channel 5** = `SwA` *(arm / kill)*
   - **Channel 6** = `SwC` *(speed)*
   - **Channel 7** = `VrA` *(accel / soft-start — optional)*
   - **Channel 8** = `VrB` *(brake / coast — optional)*
   - Hold **CANCEL** to save.
3. **System → RX setup → Output mode → PPM.** Unplug the USB cable for 2 seconds and plug it back in so the receiver restarts.
4. **Failsafe:** put **SwA up** and **sticks centred**, then go to **System → RX setup → Failsafe** and set **Channel 5** and **Channel 2** to **On**.

> [!NOTE]
> **Your radio's menu might look a bit different** — these are where the settings sit on the FlySky FS-i6X. Check both **System** and **Functions setup** on your controller; if you can't find a setting, ask an AI (or share a photo of your screen) to walk you through finding it.

> [!TIP]
> **Using `CH7–CH8` (or adding extra switches for lights / a 3rd motor):**
> `RideOnRC.ino` already listens for **`CH7 = VrA`** (soft-start / accel) and **`CH8 = VrB`** (brake / coast). To enable them, make sure **`Ch`** is set to **`8`** *(or `10` — PPM sends up to **8 channels** `CH1–CH8` on the FS-i6X)* under **System → Aux. switches**, then assign `Channel 7` and `Channel 8` under **Functions setup → Aux. channels** and **hold CANCEL** to save. You can also turn on `SwB`/`SwD` and swap them onto `CH7–CH8` (or ask an AI to wire them to lights or a 3rd motor).

> [!WARNING]
> **Don't skip the failsafe**, or the car will keep going if the transmitter turns off or loses signal. For example, if you're driving in the yard at 100% and the signal drops, it could keep going straight into a tree, a fence, or out onto the road — bad for the car and dangerous for anything in its path.

### Controls at a glance

| Control | What it does |
| :--- | :--- |
| **Right stick** (up / down) | Throttle — past 80% snaps to 100%; let go and it slows/stops |
| **Left stick** (left / right) | Steering — past 80% snaps to 100%; auto cools down after 2.5 s full lock |
| **SwA** (top-left toggle) | **Arm / kill:** flip **up, then down** (with throttle centred) to arm. Flip **up** anytime to stop everything |
| **SwC** (3-way switch) | **Top speed:** Up = 70% (~12.6V), Middle = 83% (~15V), Down = 100% (~18V) |
| **VrA** (left top knob) | **Accel / soft-start (`CH7`):** Left = 2.5 s soft start ↔ Right = 0 s instant power & reverse |
| **VrB** (right top knob) | **Brake / coast (`CH8`):** Left = 4 s slow roll-out · Mid = 2 s · Right = 0 s instant brake |

---

## 4. Quick bench test

No battery, no motors — just USB.

1. Make sure the receiver's `CH1` is wired to the Nano: **`S` → `D2`**, **`+` → `5V`**, **`−` → `GND`** (those are the 3 wires at the top-left of the picture below — leave the motor controllers off for now).
2. In Arduino IDE, open **Tools → Serial Monitor** and set the speed (bottom-right) to **115200 baud**. You should see lines starting with `RX ok`.
3. Move the sticks and watch the numbers change. Flick **SwA up then down** to arm — it changes to `ARMED`, and pushing the right stick moves the `A` number.
4. Turn the transmitter **off**. Within a fraction of a second it should drop back to `off` with `A 0 B 0`.

> [!TIP]
> **Numbers look like gibberish?** Don't worry — when I tested mine, I had an AI read the Serial Monitor lines with me to make sure everything worked. You can copy-paste a few lines into an AI chat (with [`AGENTS.md`](AGENTS.md)) and ask *"does this look right?"*, or just watch the Nano's LED below.

![Jumper wires](wiring-1-signal.svg)

### What the Nano's LED means

| LED | Meaning |
| :--- | :--- |
| **Fast blink** | No radio signal (`NO RX`) |
| **Slow blink** | Radio OK, disarmed (safe) |
| **Solid on** | **ARMED** — sticks are live |

---

## 5. Strip the car

- **Take photos before you cut** the car's old wiring so you always know what went where.
- Pull out the car's old circuit board, fuses, and radio. You only keep the **rear motor wires** and the **steering motor wires**.
- To find which wires go to which motor, briefly touch pairs to a **9V battery** until the wheels spin or steer (mine were blue and brown for steering).
- Put a **tape label** (`REAR` and `STEER`) on each pair as you find them. Leave any lights, sounds, or pedal wires disconnected.
- Run the motor cables to where your new board will sit (mine sits under the seat), and **leave a little slack** at the ends so you can redo a joint later without running a new wire.

---

## 6. Wire it up

Make sure the **battery is disconnected and the main switch is OFF** while wiring — even for a quick change. Stick to **red = `+` and black = `−` everywhere**, so you never have to guess.

### A. Thin signal wires (Nano, receiver and motor controller headers)

![Jumper wires](wiring-1-signal.svg)

| From | To |
| :--- | :--- |
| Receiver `CH1` (`S` / `+` / `−`) | Nano `D2` / `5V` / `GND` |
| Driver A (rear motor) `RPWM` / `LPWM` / `R_EN + L_EN` | Nano `D9` / `D10` / `D7` |
| Driver B (steering) `RPWM` / `LPWM` / `R_EN + L_EN` | Nano `D3` / `D11` / `D8` |
| Both drivers `VCC` / `GND` | Nano `5V` / `GND` |

**How to wire the shared pins cleanly (if you aren't using a screw-terminal board):** *(solder or use small crimp/splitter connectors)*
- **3 `5V` wires → 1 plug (`5V`):** twist receiver `+`, Driver A `VCC`, and Driver B `VCC` *(red in the picture)* together and solder to **one** female jumper.
- **3 `GND` wires → 1 plug (`GND`):** twist receiver `−`, Driver A `GND`, and Driver B `GND` *(black in the picture)* together and solder to **one** female jumper.
- **Both `EN` wires per driver → 1 plug (`D7` / `D8`):** twist `R_EN` and `L_EN` *(brown in the picture)* together on each driver and solder to **one** female jumper.
- **Slide heat shrink onto the wire *before* you solder**, not after!

### B. Thick power wires (battery, fuse, switch, motors)

> [!CAUTION]
> **Read before wiring power:**
> - **The BTS7960 has no reverse-polarity protection** — it dies instantly if `B+` and `B−` are wired backwards.
> - **Set the UBEC jumper to `5V`**, and **never connect the battery to the Nano's `VIN` pin**.
> - **Check UBEC plug direction:** match the `+` and `−` marks on the receiver (**black or brown wire goes to `−`**) — backwards can kill the receiver.

![Power wires](wiring-2-power.svg)

| From | To |
| :--- | :--- |
| UBEC output plug | Any spare receiver port (e.g. `B/VCC`) |
| Battery `+` → **10–12A fuse** → **main switch** | Both drivers' `B+` and UBEC `+` |
| Battery `−` | Both drivers' `B−` and UBEC `−` |
| Driver A & B `M+` / `M−` | Rear motor / steering motor |

> Want it all on one page? Open [the full wiring diagram](wiring.svg).

**Safe crimping & plug habits:**
- **Female (covered) connectors on the power side, male on the load side.** Anything with live power coming out of it (battery, fuse, switch) gets the covered female plug so a loose live wire can't touch metal and short out.
- **Tug-test every crimp.** If a wire pulls out by hand, it will shake out while driving.

---

## 7. Mount it

Mount or house the controller on a **30 × 22 cm** board or inside a box — an **ABS sheet, ABS project box, plexiglass, MDF, or even a sturdy cardboard box** while testing (just leave room around the motor controller heatsinks for airflow):

![Board layout](wiring-3-board.svg)

- **Front:** receiver and UBEC
- **Middle:** Nano (leave room for the USB plug)
- **Back:** both motor controllers

Use M3 standoffs or hot glue to mount the boards, and zip-tie the wire bundles:
- **Keep thin jumper wires away from thick motor wires.** Run the thick power wires underneath the board; if signal and motor wires have to cross, cross them at a **right angle**.
- **Put a dab of hot glue** on the jumper plugs once everything is tested so they can't vibrate off the Nano's pins.

---

## 8. Safety check and first drive

Before the battery goes on, **every time**:

- [ ] The fuse is fitted, and the main switch is off and within reach.
- [ ] **Double-check `+` and `−`** at each motor controller (`B+` and `B−`) — backwards kills the BTS7960 instantly.
- [ ] The UBEC output reads about **5V** (if checking with a meter).
- [ ] The **wheels are off the ground**, and **SwA is up** (disarmed).

Then test in order:
1. Turn the **transmitter on first**, then flip the car's **main switch on**.
2. Set **SwC up (70% speed)**, then flip **SwA up and down** to arm.
3. Gently test steering and throttle with the wheels still in the air.

> [!WARNING]
> **Turn the main battery switch OFF** before plugging the Nano into your computer to edit the code.

**Something moving backwards?**
- **Stick backwards:** flip `INVERT_THROTTLE` or `INVERT_STEER` to `true` at the top of `RideOnRC.ino`.
- **Motor turns the wrong way:** swap that motor's `M+` and `M−` wires, or flip `INVERT_MOTOR_A` / `INVERT_MOTOR_B`.

Once steering, throttle and the kill switch all behave properly, put the wheels on the ground and enjoy!

---

## Quick troubleshooting

| What's happening | Likely fix |
| :--- | :--- |
| LED blinking fast (`NO RX` in Serial Monitor) | Receiver `S` wire isn't on `D2`, or the receiver isn't set to **PPM** mode (redo step 3 & power-cycle receiver) |
| LED blinking slowly, motors won't move | Car isn't armed — centre the right stick and flip **SwA up, then down** |
| `SwA` or `SwC` don't work (a knob moves CH5/CH6 instead) | Turn on **SwA** and **SwC** under **System → Aux. switches** on the transmitter |
| Car keeps running if you turn the transmitter off | Set **Failsafe** On for CH5 and CH2 (step 3) |
| Steering motor gets hot or buzzes at full turn | Lower `STEER_POWER` (default `83`) at the top of `RideOnRC.ino` |
| Rear motor or gearbox getting hot | Lower `MOTOR_MAX_VOLTS` (try `12.0` to `14.0` for stock 12V motors) |

---

## Future plans

- **Turning mode (electronic diff — not built yet):** Stock ride-on cars basically act like a locked diff when turning. The plan is to add a configurable `%` setting that slows the inside rear wheel on tight corners (outer wheel pushes while the inside wheel slows) so the car turns sharper without dragging or sliding — needs a steering sensor and 2 rear motor controllers.
- **GPS movement & programmable zones (RC / auto lawn mower):** Add GPS navigation and programmable allowed zones (geofencing) so a build can drive around a yard automatically — planned for a fun lawn mower project, just because it sounds like a blast to build. *(Will likely step up from the Nano to a bigger board for GPS/geofencing, with hardware kill switches and blade/motion cutoffs.)*
- **Off-road wheelchair / mobility builds (separate how-to guides coming):** Planning to build heavy-duty, intentionally overbuilt off-road wheelchair platforms — starting with a build for an older family member who doesn't think they can get off-road or do the outdoor things they used to due to age. I'll post a full step-by-step how-to for each build so they're useful for people with mobility needs or disabilities too. *(These will be purpose-built heavy-duty adult frames with failsafes, thumb-reach kill switches, and battery-cut emergency stops — not converted kids' toys, and not certified medical devices.)*

---

## Want more? Ask an AI

This project includes an [`AGENTS.md`](AGENTS.md) file written specifically for AI coding helpers. It covers:
- every pin, the free pins and wire counts for each joint;
- the safety rules;
- wiring upgrades and troubleshooting.

Open this folder in an AI coding tool (Claude Code, Copilot, Cursor, Antigravity, etc. — they read `AGENTS.md` automatically), or paste `AGENTS.md` and `RideOnRC.ino` into an AI chat and ask things like:

- *"I want two rear motors. What do I add?"*
- *"How do I switch to tank steering?"* *(`MODE_TANK` is already in the code, but it's only worth it with one motor per side and swivel caster front wheels, like a wheelchair — not on a normal steered ride-on car. The tight-corner one-pushes / inside-slows `%` trick for steered cars isn't added yet — that's turning mode in [Future plans](#future-plans) above.)*
- *"I want bigger motors, like 2 × 200W 12V in tank mode. What controller, wire and fuse do I need?"*
- *"I have a cheaper radio with 4 channels."*
- *"Add turning mode."* *(Not built yet — see [Future plans](#future-plans) above.)*

> Always test new code with the wheels off the ground first.

---

## Licence

MIT — use it however you like, just keep the credit.
