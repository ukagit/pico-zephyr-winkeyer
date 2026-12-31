"""HamLab 1.0.1 loop test. Run on the WinKey port only."""
import sys
import time
import serial

port = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyACM0"
with serial.Serial(port, 1200, timeout=2, write_timeout=2, exclusive=True) as s:
    def expect(data):
        got = s.read(len(data))
        if got != data:
            raise SystemExit(f"Erwartet {data.hex(' ')}, erhalten {got.hex(' ')}. Port prüfen.")
    time.sleep(1.2)
    s.reset_input_buffer()
    s.write(bytes.fromhex("00 04 55"))
    expect(b"U")
    s.write(bytes.fromhex("00 02"))
    expect(bytes([23]))
    print("Host offen, emulierte Revision 23")
    try:
        s.write(bytes.fromhex("02 16 0e 10 15"))
        expect(b"\xc0")
        s.write(bytes.fromhex("0f d4 12 06 32 00 00 0a 19 00 00 00 32 32 07 ff 07"))
        expect(b"\x88")
        print("Virtuelles Poti OK (18 WPM)")
        s.write(b"T")
        expect(b"\xc4")
        s.write(b"\x0a")
        expect(b"\xc0")
        print("Abbruch OK")
        text = b"CQ  DL2DBG"
        s.write(text)
        expect(b"\xc4")
        for char in text.replace(b" ", b""):
            expect(bytes([char]))
            print(chr(char), end="", flush=True)
        expect(b"\xc0")
        print("\nEcho und Status OK")
    finally:
        s.write(bytes.fromhex("00 03"))
        s.flush()
        time.sleep(.1)
