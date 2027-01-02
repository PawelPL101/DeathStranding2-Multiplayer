from gar1 import *
def surface(g="host", first=True):
    if first:
        for i in range(20):
            if ask(g, "status")["game_state"]["phase"] == "room": break
            time.sleep(1)
        time.sleep(4); pad(g, buttons="a", ms=200); time.sleep(9)
        if not buttons(g): pad(g, buttons="a", ms=200); time.sleep(9)
    was = 0
    for i in range(80):
        b = buttons(g)
        if b == []: was += 1
        elif was >= 3: pad(g, rx=.6, ms=250); time.sleep(.6); return True
        elif b: was = 0
        pad(g, rx=.6, ms=250); time.sleep(.65)
    return False
if __name__ == "__main__": print(surface(sys.argv[1], "sit" in sys.argv))
