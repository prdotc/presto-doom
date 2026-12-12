import os, machine, sdcard
if "sd" not in os.listdir("/"):
    spi = machine.SPI(0, sck=machine.Pin(34), mosi=machine.Pin(35), miso=machine.Pin(36))
    os.mount(sdcard.SDCard(spi, machine.Pin(39)), "/sd")

exec(open("/sd/presto_check.py").read())
