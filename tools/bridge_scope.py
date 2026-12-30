"""Scope only. Disconnect KEY and PTT from the radio before this test."""
import argparse
import time
import serial

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port",default="/dev/hamlab-keyer")
    parser.add_argument("--key",choices=["dtr","rts"],default="dtr")
    parser.add_argument("--ptt",action="store_true",help="also assert the other line")
    args = parser.parse_args()
    ptt = "rts" if args.key=="dtr" else "dtr"
    port = serial.Serial(port=None, baudrate=1200, exclusive=True, rtscts=False, dsrdtr=False)
    port.port=args.port
    port.dtr=port.rts=False
    with port:
        try:
            port.dtr=port.rts=False
            input("Radio disconnected? Check TX OFF, then enable with cw cmd i if needed. Wait for armed=1. Enter to test: ")
            if args.ptt:
                setattr(port,ptt,True)
            time.sleep(.2)
            for duration in (.060,.180,.060):
                setattr(port,args.key,True)
                time.sleep(duration)
                setattr(port,args.key,False)
                time.sleep(.060)
            time.sleep(.14)
            if args.ptt:
                setattr(port,ptt,False)
            input("Done. Set TX OFF before closing the port. Enter to close: ")
        finally:
            port.dtr=port.rts=False

if __name__=="__main__":
    main()
