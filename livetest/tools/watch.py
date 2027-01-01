from gar1 import *
g = sys.argv[1]
if buttons(g) == ["0x3c"]: pad(g, buttons="x", ms=200); time.sleep(4); pad(g, buttons="rb", ms=200); time.sleep(3)
put(g, S[0] + 0.5, S[1] - 1.5, S[2] + .4, 0, exact=True); time.sleep(2)
for i in range(3): pad(g, rx=.8, ms=600); time.sleep(.9)
