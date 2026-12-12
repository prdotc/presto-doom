"""Run from the mounted SD card on stock Pimoroni Presto MicroPython."""
import json
import machine
import os
import sys
import time

from presto import Presto
from qwstpad import ADDRESSES, QwSTPad


def run():
    presto = Presto(ambient_light=False)
    gfx = presto.display
    black = gfx.create_pen(0, 0, 0)
    white = gfx.create_pen(255, 255, 255)
    bus = machine.I2C(0, sda=machine.Pin(40), scl=machine.Pin(41))
    addresses = bus.scan()
    address = None
    for candidate in ADDRESSES:
        if candidate in addresses:
            address = candidate
            break
    pad = QwSTPad(bus, address) if address is not None else None
    speaker = machine.PWM(machine.Pin(43))
    events = set()
    touches = 0
    frames = 0
    total = 0
    worst = 0
    pad_errors = 0
    start = time.ticks_ms()
    previous_step = -1
    try:
        while True:
            elapsed = time.ticks_diff(time.ticks_ms(), start)
            if elapsed >= 30000:
                break
            step = elapsed // 500
            if step != previous_step:
                for led in range(7):
                    presto.set_led_rgb(led, 0, 32 if led == step % 7 else 0, 0)
                speaker.freq(440 if step == 0 else 660)
                speaker.duty_u16(7000 if step in (0, 2) else 0)
                previous_step = step
            if pad:
                try:
                    pad.set_leds(1 << (step % 4))
                    for key, down in pad.read_buttons().items():
                        if down:
                            events.add(key)
                except OSError:
                    pad_errors += 1
            presto.touch_poll()
            contacts = int(presto.touch_a.touched) + int(presto.touch_b.touched)
            touches = max(touches, contacts)
            gfx.set_pen(black)
            gfx.clear()
            gfx.set_pen(white)
            for i, line in enumerate((
                "Presto hardware check",
                "Press all ten buttons",
                "Touch with two fingers",
                "Seen " + " ".join(sorted(events)),
                "Touch points %d" % touches,
                "%d seconds left" % (30 - elapsed // 1000),
            )):
                gfx.text(line, 5, 12 + 34 * i, 230, 2)
            before = time.ticks_us()
            presto.update()
            duration = time.ticks_diff(time.ticks_us(), before)
            total += duration
            worst = max(worst, duration)
            frames += 1
            time.sleep_ms(20)
    finally:
        speaker.duty_u16(0)
        speaker.deinit()
        for led in range(7):
            presto.set_led_rgb(led, 0, 0, 0)
        if pad:
            try:
                pad.clear_leds()
            except OSError:
                pad_errors += 1
    report = dict(firmware=os.uname().release, machine=sys.platform,
                  cpu_hz=machine.freq(), pad_address=address,
                  buttons=sorted(events), max_contacts=touches, pad_errors=pad_errors,
                  frames=frames, mean_update_us=total // max(1, frames),
                  max_update_us=worst, display_size=gfx.get_bounds())
    with open("/sd/presto-check.json", "w") as report_file:
        json.dump(report, report_file)
    os.sync()
    gfx.set_pen(black)
    gfx.clear()
    gfx.set_pen(white)
    gfx.text("Saved presto-check.json", 8, 90, 225, 2)
    presto.update()


run()
