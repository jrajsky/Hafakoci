#!/usr/bin/env python3
"""Wiring schematic of Hafakoci (schemdraw). The pins match src/core/pins.h - when a pin changes, update it here too.

  python3 -m venv .venv && .venv/bin/pip install schemdraw matplotlib
  .venv/bin/python tools/board/schema.py docs/schema.svg      # or .png
"""
import sys
import schemdraw
import schemdraw.elements as elm
from schemdraw.elements import Ic, IcPin

out = sys.argv[1] if len(sys.argv) > 1 else "docs/schema.svg"

schemdraw.config(fontsize=11, lw=1.5)
d = schemdraw.Drawing()


def pin(el, name):
    return el.absanchors[name]


# --- MCU ---------------------------------------------------------------------------------------
mcu = d.add(Ic(
    pins=[
        IcPin(name="GPIO3", side="left", pin="INT", anchorname="int"),
        IcPin(name="GPIO10", side="left", pin="SCL", anchorname="scl"),
        IcPin(name="GPIO8", side="left", pin="SDA", anchorname="sda"),
        IcPin(name="GPIO0", side="right", pin="V_BAT", anchorname="bat"),
        IcPin(name="GPIO1", side="right", pin="BUZZER", anchorname="buz"),
        IcPin(name="GPIO7", side="right", pin="BTN3", anchorname="b3"),
        IcPin(name="GPIO6", side="right", pin="BTN2", anchorname="b2"),
        IcPin(name="GPIO5", side="right", pin="BTN1", anchorname="b1"),
        IcPin(name="GND", side="bottom", anchorname="gnd"),
        IcPin(name="3V3", side="top", anchorname="v33"),
    ],
    edgepadH=0.8, pinspacing=1.5, leadlen=0.9, w=7.5,
    lblsize=12,
).at((0, 0)).label("microESP-C3 v3.1 (ESP32-C3-MINI-1)", loc="top", fontsize=12, ofst=(0, 1.1)))
sda, scl, intp = pin(mcu, "sda"), pin(mcu, "scl"), pin(mcu, "int")

d += elm.Ground().at(pin(mcu, "gnd"))
# 3V3 from the LDO on the microESP board powers the modules and the pull-ups (all 3V3 marks are this net)
d += elm.Vdd().at(pin(mcu, "v33")).label("3V3")

# --- left side: I2C bus, OLED, BMI160 ---------------------------------------------------
X_SDA, X_SCL = sda[0] - 1.6, sda[0] - 3.2      # vertical buses
X_INT = sda[0] - 4.2                            # INT line
X_DEV = sda[0] - 5.8                            # right edge of the sensor pins

oled = d.add(Ic(
    pins=[
        IcPin(name="SCL", side="right", anchorname="scl"),
        IcPin(name="SDA", side="right", anchorname="sda"),
        IcPin(name="GND", side="right", anchorname="gnd"),
        IcPin(name="VCC", side="right", anchorname="vcc"),
    ],
    pinspacing=1.0, leadlen=0.8, w=4.4, lblsize=11,
).anchor("sda").at((X_DEV, sda[1] - 1.8)).label("OLED SH1107\n128x128, I2C 0x3C", loc="top", ofst=(-0.5, 0.3)))

bmi = d.add(Ic(
    pins=[
        IcPin(name="INT1", side="right", anchorname="int"),
        IcPin(name="SCL", side="right", anchorname="scl"),
        IcPin(name="SDA", side="right", anchorname="sda"),
        IcPin(name="GND", side="right", anchorname="gnd"),
        IcPin(name="SA0", side="right", anchorname="sa0"),
        IcPin(name="CS", side="right", anchorname="cs"),
        IcPin(name="VIN", side="right", anchorname="vcc"),
    ],
    pinspacing=1.0, leadlen=0.8, w=4.4, lblsize=11,
).anchor("sda").at((X_DEV, sda[1] - 9.8)).label("BMI160\nI2C 0x68", loc="top", ofst=(-0.5, 0.3)))

# buses: MCU -> vertical conductor with a dot; the 5k2 pull-ups are on the modules (measured SDA-3V3 and SCL-3V3 = 5k2), not external
for x, y_mcu, name, lloc in ((X_SDA, sda[1], "sda", "bottom"), (X_SCL, scl[1], "scl", "top")):
    d += elm.Line().at((sda[0], y_mcu)).tox(x)
    d += elm.Line().at((x, y_mcu)).toy(pin(bmi, name)[1])
    d += elm.Line().at((x, y_mcu)).toy(sda[1] + 0.8)
    d += elm.Resistor().up(1.6).label("5k2*", loc=lloc)
    d += elm.Vdd().label("3V3")
    d += elm.Dot().at((x, y_mcu))
    for dev in (oled, bmi):
        p = pin(dev, name)
        d += elm.Line().at(p).tox(x)
        if dev is oled:                         # at the BMI160 the wire ends in a corner, a dot only at the branch
            d += elm.Dot().at((x, p[1]))

# INT1: GPIO3 -> BMI160
d += elm.Line().at(intp).tox(X_INT)
d += elm.Line().toy(pin(bmi, "int")[1])
d += elm.Line().tox(pin(bmi, "int")[0])

# power of the sensors
for dev in (oled, bmi):
    d += elm.Vdd().at(pin(dev, "vcc")).label("3V3")
    d += elm.Ground().at(pin(dev, "gnd"))
# BMI160: CS to 3V3 = I2C mode, SA0 to GND = address 0x68
for a, b in (("cs", "vcc"), ("sa0", "gnd")):
    d += elm.Line().at(pin(bmi, a)).toy(pin(bmi, b)[1])
    d += elm.Dot().at(pin(bmi, b))

# --- right side: buttons, buzzer, battery ----------------------------------------------------
for i, name in enumerate(("b1", "b2", "b3")):
    d += elm.Line().at(pin(mcu, name)).right(1.2)
    d += elm.Button().right(2.0).label(f"BTN{i + 1}", loc="top")
    d += elm.Ground()

buz = pin(mcu, "buz")
d += elm.Line().at(buz).right(1.0)
d += elm.Resistor().right(2.0).label("220 Ω", loc="top")
d += elm.Line().right(1.0)
d += elm.Dot()
X_D = d.here[0]
d += elm.Line().right(0.9)
sp = d.add(elm.Speaker().anchor("in1").label("passive\nbuzzer", loc="right", ofst=(0.3, 0)))
Y_G = sp.in2[1] - 0.4
d += elm.Line().at(sp.in2).down(0.4)
d += elm.Dot()
d += elm.Ground()
# BAT46 protection diode in parallel with the buzzer: cathode on (+), anode on GND
d += elm.Schottky().at((X_D, Y_G)).up(buz[1] - Y_G)
d += elm.Label().at((X_D, buz[1] + 0.2)).label("BAT46\nSchottky", halign="center", valign="bottom", fontsize=10)
d += elm.Line().at((X_D, Y_G)).tox(sp.in2[0])

# battery measurement: 1M / 1.3M divider on the board (JP2), node -> GPIO0
bat = pin(mcu, "bat")
X_DIV = bat[0] + 4.4
Y_DIV = bat[1] - 0.9
d += elm.Line().at(bat).right(1.0)
node_y = Y_DIV - 1.8
d += elm.Line().down(bat[1] - node_y)
d += elm.Line().tox(X_DIV)
d += elm.Dot()
d += elm.Resistor().at((X_DIV, Y_DIV)).down(1.8).label("1 MΩ", loc="top")
d += elm.Resistor().at((X_DIV, node_y)).down(1.8).label("1.3 MΩ", loc="top")
d += elm.Ground()
# the divider is on the microESP board: dashed frame (V_BATT = the BAT pin of the board lies right above it)
Y_BOX = node_y - 1.8 - 1.0
X0, X1, Y1 = bat[0] + 0.5, X_DIV + 1.1, Y_DIV + 0.3
for p0, p1 in (((X0, Y1), (X1, Y1)), ((X1, Y1), (X1, Y_BOX)), ((X1, Y_BOX), (X0, Y_BOX)), ((X0, Y_BOX), (X0, Y1))):
    d += elm.Line().at(p0).to(p1).linestyle("--").color("gray").linewidth(1)
d += elm.Label().at((bat[0] + 0.7, Y_BOX + 0.25)).label("on the microESP board", halign="left", valign="bottom",
                                                         fontsize=10, color="gray")
d += elm.Line().at((X_DIV, Y_DIV)).up(0.6)
d += elm.Dot().label("V_BATT", loc="left")
d += elm.Line().right(2.6)
d += elm.BatteryCell().down(2.4).label("Li-Ion\nLiPo\n3.7 V", loc="left", ofst=(-0.1, 0))
d += elm.Line().down(0.9)
d += elm.Ground()

d += elm.Label().at((-2.2, pin(mcu, "gnd")[1] - 3.6)).label("* pull-ups are on the modules\n(measured 5k2), do not fit external ones", loc="right", halign="left")
d.save(out)
print("saved", out)
