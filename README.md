# Motor Button

A battery remote with a START and a STOP button for a motor, by LoRa radio. Its lights show what the motor really does, reported by the unit at the motor, and not just that a button was pressed. You can print and build it yourself.

| The front | In its cradle, cut open |
|---|---|
| ![The front: green, yellow and red lights for RUNS, OFF and CHECK, a green START button and a larger red STOP button](docs/images/front.png) | ![Cutaway of the remote in its cradle](docs/images/cutaway.png) |

The remote is 107 × 42 × 32 mm and weighs about 120 g.

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes.
>
> **This product works with mains power or safety. Have a qualified person check it before use, and don't rely on it as your only protection.**

> [!CAUTION]
> - **STOP on this remote is not an emergency stop.** Radio can fail and a battery can be empty, and then no button works. The motor needs its own red button and its own isolator within reach, and they have to work without this remote.
> - **You may not see the motor when you press START.** Only for motors where nobody can reach a moving part: guards closed, and a sign "This motor can start at any time without warning".
> - **Never for** cranes, hoists, lifts, presses, saws, mixers, conveyors, or any machine that people reach into, and never in explosive areas.
> - **OFF does not mean that it is safe to touch.** Before anybody touches the motor or the pump: isolator off, locked, and proved dead.
> - Keep the remote away from children. Whoever holds it can start the motor.

## Who it is for

People who walk to a pump, fan or blower only to press a button, or who climb down from the tank to stop it. It goes in a pocket, or into a cradle on the wall.

It is an extra for a motor that already has one of our motor units, such as the [motor starter add-on](https://github.com/boodskap/motor-starter-addon), with the program of commit `3c4dbb5` (26 December 2026) or later. It also needs the [LoRa Receiver](https://github.com/boodskap/lora-receiver), commit `9d10209` or later. With older programs in either, OFF can shine wrongly. One remote works one motor. A motor can have several remotes.

## What it does

- **Shows the motor's confirmed state.** RUNS or OFF lights up only when the motor unit has said so in the last 3 seconds, and after your last order. Otherwise the lights are dark.
- **Says when something went wrong.** The red CHECK light and long beeps mean: this did not work, or nobody knows. Go to the motor.
- **STOP is quick, START is slow, on purpose.** STOP works at the first touch. START has to be held for two seconds and then let go, so that a pocket, a jammed button or a pinched wire is not taken for a start. STOP always wins over START.
- **Asks, and does not command.** The receiver and the motor unit still decide. The rest time, the selector at the motor, a trip and the most starts in a day all count for the remote too.
- **Drops late starts.** A start that the receiver has not taken within 5 seconds is given up, and a recorded one is refused.
- **Has its own secret key,** made by the remote itself. You can remove a lost remote on the receiver's page.
- **Runs for about a year on a charge.** That is [worked out, not measured](#battery-life). It charges with a USB-C cable.

```mermaid
flowchart LR
  B[Motor button] -- wants a start or stop --> R[LoRa receiver]
  R -- order --> U[Motor unit]
  U -- contactor and current --> R
  R -- what the motor does --> B
  U --> M[Motor starter]
  R -- home Wi-Fi --> S[Boodskap]
```

The receiver can pass the remote's reports on to [Boodskap](https://boodskap.io), an IoT platform.

## Using it

| Do this | What happens |
|---|---|
| **Press STOP** | It asks for a stop at once, and the receiver keeps trying for a minute |
| **Hold START for 2 seconds**, until it beeps and green flickers, **then let go** | It asks for a start. Held for more than 5 seconds, it does nothing |
| **Tap START** | It only asks how the motor is |

| You see | You hear | It means |
|---|---|---|
| Green and yellow in turn | | Asking how the motor is |
| Green RUNS flickers | A short beep | Held long enough. Let go now to start |
| Green RUNS blinks slowly | | A start is under way |
| Yellow OFF blinks slowly | A short beep | A stop is under way |
| **Green RUNS steady**, 5 seconds | Two short beeps after a start | The motor runs |
| **Yellow OFF steady**, 5 seconds | Two short beeps after a stop | The motor is off |
| **Red CHECK steady**, 8 seconds | Long beeps | It did not work, was refused, or nobody knows. If RUNS or OFF shines beside it, that was heard from the motor unit in the last 3 seconds |
| Red CHECK flashes briefly beside a steady light | | Charge the battery soon |
| **All dark** after a press | | The battery is empty or something is broken. **Go to the motor** |

- After STOP, red CHECK comes on after five seconds without proof, while it goes on trying. **Do not wait for it: walk to the motor.**
- A start can take up to about 18 seconds after you have let go. If the remote gives up without an answer, it shows CHECK alone, because the motor may still start. Tap START after half a minute to ask, or look at the motor.
- After a refused start, the receiver's page says why, such as "has to rest" or "selector is not on Remote".
- If you press just while it sends its own report (every hour, and half a minute after each use), it reacts up to two seconds late, and stays dark until then. **That goes for STOP too.**

## How it fits together

![Exploded view of the remote with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model. Small details on the bought boards are simplified, and the wires and the antenna are not drawn.

## Parts and cost

About **₹2,650** for one remote, before delivery. Prices were on Indian shops' pages in December 2026, and those marked "est." are our estimates. The receiver (about ₹3,100) and the motor unit are separate.

| Part | Qty | About ₹ |
|---|---|---|
| Seeed XIAO nRF52840 with Wio-SX1262 radio and antenna, sold as a kit ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1 | 1,519 |
| LiPo cell 103450, 3.7 V 1800 mAh, **with protection board**. The case takes up to 53 mm of length with that board: measure it ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 1 | 339 |
| JST **PH** plug with wires, 2-pin, if the cell has open wires | 1 | 20 (est.) |
| Active buzzer, 3 V, 12 × 9.5 mm, pins 7.6 mm apart, at most 30 mA ([DigiKey India](https://www.digikey.in/en/products/detail/soberton-inc/WST-1203UX/1245301)). Compare its drawing with the board first | 1 | 179 |
| Push switches 12 × 12 × 7.3 mm with a square stem ([Electronic Spices](https://electronicspices.com/product/12x12x7-3mm-tactile-push-button-switch-with-red-round-cap-5pcs-each), pack of 5). Leave off their small caps | 2 | 49 |
| LEDs, 3 mm: green, yellow and red, **each about 2 V**. Bright green or white-green ones need 3 V and stay dim here | 3 | 15 (est.) |
| Small parts of the [parts list](hardware/pcb/fabrication/motor_button_parts_list.csv) | 1 set | 150 (est.) |
| Circuit board, two layers, your share of a small order | 1 | 200 (est.) |
| Pan head screws: 14 of M2.5 × 8 mm, 2 of M2 × 5 mm | | 45 (est.) |
| About 60 g of PETG filament | | 70 (est.) |
| Thin wire, heat-shrink, foam tape, glue | | 60 (est.) |

You also need a soldering iron, a meter, a USB-C cable and a USB charger.

## Printing

> [!TIP]
> Measure the switches before you print. If the stem is not 3.8 mm square, change `stem` in the [source](hardware/source) of both caps, or file the hole.

The STL files in [`hardware/stl`](hardware/stl) are already turned the right way up. [`motor_button_plate.3mf`](hardware/motor_button_plate.3mf) holds all of them together. [The STEP file](hardware/motor_button.step) and [the source of the 3D model](hardware/source) are there for changes.

| File | Print | What it is |
|---|---|---|
| `tub.stl` | 1 | The case, with posts for the circuit board |
| `lid.stl` | 1 | The lid with the words |
| `stop_cap.stl` | 1, **red** | The STOP button. It stands 3 mm proud |
| `start_cap.stl` | 1, **green** | The START button. It lies level with the lid |
| `bridge.stl` | **2** | They hold the switches under the buttons |
| `cradle.stl` | 1 | Stays on the wall or the table |

PETG, 0.4 mm nozzle, 0.2 mm layers, 4 walls. Print the bridges solid and the caps with 0.16 mm layers.

Do not print the buttons in other colors, and do not leave out the words "NOT FOR EMERGENCIES". They are there so that nobody takes this remote for an emergency stop.

## Wiring

Everything small is on the circuit board. Only the two switches, the three LEDs and the battery are joined to it by wires. The diagram is also in [a PDF](docs/wiring_diagram.pdf) for printing.

![Wiring diagram with every part named](docs/images/wiring.png)

This product needs its circuit board, and we give no hand-wired version. The part of it that is meant to turn the lights off if the program hangs is too important for a perfboard.

## Circuit board

The pictures of the board are [at the top of this page](#motor-button).

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/motor_button_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit. Order version 0.2 or later: version 0.1 had almost no room at two corners of the case.

| In [`hardware/pcb`](hardware/pcb) | For |
|---|---|
| `motor_button.kicad_pro`, `.kicad_sch`, `.kicad_pcb` | Changing it in KiCad 9 |
| [`motor_button_gerbers.zip`](hardware/pcb/fabrication/motor_button_gerbers.zip) | The board maker: 46 × 37.2 mm, 2 layers, 1.6 mm thick, lead-free finish |
| [`motor_button_parts_list.csv`](hardware/pcb/fabrication/motor_button_parts_list.csv), [`motor_button_placement.csv`](hardware/pcb/fabrication/motor_button_placement.csv) | Having the small parts fitted. Choose the shop's part numbers yourself, and check each part's direction in the maker's preview |
| [`motor_button_schematic.pdf`](hardware/pcb/fabrication/motor_button_schematic.pdf), [`motor_button_assembly_drawing.pdf`](hardware/pcb/fabrication/motor_button_assembly_drawing.pdf) | Building and reviewing. The drawing has every part's name |
| `motor_button.step` | The board in 3D |

**How the lights work.** The program renews them all the time through pin D7. If it hangs, that pin stops moving, and a small circuit is meant to turn the lights and the buzzer off in less than half a second. So a dead program should not leave RUNS or OFF shining. This is calculated and has not been measured: [`tests/dark_test`](tests/dark_test/dark_test.ino) tries it on your board. **Do that before you trust the lights.**

**Build it in this order**

1. Solder the small parts, or have the board maker do it. The ones under the radio boards can't be reached later. Then solder the battery socket and the buzzer (mind its plus).
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Plus and minus are marked on the XIAO and on the board. Put the XIAO on, with the two wires through the two inner holes. Check that they touch nothing else, solder the 14 pins and then the wires, and cut them to 2 mm or less.
3. Solder two 1 × 7 pin rows for the LoRa board. Plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. **Never plug it straight onto the XIAO:** its own button sits on the pin of STOP. Fit the antenna.
4. Solder the wires for the switches and the LEDs, about 8 cm long. All soldering is done before the battery goes into the case.
5. Check with a meter that BAT+ and −, 3V3 and −, and 5V and − are not joined.
6. Give it power from USB only, and load the program. Then unplug USB, check the battery's polarity with a meter (sellers differ), and plug the battery in.

The computer found no part of the board in the way in the case. The height of the LoRa board's sockets (8.5 mm) is our estimate, so measure a kit before you order boards.

## Loading the firmware

**Fit the antenna before you power the radio.**

1. In the Arduino IDE's Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**.
3. Open `firmware/motor_button`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly.
4. Open the Serial Monitor with line ending "New Line" and type `key`. It shows the remote's number and its own secret key. Write both down and keep the key to yourself: **whoever has it can start the motor.**

You don't change `LINK_KEY` for this product. It isn't used. **While the Serial Monitor is open, the buttons do not work.** Closing it starts the remote again.

## Putting it together

1. Bend the switches' legs out sideways. Of the four legs, use two at opposite corners: they are joined only while the switch is pressed. Solder a wire to each, bring it down through the bridge's slots and insulate it. Nothing sharp may point down at the battery.
2. Lay the lid upside down. Put both buttons into their holes from below, STOP into the large one, so that their rims stay inside.
3. Set each switch on a bridge, with its stem in the button's square hole, and screw each bridge to its four posts. Turn the words upright, with the lights at the top. Each button should click wherever you press it, and come back up.
4. Push the LEDs into their holes from below: green at RUNS, yellow at OFF, red at CHECK. Fix each with a drop of glue, bend the legs flat and insulate them.
5. **Check the wires against the names on the board, and STOP against START twice.**
6. Hold the side with the BATTERY plug up a little, push the other edge under the two small hooks at the end wall, and lower the board onto its posts, with the USB socket in its opening. Fix it with two **M2 × 5 mm** screws. Longer ones can come through the floor. Try a cable now.
7. Stick the battery flat on the floor at the other end with foam tape. The low fence keeps it off the board. Never press, bend or pierce it.
8. Stick the antenna flat on a long wall, above the level of the battery and clear of the bridges.
9. Plug in the battery and close the lid with the six side screws. Check that no wire is caught between a bridge and the battery.
10. Fix the cradle with two screws or double-sided tape, in a dry place, and press the remote in until both sides click. It lifts out for charging or to be carried.

## Setting it up

1. The [motor unit](https://github.com/boodskap/motor-starter-addon) comes first. It has to start and stop the motor from the receiver's page.
2. On the receiver's page, under **Add a motor unit or button**, enter the remote's number and key. Do that at the receiver, and not over a network you share with others.
3. Press STOP once, so that the remote reports. The receiver only accepts orders from a remote that it has heard.
4. Name it after its motor, such as "Button for borewell pump", and write the same name on the case.
5. Set **Motor number** to the number of the motor unit. **It counts at once, so a remote that you give to another motor starts that one from then on.** Change its name and the label on its case at the same time.

| Setting | First value | Meaning |
|---|---|---|
| `motor_number` | 0 | The number of the motor unit it works. 0: none, and every press shows CHECK |
| `period_s` | 3600 | Seconds between the reports that say "still here". Presses do not wait for them |
| `buzzer` | 1 | 0: silent, except when a stop fails |

### What it reports

| Name | Meaning |
|---|---|
| `count` | Starts and stops asked for since it was switched on |
| `sensor_fault` | A button has been held for more than 30 seconds: stuck, or something lies on it |
| `battery_mv`, `battery_low` | Its battery |

It reports half a minute after each use, and otherwise every hour. The receiver marks it when nothing has come for about three hours.

## Testing it on the table

**Do this before it works a real motor,** with the motor unit on its own [table test](https://github.com/boodskap/motor-starter-addon#testing-it-on-the-table): relays and switches, and no mains.

| Do this | It should |
|---|---|
| 1. Tap START | show green and yellow in turn, and then OFF. No relay pulls |
| 2. Hold START until it beeps, let go, and close the "running" switch when the relay pulls | blink green, then show RUNS with two short beeps |
| 3. Press STOP, and open the "running" switch | drop the relay, blink yellow, then show OFF with two short beeps |
| 4. Start again. Press STOP and leave the "running" switch closed | show red CHECK with long beeps after five seconds. **It must not show OFF** |
| 5. Switch the receiver off and press STOP | show red CHECK with long beeps. It must not show RUNS or OFF |
| 6. Hold START for ten seconds | start nothing |
| 7. Hold START and press STOP at the same time | only stop |
| 8. Turn the selector away from Remote and start | show red CHECK, and no relay pulls |

Load [`dark_test`](tests/dark_test/dark_test.ino) too, if you have not done so: all three lights have to go dark by themselves each time. Then load the remote's program again.

**If any of these fails, do not use it with a motor.**

Then stand at every place where you will use it, and press STOP while the motor runs. Repeat that once a month, with the red button at the motor as well.

## Battery life

Expect to charge it about **once a year**. This is an estimate for a new cell and a few uses a day, and has not been measured.

| Per day | About mAh |
|---|---|
| Sleeping, and looking at the buttons ten times a second | 1.0 |
| 24 reports, and five uses with light and sound | 0.5 |
| The cell's own loss, taken as 3% a month, and its protection board | 1.9 |
| **Together** | **3.4** |

With 85% of 1800 mAh that is about 15 months. If the boards draw twice as much as expected, it is about a year. **Charge it when CHECK flashes** beside a steady light, or when the receiver says that the battery is low. The buttons work while it charges. From empty, the charging chip may stop by itself after about ten hours, when the cell is a little over half full. Then unplug the cable and plug it in again.

> [!WARNING]
> - Charge where you can see it, on a hard surface, at room temperature.
> - Do not leave it in the sun or in a parked car.
> - Do not use a swollen, dented or unprotected cell.

## Limits and cautions

- **Not an emergency stop.** See the top of this page.
- **A motor unit without a current clamp.** If one pole of the starter's contactor sticks and its small contact opens all the same, only the clamp shows that current still flows. Without a clamp, or below about 1 A, OFF would shine although the motor still has power. So fit the clamp, and keep to the isolator rule at the top of this page.
- **Home receiver only.** Over LoRaWAN the remote can report, but it cannot work the motor: every press shows CHECK. [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) is for the reports.
- **The receiver has to be on.** The remote never talks to the motor unit itself. Give the receiver a power supply that stays on.
- **Several people.** A second remote, the page, a rule or somebody at the motor can start or stop the motor a moment after your light went out. The light shows how it was, for a few seconds only.
- **Range.** Metal cabinets, pump houses and hills weaken the radio. In a pocket it reaches less far than in the open hand.
- **Dry places only.** The USB opening and the gaps around the buttons let water in. Dry wet hands first.
- **If you lose it,** press **Forget this sensor** on the receiver's page at once.
- **Privacy.** Orders are signed with the remote's own key, so they cannot be forged without it. They are not encrypted.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the motor button and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 185 × 155 × 85 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

**Untested so far:** the print and its snap fit, the feel of the buttons, a fall onto a hard floor, the circuit board, the turning dark of the lights when the program hangs, the radio range, the loudness, the brightness in the sun and the battery life.

**What to improve**

- A sealed case (IP65) with a soft keypad molded in, for farms and pump houses.
- One board with a certified radio module, a charger that measures the battery's temperature, and waking on the press.
- Two switch contacts per button, so that one broken contact is noticed.
- A direct link to the motor unit for when the receiver is off, and software updates that only the maker can sign.

**What to look at for approval** (a starting point, not legal advice, so ask a test laboratory)

| For | Look at |
|---|---|
| Machines worked by remote | A risk assessment by ISO 12100, IEC 60204-1 and, for cableless control, IEC 62745. This design does not claim to meet them |
| Radio in India | Equipment Type Approval (ETA) from the WPC wing |
| Battery in India | BIS registration, IS 16046, which follows IEC 62133 |
| Sending batteries | UN 38.3 |
| Europe | CE marking under the Radio Equipment Directive, and the machinery rules |

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/motor_button`](firmware/motor_button) | The program. `motor_button.ino` and `button_logic.h` are about the button. `sensor_node.h`, `sensor_link.h`, `order_link.h` and `own_key.h` are shared with other products |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack, for the reports |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model, and the [circuit board](hardware/pcb) |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh`. And `dark_test`, a small program for the finished board |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has the MIT license too. The 3D shapes of the standard parts in `hardware/pcb/motor_button.step` come from KiCad's library (CC BY-SA 4.0, with an exception for designs that use them).
