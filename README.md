<p align="center">
  <img src="docs/media/hero.png" alt="CANertia: Torus faces showing Launch Control, Active Aero and Rear Wheel Steering." width="100%">
</p>

<p align="center">
  <img alt="Platform" src="https://img.shields.io/badge/platform-ESP32--S3-1B2028?style=flat-square&labelColor=14171C">
  <img alt="Display" src="https://img.shields.io/badge/display-466%C3%97466%20AMOLED-1B2028?style=flat-square&labelColor=14171C">
  <img alt="Frame rate" src="https://img.shields.io/badge/UI-~60%20fps-0038FF?style=flat-square&labelColor=14171C">
  <img alt="CAN" src="https://img.shields.io/badge/CAN-500%20kbit%2Fs-1B2028?style=flat-square&labelColor=14171C">
  <img alt="Studio" src="https://img.shields.io/badge/Studio-Python%20%2B%20Qt-1B2028?style=flat-square&labelColor=14171C">
</p>

# CANertia

Torus is a tactile dial for car controls and my bachelor's project at VŠB-TUO. In newer cars, even everyday controls
can be buried in touchscreen menus. Looking for a setting takes your eyes off the road. I want drivers to be able to
choose the functions they use most and adjust them by feel. The Performance prototype explores that idea with three
functions I can test on my bench.

I call the firmware **CANertia**. It reads the car's state over CAN and uses it to decide which options are available.
It can also run on its own. I test it with **CANertia Studio**, a Windows app I wrote to simulate the car. So far,
I've tested the system on the bench with the simulator.

[Explore the mechanism and inspect the parts in 3D](https://ojmsystems.com/).

| | What it is |
|---|---|
| **Torus** | The physical dial. Its Waveshare 1.32-inch AMOLED display with ESP32-S3 stays fixed while the knob turns around it. |
| **CANertia** | The firmware and UI running on the Torus. |
| **CANertia Studio** | A Windows app (Python + Qt). It sends the car state, mirrors and controls the Torus through a USB-CAN adapter, and runs a guided demo for presentations. |

The knob drives a pinion that turns the shaft of a Bourns PEC11H-4120F-S0020 rotary encoder. The clicks you feel
through the gears come from the encoder. The knob also presses down by 0.5 mm to click.

---

## The startup

<p align="center">
  <img src="docs/media/torus_startup.gif" alt="The Torus startup: two lines collide in the centre, two lasers trace the OJM Systems logo, the logo fills with powered by CANertia under it, the lasers erase it and draw the car." width="360">
</p>
<p align="center">
  <img src="docs/media/torus_startup_strip.png" alt="Startup in five moments: collision, lasers, logo, erase, car." width="100%">
</p>

1. Two balls run in from the left and the right and collide in the centre.
2. Two lasers leave the collision: one traces OJM, the other SYSTEMS.
3. The logo fills white and a small "powered by CANertia" appears under it.
4. The lasers run the outlines again, take them away and meet on the roof of the car.
5. They draw the car, and the wing rises to the selected Aero mode.

It takes 7 s, and its last frame is exactly the first frame of the UI, so there is no jump. Every single-Torus image
in this README is a real frame from the firmware renderer; I didn't mock anything up.

## Three Torus dials in one box

<p align="center">
  <img src="docs/media/torus_box_startup.webp" alt="Design preview of the startup across three Torus dials: the lines come in through the side dials and collide on the middle one." width="100%">
</p>
<p align="center">
  <img src="docs/media/torus_box.png" alt="Design preview of the box: Energy (Regen), Drive (Drive Mode) and Performance (Active Aero) side by side." width="100%">
</p>

The final console has three Torus dials side by side: **Energy** on the left, **Drive** in the middle and
**Performance** on the right. I designed the startup for the whole box, so the lines come in through the side dials
and collide on the middle one. These two images are design previews: so far only the Performance Torus exists, and
it plays the middle part on its own. Roles, the real spacing of the displays and syncing the three dials over CAN are
planned in [docs/BOCNI_DISPLEJE_CZ.md](docs/BOCNI_DISPLEJE_CZ.md) (Czech).

## The Performance Torus

<p align="center">
  <img src="docs/media/torus_pages.png" alt="The three pages: Active Aero (side view with the wing), Rear Wheel Steering (top view, rear wheels), Torque Vectoring (torque per wheel)." width="100%">
</p>

| Function | Options |
|---|---|
| **Active Aero** | Auto · Low Drag · Downforce · Air Brake |
| **Rear Wheel Steering** | Off · Auto · Stable · Agile |
| **Torque Vectoring** | Off · Auto · Sport · Drift |

You only need three gestures: **turn, click and long press**.

- Turning in the menu changes the page. A click opens the selector, turning picks a mode, and a second click closes it.
- The mode is sent after 250 ms of rest, so spinning fast through the options doesn't send everything in between.

<table>
  <tr>
    <td align="center" width="33%"><img src="docs/media/torus_aero.gif" alt="Choosing an Aero mode: the view zooms to the wing." width="100%"><br><sub>Aero: zooms in on the wing</sub></td>
    <td align="center" width="33%"><img src="docs/media/torus_rws.gif" alt="Choosing an RWS mode: the rear wheels steer." width="100%"><br><sub>RWS: the rear wheels follow the mode</sub></td>
    <td align="center" width="33%"><img src="docs/media/torus_torque.gif" alt="Choosing a Torque Vectoring mode: the torque pours into each wheel." width="100%"><br><sub>TV: torque pours into each wheel</sub></td>
  </tr>
</table>

## What makes it "smart"

<p align="center">
  <img src="docs/media/torus_smart.png" alt="Launch Control while standing, Boost while driving, Off locked above 120 km/h, Drift only in Track." width="100%">
</p>

- **Auto modes follow the car.**
  - Aero: Low Drag when slow, Downforce from 80 km/h, and Air Brake under hard braking.
  - RWS: Agile below 60 km/h, Stable above.
- **One gesture, two meanings.**
  - Hold the knob while standing and you get **Launch Control**. The start lights go out as the car pulls away.
  - Hold it while driving and you get **Boost** for 10 s, with a countdown ring.
- **Safety locks.**
  - RWS Off and TV Off can't be chosen above 120 km/h, and Drift only works in Drive Mode Track.
  - When you hit a locked option, the Torus tells you why.
  - If something asks for a locked value over CAN, it gets refused.
- **Fail-safe on signal loss.**
  - If the car data (`0x100`) stops for 500 ms, or its alive counter freezes, the Torus goes to *Signal Lost*.
  - It keeps the modes that are selected and refuses every other mode, from the knob and over CAN. Launch Control
    and Boost aren't offered, and the Auto modes keep their last choice. The display says "No car data".
  - It never assumes the car is standing. It gets out of Signal Lost after three fresh frames in a row.
  - If no car data has arrived since power-up, the Torus works on its own, so it still runs on my desk without the
    simulator.

<table>
  <tr>
    <td align="center" width="33%"><img src="docs/media/torus_action.gif" alt="Launch Control and Boost on the Torus." width="100%"><br><sub>Launch Control and Boost</sub></td>
    <td align="center" width="33%"><img src="docs/media/torus_locks.gif" alt="Bouncing on locked options shows the reason." width="100%"><br><sub>Locked options explain themselves</sub></td>
    <td align="center" width="33%"><img src="docs/media/torus_signal_lost.gif" alt="The car data is lost at speed: the Torus keeps Auto, shows No car data and stops the knob at the selected mode." width="100%"><br><sub>Signal Lost: modes held, changes refused</sub></td>
  </tr>
</table>

## CANertia Studio

<p align="center">
  <img src="docs/media/studio_overview.png" alt="CANertia Studio: the car on the left, the Energy, Drive and Performance Torus cards, the scenario bar below." width="100%">
</p>

I don't have a real car on my desk, so Studio plays one. You set the speed and whether the car is parked, driving or
charging, and Studio sends that to the Torus 20 times a second. "What the Torus sees" uses the same rules as the
firmware.

- **Live mirror.** The Performance card mirrors the real Torus live, and you can change modes from the PC too.
  - Studio won't send locked options, and it shows when the Torus refuses something.
  - Until I build the Drive Torus, Studio plays that one as well.
- **Scenario.** A 13-step scenario walks through everything with captions, which is handy for presentations.
- **CAN log.** You can open a readable log of the CAN traffic.
- **Same startup.** Studio starts with the same animation as the Torus.

<table>
  <tr>
    <td align="center" width="50%"><img src="docs/media/studio_driving_auto.png" alt="Driving at 100 km/h: Auto picks Downforce and Stable." width="100%"><br><sub>100 km/h: Auto picks Downforce and Stable</sub></td>
    <td align="center" width="50%"><img src="docs/media/studio_locked_off_above_120.png" alt="At 140 km/h Off is locked and Studio explains why." width="100%"><br><sub>140 km/h: Off is locked</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/media/studio_launch_ready.png" alt="Launch Control armed on the Torus, mirrored in Studio." width="100%"><br><sub>Launch Control, mirrored live</sub></td>
    <td align="center"><img src="docs/media/studio_boost.png" alt="Boost running, the Torus counts down." width="100%"><br><sub>Boost running</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/media/studio_can_log.png" alt="The decoded CAN log." width="100%"><br><sub>CAN log</sub></td>
    <td align="center"><img src="docs/media/studio_scenario.png" alt="The guided scenario with captions." width="100%"><br><sub>Guided scenario</sub></td>
  </tr>
</table>

## How it fits together

```mermaid
flowchart LR
    subgraph Console["Console box"]
        E["Torus · Energy<br/><i>planned</i>"]
        D["Torus · Drive<br/><i>planned</i>"]
        P["Torus · Performance<br/>CANertia"]
    end
    BUS(("CAN bus<br/>500 kbit/s"))
    E --- BUS
    D --- BUS
    P --- BUS
    BUS --- C["CANable<br/>USB-CAN"] --- S["CANertia Studio<br/>plays the car"]
```

| ID | Direction | Content |
|---|---|---|
| `0x100` | car → every Torus | Car state: park / drive / charging, speed (0.1 km/h), brake, alive counter, XOR |
| `0x201` | Performance → car | State: page, RWS, TV, Aero, Launch / Boost / Signal Lost bits, heartbeat 200 ms |
| `0x301` | car → Performance | Command with a sequence number (page, RWS, TV, Aero) |
| `0x211` | Performance → car | ACK: 0 applied, 1 refused |
| `0x202` | Drive → others | Drive Mode: Comfort / Sport / Track / My |

The full byte layouts are in [docs/CAN_PROTOCOL.md](docs/CAN_PROTOCOL.md). My working notes are in Czech.

Every frame carries a 4-bit alive counter and an XOR checksum, and the Torus ignores a car frame whose counter
didn't move. That's enough for the bench. For testing in a car, I plan proper end-to-end protection with a CRC
instead of the XOR.

## Things I learned making it smooth

The hardest parts so far have been getting the animations right and designing a mechanism that moves smoothly and
clicks reliably even when I press it off-centre. The UI now runs at about 60 fps on the board, and every frame lands
on the display's refresh signal. A few things helped:

- **Repaint only what changed.** Only the parts of the screen that changed are repainted, split between both CPU
  cores.
- **Overlap painting and sending.** The transfer to the display (DMA, ESP32-S3 segmented SPI transactions) runs while
  the cores are still painting the next parts.
- **Respect the display controller.** The CO5300 only accepts update windows with even coordinates, and they have to
  be widened before drawing, not after. This bug cost me a while.
- **Test every frame.** Tests compile the real firmware on the PC and check that every frame sent to the display is
  identical to a clean full render.

## Running it

**Firmware.** Arduino core esp32 3.3.10, with the `GFX Library for Arduino` and `ESP32Encoder` libraries:

```bash
arduino-cli compile --fqbn "esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=8M,PartitionScheme=huge_app,PSRAM=opi" OJM_DDE_Dynamics
arduino-cli upload -p COM4 --fqbn "esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=8M,PartitionScheme=huge_app,PSRAM=opi" OJM_DDE_Dynamics
```

**CANertia Studio** (Python 3.10+):

```bash
pip install -r Vehicle_ECU_Simulator/requirements.txt
python Vehicle_ECU_Simulator/main.py --demo         # a simulated Torus, no hardware needed
python Vehicle_ECU_Simulator/main.py --port COM8    # with a CANable, then press Connect
```

On Windows, `Vehicle_ECU_Simulator/INSTALL.bat`, `START.bat` and `DEMO.bat` do the same thing.

**Clash Display.** Studio uses Clash Display for headings. Its licence doesn't allow me to share the font files, so
they aren't in this repo. Download it from [Fontshare](https://www.fontshare.com/fonts/clash-display) and put
`ClashDisplay-Regular.otf`, `-Medium.otf` and `-Semibold.otf` into `assets/fonts/`. Without it, headings use Sora.

**Tests:**

```bash
python -m unittest discover -s tests -v                 # protocol, CAN engine, Studio GUI
python tools/test_renderer.py --node <path-to-node>     # the real firmware, frame by frame (needs ziglang)
```

The host tests need `pip install -r tools/requirements.txt`.

## What's in the repo

| Path | Contents |
|---|---|
| [`OJM_DDE_Dynamics/`](OJM_DDE_Dynamics) | Torus firmware (CANertia) |
| [`Vehicle_ECU_Simulator/`](Vehicle_ECU_Simulator) | CANertia Studio |
| [`tests/`](tests), [`tools/`](tools) | Tests and asset generators |
| [`assets/`](assets) | Logo outlines, car drawings, fonts |
| [`docs/`](docs) | Wiring, CAN protocol, startup timeline, changelog and my notes (mostly Czech) |
| [`legacy/`](legacy) | My first prototype (a climate-control dial) and older snapshots |

## Where it is now

| | |
|---|---|
| **Performance Torus** | Works on the real board (CANertia V0.1). The new startup and the fail-safe pass the frame-by-frame tests; I haven't flashed them yet. |
| **CANertia Studio** | V0.1, tested with the board over a CANable. |
| **Energy and Drive Torus** | *Planned.* Same firmware core, different role at build time. |
| **Studio** | *Next:* proper throttle and brake physics. |

What I want to do next, in this order:

- [ ] Flash the fail-safe and test a real signal loss with the CANable.
- [ ] Build the console with three Torus dials and wire them to one CAN bus.
- [ ] Test the printed mechanism under heat and long use (creep and wear), and plan how it would be made for real.
- [ ] Later: my own PCB instead of the stack of ready-made modules.

My very first prototype was a climate-control dial; it lives in [`legacy/`](legacy/README.md). Here's a
[video of it](https://www.youtube.com/watch?v=JF2uquMCpn4&t=3s). Wiring and pins are in
[docs/WIRING.md](docs/WIRING.md).

## Thanks

Torus is proudly sponsored by [Waveshare](https://www.waveshare.com/), who provided the 1.32-inch AMOLED display board.

Thanks to the other people who helped me build and test Torus:

- [Miniware](https://theminiware.com/) for the TS101 Go Kit.
- [Fanttik](https://fanttik.com/) for the E1 Max screwdriver.
- [iFixit](https://www.ifixit.com/) for the FixMat and Manta Driver Kit.
- [KORAD](https://www.koradtechnology.com/) for supporting the project with a KA3005PS bench power supply.
- [ZOYI](https://zotektools.com/), [Bakon](https://www.bakon.cc/) and [FumeClear](https://www.fumeclear.com/) for their support.

None of them had any say in the design, the code or the results.

## License

I haven't chosen a license yet. Until I add one, the project stays under default copyright while I confirm the
publication terms with my supervisor.

The bundled fonts are under the SIL Open Font License 1.1: Michroma, Sora and DINish (see [`licenses/`](licenses)).
Clash Display isn't included.

<p align="center"><sub>Ondřej Josef Macek · OJM Systems · <a href="https://ojmsystems.com">ojmsystems.com</a></sub></p>
