from core import *
import core
hours = lambda g: f32(g, M(g).q(M(g).q(M(g).base + 0x623E338) + 0x58) + 0x20)
inn = lambda g: int(rides(g)["in"], 16)
his = lambda g: ask(g, "status")["his"]
seats = lambda g, name: var(g, "ds2coop::" + name)
import marks
from lift1 import buttons
PARKED = (-428.6, -976.98)
def driver():
    if not inn("host"): need(get_on("host", 1), "the host does not get into the truck")
    time.sleep(2); clear = lambda: dist(pos("host")[:2], PARKED)
    for i in range(10):
        if clear() > 14: break
        a = clear(); pad("host", ms=1500, **({"rt": 1} if i < 4 else {"lt": 1})); time.sleep(1)
    need(clear() > 14, "the host does not get his truck away from the guest's own: %.1f m" % clear()); need(until(lambda: still("host"), 10), "the truck does not come to a stand"); time.sleep(1)
def still(g): a = pos(g)[:3]; time.sleep(.5); return dist(a, pos(g)[:3]) < .02
turned = []
def offered():
    awake("g1")
    for sx in (-2.3, -2.1, -1.9, -1.7):
        pad("g1", ly=1, ms=150); beside("g1", sx=sx)
        for way in ({}, dict(lx=-1), dict(lx=1), dict(ly=-1), dict(ly=1)):
            if way: pad("g1", ms=200, **way); time.sleep(.5)
            if "0x5" in buttons("g1"): turned.append(way); return
    raise Never("the game does not offer him the seat, up to 1.7 m from the middle of the truck")
def passenger():
    driver()
    if not inn("g1"): offered(); pad("g1", buttons="x", ms=200); time.sleep(4.5)
    need(inn("g1"), "the guest was offered the seat and does not get in beside him")
    need(dist(pos("g1"), pos("host")) < 3 and dist(pos("g1")[:2], PARKED) > 8, "the guest sits, but not in the host's truck")
def gets_off(ms=1300, secs=6):
    t = time.time(); pad("g1", buttons="x", ms=ms, wait=False)
    return until(lambda: not inn("g1") and time.time() - t, secs, .1)
def joints(g, v):
    m = M(g); mo = m.q(v + 0xC8); p = mo + 0xD0 + m.i(mo + 0x230) * 0xB0; b, e = m.q(p + 0x30), m.q(p + 0x38); n = (e - b) // 48; d = m.rd(b, n * 48) if 0 < n < 200 else None
    return [struct.unpack_from("<8f", d, 48 * k) for k in range(n)] if d else None
HOOD_AND_SEAT = (20, 22, 23, 24, 29, 30)
def moved(a, b): return max(max(math.dist(a[k][4:7], b[k][4:7]), 0.3 * 2 * math.acos(min(1, abs(sum(x * y for x, y in zip(a[k][:4], b[k][:4])))))) for k in HOOD_AND_SEAT)
def yaw(g):
    c = [x for x in M(g).things(pos(g)[:3], 30).values() if "CameraEntity" in x[1]]; need(c, "no camera found"); r = struct.unpack("<9f", c[0][4]); return math.degrees(math.atan2(r[4], r[3]))
turn = lambda a, b: abs((a - b + 180) % 360 - 180)

@check("he gets off while the driver sits parked at the wheel (build 72: he could not)", "SeatOff")
def passenger_gets_off_parked():
    passenger(); time.sleep(8); t = gets_off(); must(t, "still in the truck 6 s after the button, the driver parked at the wheel")
    time.sleep(3); d = dist(pos("g1"), his("host")); must(d < 1, "the host sees him %.1f m from where he is" % d); return "off after %.1f s" % t

@check("my copy of the driver's hood and seat does not move when I get in beside him", "HisSide")
def driver_seat_stays_still():
    driver(); time.sleep(2); offered(); time.sleep(1); hv = pos("host")
    v = min((x for x in rides("g1", 60)["near"] if x["type"] == 1), key=lambda x: dist(x["at"], hv)); V = int(v["v"], 16); a = need(joints("g1", V), "no truck joints")
    far = 0; t = time.time(); pad("g1", buttons="x", ms=200, wait=False)
    while time.time() - t < 8:
        b = joints("g1", V); far = max(far, moved(a, b) if b and len(b) == len(a) else 0); time.sleep(.02)
    need(inn("g1"), "the guest did not get in"); must(far < .02, "hood or seat moves by %.2f m on the passenger's screen" % far); return "most %.3f m" % far

@check("he stays seated when the driver gets off", "Stays")
def passenger_stays_when_driver_leaves():
    passenger(); time.sleep(3); pad("host", buttons="x", ms=1300); need(until(lambda: not inn("host"), 8), "the driver does not get off")
    t = time.time()
    while time.time() - t < 8: must(inn("g1"), "thrown out %.1f s after the driver got off" % (time.time() - t)); time.sleep(.2)
    must(gets_off(), "he cannot get off by himself afterwards"); return "8 s, then off by himself"

@check("the truck disappears under a seated passenger", "SeatGuard", known="it took the truck out from under him by a call that no player can cause (the mod never removes a vehicle somebody sits in), and the game itself falls over then (DS2.exe+1BA961). The real cases are the host_... checks below")
def truck_gone_under_passenger():
    passenger(); time.sleep(3); v = inn("g1"); m = M("g1"); ask("g1", "call 0x140176A40 0x%x 0x%x 0 1" % (m.q(m.base + 0x623DEB0), v)); time.sleep(4); must(alive("g1"), "the guest's game is dead")

def lost(way, press=None):
    if press is None: passenger()
    else: driver(); offered()
    n = len(log("g1")); th = threading.Thread(target=ends, args=("host", way)); th.start(); t = time.time(); gone = end = None; pressed = press is None
    while time.time() - t < 60:
        try:
            if not pressed and time.time() - t >= press: pad("g1", buttons="x", ms=200, wait=False); pressed = True
            s = ask("g1", "status", 3.0)["game_state"]
            if gone is None and s["phase"] == "world" and not [x for x in rides("g1", 25)["near"] if x["type"] == 1 and dist(x["at"][:2], PARKED) > 5]: gone = time.time() - t
            if s["phase"] == "title" or gone is not None and time.time() - t > gone + 6: end = s["phase"]; break
        except Gone: raise Red("the guest's game crashed %.1f s after the host %s (button at %s)" % (time.time() - t, way, press))
        time.sleep(.1)
    th.join(); must(alive("g1"), "the guest's game crashed"); bad = since("g1", n, "FAULT"); must(not bad, "a fault: %s" % bad[:1])
    if phase("g1") == "world":
        must(until(lambda: not inn("g1"), 15), "he sits in a truck of nobody for more than 15 s"); a = pos("g1"); pad("g1", ly=1, ms=1500); must(dist(a, pos("g1")) > 1, "he cannot walk afterwards")
    return gone, end or phase("g1")
def climbing(way):
    gone, end = lost(way, 99); need(gone or end == "title", "the truck neither went nor did the guest leave within 60 s"); when = gone or 8; said = ["untouched it goes after %s (%s)" % (gone and round(gone, 1), end)]; back("host", *(("g1",) if end == "title" else ()))
    for before in (2.5, 1.2):
        g2, e2 = lost(way, max(.2, when - before)); said.append("button %.1f s before: %s, %s" % (before, g2 and round(g2, 1), e2)); back("host", *(("g1",) if e2 == "title" else ()))
    return "; ".join(said)

@check("the host's game is killed while I climb into his truck: mine lives, and we play again", "RideTaken")
def host_killed_while_climbing_in(): return climbing("killed")
@check("the host presses Disconnect while I climb into his truck: mine lives, and we play again", "RideTaken")
def host_disconnects_while_climbing_in(): return climbing("disconnects")
def seated(way):
    gone, end = lost(way); t = back("host", *(("g1",) if end == "title" else ())); return "truck gone at %s, then %s; both in again after %.0f s" % (gone and round(gone, 1), end, t)
@check("the host's game is killed while I sit beside him: I stand up, play on, and we play again")
def host_killed_beside_him(): return seated("killed")
@check("the host presses Disconnect while I sit beside him: I stand up, play on, and we play again")
def host_disconnects_beside_him(): return seated("disconnects")

def load_time(g):
    at = lambda l: sum(float(v) * k for v, k in zip(l[11:23].split(":"), (3600, 60, 1))); l = log(g)
    a = [at(x) for x in l if "title screen open" in x][:1]; b = [at(x) for x in l if "soft collision: Sam's body in the game" in x][:1]; need(a and b, "%s: its log does not say when it was in" % g); return b[0] - a[0]
def comes_back(way):
    n = len(log("host")); ends("g1", way); time.sleep(3); must(alive("host"), "the host's game died with him")
    if way == "disconnects":
        need(until(lambda: phase("g1") == "title", 40), "Disconnect did not bring him to the title screen"); t = time.time()
        while time.time() - t < 25: must(phase("g1") == "title", "he does not stay disconnected: %s after %.0f s" % (phase("g1"), time.time() - t)); time.sleep(.5)
    t = back("g1"); near_ = []; low = 0; t0 = time.time()
    while time.time() - t0 < 8: p, q = pos("g1"), pos("host"); near_.append(math.dist(p[:2], q[:2])); low = max(low, q[2] - p[2]); time.sleep(.1)
    must(min(near_) > .8, "he comes in inside the host (%.2f m)" % min(near_)); must(max(near_) < 12, "he comes in %.0f m away" % max(near_)); must(low < 3, "he is %.0f m below the host" % low); own, his_ = load_time("host"), load_time("g1"); must(his_ < own * 1.5, "from the title screen into the world: he %.1f s, the host into his own world %.1f s" % (his_, own)); agree = dist(pos("g1"), his("host")); must(agree < .5, "the host sees him %.1f m from where he is" % agree); back_ = dist(pos("host"), his("g1")); must(back_ < .5, "he sees the host %.1f m from where he is" % back_)
    return "title screen to world %.1f s (the host into his own %.1f s), %.1f m beside him, both games agree to %.2f and %.2f m" % (his_, own, near_[0], agree, back_)
@check("the guest's game is killed and he joins again: quickly, beside the host and not in him, on firm ground", "Spot")
def guest_killed_joins_again(): return comes_back("killed")
@check("the guest presses Disconnect: he stays out until he wants to, then joins again beside the host", ("Spot", "Disconnect"))
def guest_disconnects_joins_again(): return comes_back("disconnects")

def clock_through(which):
    vk, bit = MENUS[which]; key("g1", vk); need(bit in state("g1")["bits"], "%s did not open its menu" % which)
    a = hours("host"), hours("g1"); need(None not in a and min(a) > 0, "no clock read %s" % (a,)); most = 0; t = time.time()
    while time.time() - t < 20: h, g = hours("host"), hours("g1"); most = max(most, abs((h - g + 12) % 24 - 12)); time.sleep(.1)
    b = hours("host"), hours("g1"); key("g1", vk); need(not menu_open("g1"), "%s did not close it again" % which); ran = [(y - x) % 24 * 60 for x, y in zip(a, b)]; need(ran[0] > 0, "the host's clock does not run either")
    step = ran[0] / 20
    must(abs(ran[0] - ran[1]) <= step, "%s: in 20 s the host's clock went %.2f min, the guest's %.2f" % (which, *ran)); must(most * 60 <= step, "%s: the clocks were %.2f minutes apart" % (which, most * 60)); return "%s: %.2f and %.2f min, at most %.2f apart" % (which, *ran, most * 60)
@check("the clock runs on for both while one of them is in the Esc menu", "Clock")
def clock_same_through_menu(): return clock_through("Esc")
@check("the clock runs on for both while one of them is in the Ring Terminal (TAB)", ("Clock", "TabStands"))
def clock_same_through_terminal(): return clock_through("TAB")

def apart(far):
    for i in range(12):
        if dist(pos("host"), pos("g1")) > far: return
        pad("g1", ly=1, ms=900); time.sleep(.3)
    raise Never("he does not get %d m away: %.1f" % (far, dist(pos("host"), pos("g1"))))
def movers(g, secs=5, but=None):
    m = M(g); at = pos(g)[:3]; last = {i: x[2] for i, x in m.things(at, 150).items() if not but or dist(x[2], but) > 3}; mv = set(); t = time.time()
    while time.time() - t < secs:
        time.sleep(.25)
        for i, x in m.things(at, 150).items():
            if i not in last: continue
            if .002 < math.dist(x[2], last[i]) < 5: mv.add(i)
            last[i] = x[2]
    return mv
def world_goes_on(which):
    vk, bit = MENUS[which]; out = []; apart(7)
    for g in G:
        me = pos(g)[:3]; look = lambda: {x: movers(x, but=me) for x in G}; free = look(); need(min(map(len, free.values())) > 20, "too little moves here by itself to tell")
        key(g, vk); need(bit in state(g)["bits"], "%s: %s did not open its menu" % (g, which)); menu = look(); key(g, vk); need(not menu_open(g), "%s: %s did not close its menu" % (g, which)); again = look()
        for x in G:
            always = free[x] & again[x]; stood = always - menu[x]; spread = max(len(free[x] - again[x]), len(again[x] - free[x]))
            must(len(stood) <= spread, "%s is in %s: in the world of %s %d of %d things stood still (with no menu %d differ)" % (g, which, x, len(stood), len(always), spread)); out.append("%s in it, %s's world: %d of %d stood" % (g, x, len(stood), len(always)))
    return "; ".join(out)
def bones(g, e):
    m = M(g); mo = m.q(e + 0xC8)
    if not mo or m.i(mo + 0x230) not in (0, 1): return None
    p = mo + 0xD0 + m.i(mo + 0x230) * 0xB0; b, n = m.q(p + 0x30), m.q(p + 0x38); return m.rd(b, n - b) if b and n - b == 80 * 48 else None
def body(g, at, not_this=None):
    l = sorted((dist(x[2], at), x[0]) for x in M(g).things(at, 2).values() if x[0] != not_this and bones(g, x[0])); need(l, "no body of him found in %s" % g); return l[0][1]
def poses(g, e, secs=3):
    s = set(); t = time.time()
    while time.time() - t < secs: s.add(bones(g, e)); time.sleep(.05)
    return len(s)
def body_goes_on(which):
    vk, bit = MENUS[which]; out = []; apart(4)
    for g in G:
        o = G[1 - G.index(g)]; own, pic = body(g, pos(g)[:3]), body(o, his(o), body(o, pos(o)[:3])); f = poses(g, own), poses(o, pic)
        key(g, vk); need(bit in state(g)["bits"], "%s: %s did not open its menu" % (g, which)); n = poses(g, own), poses(o, pic); key(g, vk); need(not menu_open(g), "%s: %s did not close its menu" % (g, which))
        need(f[0] > 5 and f[1] > 5, "no moving body even without a menu: %s" % (f,)); must(n[0] > 1, "%s is in %s: his body stands dead still in his own game" % (g, which)); must(n[1] / n[0] >= min(1, f[1] / f[0]) - 1 / n[0] * 3, "%s is in %s: his own game shows %d poses in 3 s, the other screen %d (with no menu %d and %d)" % (g, which, *n, *f)); out.append("%s: %d in his game, %d on the other screen" % (g, *n))
    return "; ".join(out)
def swing(g, at, secs=4):
    m = M(g); lo = {}; hi = {}; n = []; t = time.time()
    while time.time() - t < secs:
        l = [(i, x[2]) for i, x in m.things(at, 2).items() if (int(x[3], 16) & 6) == 2]; n.append(len(l))
        for i, p in l: lo[i] = [min(u, v) for u, v in zip(p, lo.get(i, p))]; hi[i] = [max(u, v) for u, v in zip(p, hi.get(i, p))]
        time.sleep(.05)
    return min(n), sum(math.dist(lo[i], hi[i]) > .002 for i in lo)
def gear_goes_on(which):
    vk, bit = MENUS[which]; out = []; apart(4)
    for g in G:
        o = G[1 - G.index(g)]; f = swing(o, his(o)); key(g, vk); need(bit in state(g)["bits"], "%s: %s did not open its menu" % (g, which)); n = swing(o, his(o)); key(g, vk); need(not menu_open(g), "%s: %s did not close its menu" % (g, which)); z = swing(o, his(o))
        need(min(f[1], z[1]) > 5, "his gear does not move by itself here: %s %s" % (f, z))
        for k, w in ((0, "are shown"), (1, "move")): must(n[k] >= min(f[k], z[k]) - abs(f[k] - z[k]), "%s is in %s: on the other screen %d of his pieces %s (before %d, after %d)" % (g, which, n[k], w, f[k], z[k]))
        out.append("%s: shown %d/%d/%d, moving %d/%d/%d" % (g, f[0], n[0], z[0], f[1], n[1], z[1]))
    return "before/in it/after: " + "; ".join(out)
ROOM_DOOR = (-299.21, -987.26, 201.52)
def sky_of(h): return "morning" if 6 <= h < 12 else "day" if 12 <= h < 16 else "evening" if 16 <= h < 18 else "night"
def set_hour(g, h):
    m = M(g); c = m.q(m.q(m.base + 0x623E338) + 0x58); poke(g, c + 0x20, struct.pack("<f", h)); poke(g, c + 0x2C, struct.pack("<iii", int(h), int(h % 1 * 60), 0)); poke(g, c + 0x48, m.rd(c + 0x20, 0x18))
def ashore():
    for g in G: put(g, -450 + 4 * G.index(g), -955, 207); time.sleep(2); awake(g)
def at_door(g):
    for i in range(8):
        put(g, *ROOM_DOOR, 0, exact=True); time.sleep(3)
        if buttons(g) == ["0xd5"]: return
        if "0x174" in buttons(g): pad(g, buttons="x", ms=2500); until(lambda: phase(g) != "world", 10, .3); until(lambda: phase(g) == "world", 60, .5); time.sleep(4)
    need(0, "%s is not offered his private room" % g)
def into_room(g, ask=need):
    at_door(g); pad(g, buttons="x", ms=2500); need(until(lambda: phase(g) != "world", 15, .3), "%s: the button does nothing at the door of his private room" % g); ask(until(lambda: phase(g) == "room", 60, .3), "%s does not get into his private room: %s" % (g, phase(g))); time.sleep(12)
def out_of_room(g):
    if phase(g) == "world": return True
    if not until(lambda: phase(g) == "room", 30, .5): return False
    import surf
    if surf.surface(g):
        for i in range(3):
            pad(g, buttons="a", ms=250)
            if until(lambda: phase(g) != "room", 6, .3): break
    film = not buttons(g)
    for i in range(40):
        if phase(g) != "room":
            if not until(lambda: phase(g) in ("room", "world"), 60, .3): return False
            film = True
        if phase(g) == "world": return True
        if film: time.sleep(1); pad(g, buttons="b", ms=250); time.sleep(4); film = False; [(pad(g, rx=.6, ms=250), time.sleep(.5)) for k in range(4)]
        for k in range(2): pad(g, rx=.6, ms=250); time.sleep(.5)
        pad(g, buttons="a", ms=250); until(lambda: phase(g) != "room", 2.5, .3)
    return False

def room_again(g):
    was = core._broken_now[0]; broken("none")
    if phase(g) != "gone": run_step({"kill": g}); time.sleep(3)
    started(g); need(until(lambda: phase(g) in ("room", "world"), 150, .5), "%s does not come back: %s" % (g, phase(g))); time.sleep(5); need(out_of_room(g), "%s does not get out of the room after a new start" % g); broken(was)
def room_to_be_seen(g, name):
    import PIL.Image; p = shot(name, (g,))[0]; time.sleep(1); im = PIL.Image.open(p).convert("L").resize((320, 180)); return sum(im.getdata()) / 57600.0
@check("a guest gets into his private room while the host is in none, sees it, and comes out again", "OwnScenes")
def guests_room_is_there():
    ashore()
    try:
        into_room("g1", must); light = room_to_be_seen("g1", "RS"); must(light > 3, "the guest's private room is black (%.1f of 255)" % light); must(out_of_room("g1"), "the guest does not get out of his private room: %s" % phase("g1")); return "seen (%.0f of 255), and out again" % light
    finally:
        if phase("g1") != "world": room_again("g1")
        put("g1", -446, -955, 207)
@check("a rest in a private room does not move the shared clock: both windows are picked by the host's hour", "RoomHour")
def rooms_have_the_hosts_hour():
    ashore()
    was = hours("host"); gap = lambda a, b: abs((a - b + 12) % 24 - 12)
    try:
        set_hour("host", 12.5); need(until(lambda: gap(hours("g1"), hours("host")) < .05, 20), "the guest's clock does not follow the host's outside")
        put("host", ROOM_DOOR[0] - 8, ROOM_DOOR[1] + 3, ROOM_DOOR[2]); into_room("g1"); g, h = hours("g1"), hours("host")
        need(12.4 < h < 15.5, "the host's hour ran too far for this check: %.2f" % h)
        must(12.4 < g <= h + .05, "the host's world has %.2f h, the guest's room %.2f h" % (h, g)); must(sky_of(g) == sky_of(h), "the guest's window shows %s, the host's world has %s" % (sky_of(g), sky_of(h)))
        into_room("host"); g, h2 = hours("g1"), hours("host"); shot("RH")
        must(gap(h2, h) < 2, "the host's rest moved the shared clock from %.2f h to %.2f h" % (h, h2)); must(sky_of(g) == sky_of(h2), "the guest's window shows %s, the host's %s" % (sky_of(g), sky_of(h2)))
        need(out_of_room("g1"), "the guest does not find the way out"); into_room("g1"); g, h3 = hours("g1"), hours("host")
        must(gap(g, h3) < .05, "the host's room has %.2f h, the room of the guest who went in after him %.2f h" % (h3, g))
        return "the host's world %.2f h as the guest went in; the host's room %.2f h; the guest after him %.2f h" % (h, h3, g)
    finally:
        lost = [x for x in G if not out_of_room(x)]
        for x in lost: room_again(x)
        for x in G: put(x, -450 + 4 * G.index(x), -955, 207)
        set_hour("host", was)
@check("he stands in the Ring Terminal (TAB): the gear on him goes on moving with him on the other screen, all of it", "MenuGear")
def gear_goes_on_behind_terminal(): return gear_goes_on("TAB")
@check("he stands in the Esc menu: the gear on him goes on moving with him on the other screen, all of it")
def gear_goes_on_behind_menu(): return gear_goes_on("Esc")
@check("he stands in the Ring Terminal (TAB): his body on the other screen lives on, no statue", "TabStands")
def body_goes_on_behind_terminal(): return body_goes_on("TAB")
@check("he stands in the Esc menu: his body on the other screen lives on, no statue")
def body_goes_on_behind_menu(): return body_goes_on("Esc")
def all_stand(which):
    vk, bit = MENUS[which]; out = []
    def ran(s=6):
        a = [hours(g) for g in G]; time.sleep(s); return [round((hours(g) - x) % 24 * 60, 2) for g, x in zip(G, a)]
    free = ran(); need(min(free) > 0, "the clocks do not run without a menu: %s" % free)
    for first in G:
        o = G[1 - G.index(first)]
        for g in (first, o): key(g, vk); need(bit in state(g)["bits"], "%s: %s did not open its menu" % (g, which))
        both = ran(); key(o, vk); need(not menu_open(o), "%s: %s did not close its menu" % (o, which)); one = ran(); key(first, vk); need(not menu_open(first), "%s: %s did not close its menu" % (first, which))
        must(both == [0, 0], "both are in %s, and the clocks went on: %s min in 6 s (without a menu %s)" % (which, both, free)); must(min(one) > min(free) * .8, "%s is back in the game, %s still in %s: the clocks went %s min in 6 s (without a menu %s)" % (o, first, which, one, free)); out.append("%s and one back %s" % (both, one))
    return "without a menu %s, both in it %s" % (free, "; ".join(out))
@check("the game stands when both are in the Ring Terminal (TAB), and runs for both as soon as one is back")
def stands_when_both_in_terminal(): return all_stand("TAB")
@check("the game stands when both are in the Esc menu, and runs for both as soon as one is back")
def stands_when_both_in_menu(): return all_stand("Esc")
@check("the world goes on, in both games, while one of them is in the Ring Terminal (TAB)", "TabStands")
def world_goes_on_behind_terminal(): return world_goes_on("TAB")
@check("the world goes on, in both games, while one of them is in the Esc menu")
def world_goes_on_behind_menu(): return world_goes_on("Esc")

def mouse(g): a = yaw(g); ask(g, "mouse 12 0 700"); time.sleep(1.4); return turn(a, yaw(g))
def camera_behind(which):
    vk, bit = MENUS[which]; out = []; free = VANILLA["camera_mouse_12_700ms_deg"]
    for g in G:
        key(g, 0x10, 60, 1); before = mouse(g); key(g, vk); need(bit in state(g)["bits"], "%s: %s did not open its menu" % (g, which)); d = mouse(g); key(g, vk); must(not menu_open(g), "%s: %s does not close its menu again" % (g, which)); after = mouse(g)
        must(round(d, 2) == VANILLA["camera_behind_%s_deg" % which], "%s: the camera turned %.2f degrees behind %s, in the game alone 0.00" % (g, d, which))
        must(round(before, 1) == round(after, 1) == round(free, 1), "%s: the mouse turned the camera %.2f before and %.2f after, in the game alone %.2f" % (g, before, after, free)); out.append("%s %.2f / %.2f / %.2f" % (g, before, d, after))
    return "before / behind / after: " + "; ".join(out)
@check("the camera does not turn behind the Esc menu, and turns again after it", "MenuHold")
def camera_still_behind_menu(): return camera_behind("Esc")
@check("the camera does not turn behind the Ring Terminal (TAB), and turns again after it")
def camera_still_behind_terminal(): return camera_behind("TAB")

def stacked(g, at):
    m = M(g); by = {}; out = {}
    for p, cls, x, fl, r in m.things(at, 6).values():
        if (int(fl, 16) & 6) != 2: continue
        res = m.q(m.q(p + 0xC8) + 0x30) if m.q(p + 0xC8) else None; i = m.rd(res + 0x10, 16) if res else None
        if i: by.setdefault(i[:4][::-1].hex(), {})[p] = x
    for i, l in by.items():
        l = list(l.values()); n = sum(dist(a, b) < .3 for k, a in enumerate(l) for b in l[k + 1:])
        if n: out[i] = n
    return out, {i: len(l) for i, l in by.items()}
@check("no part of his truck is there twice on my screen", "Twins")
def no_double_truck():
    driver(); need(off("host"), "the host does not get off"); time.sleep(6); driver(); time.sleep(3)
    pad("g1", ly=1, ms=150); beside("g1", sx=-5); time.sleep(3); at = pos("host")[:3]; (a, na), (b, nb) = stacked("host", at), stacked("g1", at)
    need(len(na) > 3 and len(nb) > 3, "too few parts found"); two = {i: (a.get(i, 0), n) for i, n in b.items() if n > a.get(i, 0) and nb[i] > na.get(i, 0)}
    must(not two, "%d kinds of parts stand twice (pairs in his own game, on my screen): %s" % (len(two), list(two.items())[:5])); return "%d kinds of parts, stacked pairs in his own game %d, on my screen %d" % (len(nb), sum(a.values()), sum(b.values()))

def gun_sounds(g):
    m = M(g); n = m.i(var(g, "ds2coop::g_maker_kinds")); b = need(m.rd(var(g, "ds2coop::g_makers"), 76 * 256), "the sounds do not read"); o = {}
    for i in range(min(n, 256)):
        k = b[76 * i:76 * i + 56].split(b"\0")[0].decode("latin1")
        if "veh_weapon" in k: o[k] = struct.unpack_from("<5i", b, 76 * i + 56)
    return o
@check("the gun of his truck makes no sound on my screen that he does not hear himself", "TwinSound")
def truck_gun_sounds_once():
    driver(); pad("g1", ly=1, ms=150); beside("g1", sx=-5); time.sleep(3); silent = lambda: M("g1").i(var("g1", "ds2coop::g_twins_silent"))
    a, left = {g: gun_sounds(g) for g in G}, silent()
    for i in range(3): pad("host", lt=1, ms=1500); time.sleep(1.5)
    time.sleep(1); left = silent() - left; new = {g: {k: [y - x for x, y in zip(a[g].get(k, (0,) * 5), v)] for k, v in gun_sounds(g).items()} for g in G}
    made, his_own = sum(v[4] for v in new["g1"].values()), sum(sum(v) for v in new["host"].values()); need(made, "my copy of the gun made no sound of its own, there was nothing to keep silent: %s" % new); sent = sum(v[1] + v[2] for v in new["g1"].values())
    heard = max(0, made - left) + sent; must(heard <= his_own, "%d sounds of the gun are heard here, %d in his own game: %s" % (heard, his_own, new)); return "my copy made %d, all kept silent; his own game made %d, sent %d" % (made, his_own, sent)
@check("walking: his picture goes where he goes, without jumps, and they do not walk through each other")
def walk_smooth_and_solid():
    a = pos("host"); put("host", -426.6, -970, 204.5, 0); put("g1", -432, -970, 204.5, 0); time.sleep(4); need(dist(pos("host"), pos("g1")) > 3, "not placed"); rows = []; go = [1]
    def see():
        while go: rows.append((time.time(), pos("g1")[:3], his("host")[:3])); time.sleep(.03)
    th = threading.Thread(target=see); th.start(); pad("g1", ly=.6, ms=3000); time.sleep(1.5); go.clear(); th.join()
    lag = max(dist(r[1], r[2]) for r in rows); went = dist(rows[0][1], rows[-1][1]); need(went > 2, "he did not walk")
    jump = max(dist(a[2], b[2]) / max(b[0] - a[0], .03) for a, b in zip(rows, rows[1:])); must(lag < 1.5, "his picture is up to %.1f m from him" % lag); must(jump < 12, "his picture jumps: %.0f m/s" % jump)
    h = pos("host"); near = 9
    for i in range(5):
        p = pos("g1"); put("g1", h[0] - 1.6, h[1], h[2] + .2, 0, exact=True); time.sleep(1.2); pad("g1", ly=1, ms=900, wait=False); t = time.time()
        while time.time() - t < 1.2: near = min(near, math.dist(pos("g1")[:2], pos("host")[:2])); time.sleep(.03)
    must(near > .3, "they walk through each other (%.2f m)" % near); return "lag %.2f m, fastest %.1f m/s, nearest %.2f m" % (lag, jump, near)

def audit(g): m = M(g); a = var(g, "ds2coop::g_audit"); return [m.q(a + 8 * i) for i in range(4)]
def sums(g, i): m = M(g); b = m.rd(audit(g)[i], 2048); need(b, "no sums"); return {n: s for n, s in struct.iter_unpack("<II", b) if n}
def stir():
    for g in G: pad(g, ly=.6, ms=700, wait=False)
    time.sleep(1.5); pad("host", buttons="r1", ms=150); time.sleep(4)

@check("nothing shared is used twice (every parcel counted, both ways)", "Twice")
def nothing_applied_twice():
    a = {g: M(g).i(audit(g)[2]) for g in G}; u = {g: M(g).i(audit(g)[3]) for g in G}; stir(); b = {g: M(g).i(audit(g)[2]) for g in G}; n = {g: M(g).i(audit(g)[3]) for g in G}
    must(b == a, "parcels used twice: %s" % {g: b[g] - a[g] for g in G}); need(all(n[g] > u[g] for g in G), "nothing was sent %s %s" % (u, n)); return "%s parcels, none twice" % {g: n[g] - u[g] for g in G}

@check("the shared state has the same checksum on both PCs, parcel by parcel", "Sum")
def checksums_match():
    seen = 0; t = time.time()
    while time.time() - t < 12:
        stir()
        for g, o in (G, G[::-1]):
            there, here = sums(o, 1), sums(g, 0); both = [n for n in here if n in there]; bad = [n for n in both if here[n] != there[n]]; seen += len(both)
            must(not bad, "what %s told and what %s holds differ in %d of the last %d parcels, first at %s" % (g, o, len(bad), len(both), min(bad, default=0)))
    need(seen > 20, "only %d to compare" % seen); return "%d compared" % seen

@check("everything one world shows stands in the other one too (within 60 m of both)")
def nothing_one_sided():
    put("g1", *[a + b for a, b in zip(pos("host")[:3], (2, 0, .3))]); time.sleep(8); L = {}; mid = pos("host")[:3]
    def shown(g):
        m = M(g); out = {}
        for x in m.things(mid, 60).values():
            r = m.q(m.q(x[0] + 0xC8) + 0x30) if m.q(x[0] + 0xC8) else None; i = m.rd(r + 0x10, 4) if r else None
            if i and (int(x[3], 16) & 6) == 2: out[x[0]] = (i[::-1].hex(), x[2], x[1].split("@@")[0][4:])
        return list(out.values())
    def only(two):
        out = {}
        for g, o in (G, G[::-1]):
            rest = list(two[o]); out[g] = []
            for x in two[g]:
                c = [y for y in rest if y[0] == x[0] and dist(x[1], y[1]) < 1.5]
                if c: rest.remove(min(c, key=lambda y: dist(x[1], y[1])))
                else: out[g].append(x)
        return out
    STONE, OWN = "49334ba8", ("DSPlayerEntity", "DSPlayerAKukanEntity"); L = {g: shown(g) for g in G}; stones = {g: sum(x[0] == STONE for x in L[g]) for g in G}; must(max(stones.values()) <= VANILLA["stones"], "loose stones: %s, vanilla has %s" % (stones, VANILLA["stones"]))
    CRYSTAL = ("5fd0127f", "1d932896", "8f539304"); crystals = {g: sum(x[0] in CRYSTAL for x in L[g]) for g in G}
    L = {g: [x for x in L[g] if x[0] != STONE and x[0] not in CRYSTAL and x[2] not in OWN] for g in G}; n = only(L); need(min(map(len, L.values())) > 50, "too few things found")
    import collections; kinds = {g: collections.Counter("%s %s %d m" % (x[2], x[0], dist(x[1], mid) // 10 * 10) for x in n[g]).most_common(8) for g in G}
    must(not any(n.values()), "only in one world: %s of %s | %s" % ({g: len(n[g]) for g in G}, {g: len(L[g]) for g in G}, kinds)); return "%d things, all in both; green crystals, each game's own: %s" % (len(L["host"]), crystals)

import ep, facts2
def switches(g):
    m = M(g); gl = m.rd(m.base + 0x33FC0A8, 16); return facts2.bools(m, need(facts2.contexts(m)[0].get(gl), g + ": no table of switches"))
def order_begins(short=0x28):
    m = M("host"); o = next(x for x in ep.infos(m) if x["id"] & 0xffff == short); 
    if o["run"] != 10: order_ends(o["id"]); time.sleep(12); o = ep.find(M("host"), o["id"])
    need(o["run"] == 10, "order %X runs already and does not end" % short); before = {g: switches(g) for g in G}
    need(ep.start("host", m, o), "the game did not take the order"); need(until(lambda: ep.find(M("host"), o["id"])["run"] == 20, 10), "order %X did not start" % short); time.sleep(6); now = switches("host")
    moved = {i: v[0] for i, v in now.items() if v[1] & 1 and v[0] != before["host"].get(i, (0,))[0]}; need(moved, "the order moved only %d switches" % len(moved)); return o["id"], moved, before
def order_ends(k): ep.done("host", M("host"), ep.find(M("host"), k)); time.sleep(3)
def unlike(want, have): return [facts2.guid(i)[:8] for i, v in want.items() if have.get(i, (0,))[0] != v]
def things_by(mid, g, far=400, hidden=False, who=False):
    m = M(g); out = []
    for x in m.things(mid, far).values():
        r = m.q(m.q(x[0] + 0xC8) + 0x30) if m.q(x[0] + 0xC8) else None; i = m.rd(r + 0x10, 4) if r else None
        if i and (hidden or (int(x[3], 16) & 6) == 2) and i[::-1].hex() != "49334ba8": out.append((i[::-1].hex(), x[2]) + ((x[0],) if who else ()))
    return out
@check("what the host's order brings into the world is there for both, and gone again when the host is gone", "HostFacts")
def order_things_for_both():
    for at in ((-600, -1150, 281), (-395, -969, 203.5)):
        for i, g in enumerate(G): put(g, at[0] + 2 * i, at[1], at[2], 0)
        time.sleep(8)
    mid = pos("host")[:3]; a = {x[2] for x in things_by(mid, "host", hidden=True, who=True)}; k, moved, before = order_begins(0x32)
    try:
        bad = unlike(moved, switches("g1")); must(not bad, "%d of the %d switches that the order moved are not so at the guest: %s" % (len(bad), len(moved), bad[:8]))
        near_ = [pos(g)[:3] for g in G]; seen_ = {g: {} for g in G}; end = time.time() + 32
        while time.time() < end:
            for g in G:
                for n, p, e in things_by(mid, g, who=True):
                    if min(dist(p, q) for q in near_) > 6: seen_[g].setdefault((e, n), []).append(p)
            time.sleep(.2)
        new = [(n, p[0]) for (e, n), p in seen_["host"].items() if e not in a and len(p) > 2 and max(dist(p[0], q) for q in p) < .3]; need(new, "the order brought nothing new into the host's world")
        his_ = [(n, p[0]) for (e, n), p in seen_["g1"].items()]; lost_ = [(n, [round(v) for v in p]) for n, p in new if not any(n == n2 and dist(p, q) < 1.5 for n2, q in his_)]; must(not lost_, "%d of %d new things are not at the guest: %s" % (len(lost_), len(new), lost_[:5]))
        need(run_step({"kill": "host"}), "the host's game could not be ended"); own = {i: before["g1"].get(i, (0,))[0] for i in moved}
        must(until(lambda: phase("g1") != "world" or not unlike(own, switches("g1")), 25), "the host is gone, and the guest's own switches did not come back: %s" % unlike(own, switches("g1"))[:8]); return "%d switches, %d new things, all at both; his own are back without the host" % (len(moved), len(new))
    finally: back("host", *(("g1",) if phase("g1") != "world" else ())); order_ends(k)
def loaded_with(g):
    m = M(g); raw = m.rd(var(g, "ds2coop::g_host_facts") + 8 + 2 * 256 * 40, 16384 * 32); return {raw[i:i + 16]: raw[i + 24] for i in range(0, len(raw), 32) if raw[i + 25]}
@check("nothing of the host's order gets into the guest's save", "FactSave")
def order_not_in_his_save():
    first = loaded_with("g1"); need(len(first) > 4000, "only %d switches seen" % len(first)); k, moved, before = order_begins(); differ = {i: first.get(i, 0) for i in moved if moved[i] != first.get(i, 0)}; need(differ, "his save has them as the order does")
    must(until(lambda: not unlike(moved, switches("g1")), 10), "the guest never got them"); a = var("g1", "ds2coop::g_host_facts"); n = M("g1").i(a); ends("g1", "disconnects"); need(until(lambda: phase("g1") == "title", 40), "Disconnect did not bring him to the title screen")
    need(M("g1").i(a) > n, "nothing was written into his save on the way out"); back("g1"); need(until(lambda: len(loaded_with("g1")) > 4000, 20), "his switches were not looked at after the load"); time.sleep(2); now = loaded_with("g1"); bad = [facts2.guid(i)[:8] for i in differ if now.get(i, 0) != differ[i]]; order_ends(k)
    must(not bad, "%d of %d switches of the host's order came out of the guest's own save: %s" % (len(bad), len(differ), bad[:8])); return "%d switches lent, his save has his own" % len(differ)
def looks(g, *presses, rx=0.0, ms=0):
    L = lambda t, more="", **w: (pad(g, buttons="lb" + more, ms=t + 400, wait=False, **w), time.sleep(t / 1000))
    L(900)
    if ms: L(ms, rx=rx)
    for b in presses: L(700); L(150, "+" + b)
    L(900); time.sleep(1.5)
def own_marks(g): return sorted((x["set"], x["point"], x["number"], tuple(x["at"])) for x in marks.own(g))
def his_marks(g): import hismarks; return hismarks.his(g)
@check("a marker or route one of us sets stands for the other one too, in the world and on the map, and goes when it goes; neither gets into the other's save", "Marks")
def markers_both_ways():
    for a, b, turn in (("host", "g1", 0.9), ("g1", "host", -0.9)):
        awake(a); awake(b); mine, before = own_marks(b), own_marks(a)
        looks(a, "x", rx=turn, ms=450)
        put = [x for x in own_marks(a) if x not in before]; need(put, "%s pressed X in the first-person view and his game set no marker" % a)
        t = time.time(); same = lambda: [x for x in own_marks(a) if x[3] not in [tuple(y[3]) for y in his_marks(b)["has"]]]
        ok = until(lambda: not same(), 5); print("     %s set %s, the other game had it after %.1f s" % (a, ["%s%d" % (x[0], x[2]) for x in put], time.time() - t))
        must(ok, "%s set a marker at %s, the other game does not have it" % (a, [x[3] for x in put]))
        h = his_marks(b); must([(x[0], x[1], x[2]) for x in h["has"]] == [x[:3] for x in own_marks(a)], "other letters or numbers than his: %s, his are %s" % (h["has"], own_marks(a)))
        must(until(lambda: his_marks(b)["in_world"] > 0, 3), "it does not stand in the other one's world")
        if len([x for x in own_marks(a) if x[0] == put[0][0]]) > 1: must(until(lambda: his_marks(b)["routes"] > 0, 3), "a route of his, and no light arrows in the other one's world")
        ask(b, "type 9 120"); need(until(lambda: "b49" in state(b)["bits"], 6), "%s's map does not open" % b); time.sleep(2)
        seen = his_marks(b)["on_map"]; pad(b, buttons="b", ms=120); need(until(lambda: "b49" not in state(b)["bits"], 6), "%s's map does not close" % b)
        must(seen >= len(put), "%d of his are on the other one's map, he set %d" % (seen, len(put)))
        must(own_marks(b) == mine, "his marker got into the other one's own list, which is saved: %s" % own_marks(b))
        looks(a, "x")
        left = own_marks(a); need(len(left) < len(before) + len(put), "%s's marker did not go by X on it" % a)
        must(until(lambda: len(his_marks(b)["has"]) == len(left), 5), "%s took a marker away, the other game still has %s" % (a, his_marks(b)["has"]))

import likes
def record(g, v): i = M(g).i(v + 0x1074); return next((r for r in likes.table(g) if r["id"] == i), None) if i else None
def ride_at(g, at, r=3.0): return next((x[0] for x in M(g).things((at[0], at[1], at[2] if len(at) > 2 else 200.4), 30).values() if "DSVehicle" in M(g).cls(x[0]) and (int(x[3], 16) & 6) == 2 and math.dist(x[2][:2], at[:2]) < r), None)
def porters_boards(g): return [x for x in M(g).things((-420, -970, 204), 400).values() if "Coffin" in M(g).cls(x[0]) and M(g).i(x[0] + 0x498) == 2]
def same_boards():
    m, n = M("host"), M("g1"); theirs = {n.i(y[0] + 0x1074): y for y in porters_boards("g1")}; out = []
    for x in porters_boards("host"):
        y = theirs.get(m.i(x[0] + 0x1074))
        if y and math.dist(x[2], y[2]) < .04 and (int(x[3], 16) & 6) == 2 and (int(y[3], 16) & 6) == 2: out.append((x[0], y[0], x[2]))
    return sorted(out, key=lambda b: math.dist(b[2], pos("host")[:3]))
def boards_at(g, at, r=3.0): return [x[0] for x in M(g).things((at[0], at[1], at[2]), 30).values() if "Coffin" in M(g).cls(x[0]) and (int(x[3], 16) & 6) == 2 and math.dist(x[2][:2], at[:2]) < r]
def ride_place(g, v): return f64(g, v + 0xE8, 3)
def onto(g, v):
    for dx, dy in ((-2.2, 0), (2.2, 0), (0, 2.2), (0, -2.2)) * 2:
        x, y, z = ride_place(g, v); put(g, x + dx, y + dy, z + .5, math.atan2(-dy, -dx)); time.sleep(1.5); pad(g, buttons="x", ms=200); time.sleep(3)
        if inn(g) == v: return True
        if inn(g): off(g); time.sleep(1)
    return False

@check("another porter's vehicle that the host has moved has the same like count at the guest, and can be liked there", "RideLikes")
def his_vehicle_can_be_liked():
    awake("host"); awake("g1"); still_ = same_boards(); need(still_, "no board of another porter that nobody has moved yet: this needs fresh games")
    hv, gv, p = still_[0]
    for dx, dy in ((-2.2, 0), (2.2, 0), (0, 2.2), (0, -2.2)):
        p = ride_place("host", hv)
        for g, d in (("host", 1), ("g1", -1)): put(g, p[0] + d * dx, p[1] + d * dy, p[2] + .5, math.atan2(-d * dy, -d * dx))
        time.sleep(1.5); [pad(g, buttons="x", ms=200, wait=False) for g in G]; time.sleep(3.5)
        if inn("host") == hv and inn("g1") == gv: break
        for g in G:
            if inn(g): need(off(g), g + " does not get off again")
        time.sleep(4)
    need(inn("host") == hv and inn("g1") == gv, "the two do not get onto their own one of the same board at once, from any of four sides")
    pad("host", ly=1, rt=1, ms=1800, wait=False); pad("g1", ly=-1, lt=1, ms=1800); time.sleep(4)
    must(inn("host") == hv and inn("g1") == gv, "one of them was thrown off his own board while both drive"); need(off("host") and off("g1"), "they do not get off"); time.sleep(3)
    b = min((x for x in porters_boards("host") if math.dist(x[2], pos("host")[:3]) < 12), key=lambda x: math.dist(x[2], pos("host")[:3]), default=None); need(b and b[0] == hv, "the host does not stand beside the board he drove")
    need(math.dist(ride_place("g1", gv)[:2], b[2][:2]) > 5, "the two boards did not come apart"); need(M("g1").i(gv + 0x498) == 2, "the guest's own board is not his any more")
    there = lambda: ride_at("g1", b[2]); need(until(lambda: there() and M("g1").i(there() + 0x498) == 4, 15), "the guest has no copy of it"); real = record("host", b[0]); need(real, "the real one has no like record")
    must(until(lambda: record("g1", there()), 5), "the guest's copy cannot be liked: the game has no like record for it"); mine = record("g1", there())
    must(mine["type"] == real["type"], "another kind of thing for likes: %d, the real one %d" % (mine["type"], real["type"])); shown = lambda g, v: (lambda r: r["total"] + r["given"] + r["c10"])(record(g, v)); must(until(lambda: shown("g1", there()) == shown("host", b[0]), 5), "%d likes at the guest, %d on the real one" % (shown("g1", there()), shown("host", b[0])))
    awake("g1"); got = M("host").i(var("host", "ds2coop::g_ride_likes") + 8); x, y, z = b[2][:3]
    for dx, dy in ((-2.0, 0), (2.0, 0), (0, 2.0), (0, -2.0)):
        put("g1", x + dx, y + dy, z + .6, math.atan2(-dy, -dx)); time.sleep(2)
        for i in range(3): pad("g1", buttons="back", ms=120); time.sleep(.5)
        if until(lambda: M("host").i(var("host", "ds2coop::g_ride_likes") + 8) > got, 6): break
    n = M("host").i(var("host", "ds2coop::g_ride_likes") + 8) - got; must(n > 0, "he pressed Like at it from four sides and the host's game heard of none"); return "%d likes on it at both, %d given by the guest were heard" % (shown("host", b[0]), n)

@check("a vehicle of another porter that stands in both worlds is there once for both when one of them has driven it away, and the other one's own stands at its old place again when they part", "RideTwin")
def same_vehicle_is_there_once():
    for g in G: awake(g)
    need(len(same_boards()) > 1, "fewer than two boards of other porters that nobody has moved yet: this needs fresh games"); for_log = {g: len(log(g)) for g in G}; moved = []
    had = {g: {x[0] for x in porters_boards(g)} for g in G}
    need(all(sum(1 for x in M(g).things((-420, -970, 204), 400).values() if "Coffin" in M(g).cls(x[0])) < 14 for g in G), "a game is full of boards: a second one could not show")
    try:
        for who, other in (("host", "g1"), ("g1", "host")):
            hv, gv, p = next((b for b in same_boards() if b[0] not in [m[0] for m in moved]), (0, 0, None)); need(p, "the second board does not stand on one spot any more"); mine, his_one = (hv, gv) if who == "host" else (gv, hv)
            need(all(len(boards_at(g, p)) == 1 for g in G), "another board stands right beside it"); put(other, p[0] + 9, p[1] + 9, p[2] + 1); put(who, p[0] - 2.4, p[1], p[2] + .8, 0); time.sleep(3)
            need(onto(who, mine), "%s does not get onto the board from any of four sides" % who)
            for i in range(5):
                if dist(pos(who)[:2] + [0], p[:2] + (0,)) > 10: break
                pad(who, ms=1500, **(dict(ly=1, rt=1) if i < 3 else dict(ly=-1, lt=1))); time.sleep(.5)
            need(until(lambda: still(who), 10), "the board does not come to a stand"); need(off(who), "%s does not get off" % who); q = ride_place(who, mine); need(math.dist(q[:2], p[:2]) > 8, "%s did not get it away from its place: %.1f m" % (who, math.dist(q[:2], p[:2])))
            once = lambda: all(len(boards_at(g, q)) == 1 and not boards_at(g, p) for g in G)
            until(once, 12); time.sleep(3)
            must(once(), "%s drove it off. Boards at the new place and at the old one: %s" % (who, {g: (len(boards_at(g, q)), len(boards_at(g, p))) for g in G}))
            must(boards_at(other, q) == [his_one] and M(other).i(his_one + 0x498) == 2, "what stands there for %s is not his own one" % other)
            for g in G: lost = had[g] - {x[0] for x in porters_boards(g)}; must(not lost, "%s: %d boards of other porters are gone from his world" % (g, len(lost)))
            moved.append((hv, gv, p, q))
        disconnects("g1"); need(until(lambda: phase("g1") in ("title", "gone"), 90, .5), "the guest does not get to the title screen")
        back_ = until(lambda: since("g1", for_log["g1"], "stands at its own place again"), 10); must(back_, "the guest's own board did not get its place back before his game saved: %s" % [l[-120:] for l in since("g1", for_log["g1"], "stays where it was left")][-3:])
        must(since("g1", for_log["g1"], "disconnect: SAVED"), "his game did not save on the way out")
        hv, gv, p, q = moved[1]; must(until(lambda: math.dist(ride_place("host", hv), p) < 1.0, 60, .5), "the guest is gone, and the host's own board is not at its place again: %.1f m off" % math.dist(ride_place("host", hv), p))
        hv, gv, p, q = moved[0]; must(math.dist(ride_place("host", hv), q) < 1.0, "the board that the host drove himself was moved: %.1f m" % math.dist(ride_place("host", hv), q))
        lost = had["host"] - {x[0] for x in porters_boards("host")}; must(not lost, "the host: %d boards of other porters are gone from his world" % len(lost))
        return "each drove one off, it stood once for both; both that only went along are at their own places again"
    finally:
        if phase("g1") != "world": back("g1")

STORY_AT, STORM = (1122.9, 1660.8, 126.0), "5183B4E0"
def scenes_of(g):
    import sceneruns; m, r = sceneruns.runs(g); out = {}
    for (at, i), p in r.items():
        b = m.rd(p, 0x4A0) if at == 0xE0 else None
        if b and struct.unpack_from("<Q", b, 0x408)[0]: out[i] = (b[0x419], b[0x494], struct.unpack_from("<d", b, 0x20)[0], struct.unpack_from("<d", b, 0x28)[0])
    return out
def scenes_unlike(near=450):
    S = {g: scenes_of(g) for g in G}; at = [pos(g)[:2] for g in G]; out = []
    for i, a in S["host"].items():
        b = S["g1"].get(i); name = facts2.guid(i)[:8]
        if (name == STORM or min(math.hypot(a[2] - p[0], a[3] - p[1]) for p in at) < near) and (not b or a[:2] != b[:2]): out.append((name, a[:2], b and b[:2]))
    return out
def settled(g, sec=20):
    a, t, e = switches(g), time.time(), time.time() + 90
    while time.time() - t < sec:
        need(time.time() < e, "%s: his story switches do not come to rest by themselves" % g); time.sleep(1); b = switches(g)
        if any(v[0] != b.get(i, (0,))[0] for i, v in a.items()): t = time.time()
        a = b
    return a
def travel(at):
    for g, d in (("host", 0), ("g1", 3)):
        for _ in range(5):
            put(g, at[0] + d, at[1], at[2], 0); time.sleep(4)
            if math.dist(pos(g)[:2], at[:2]) < 15: break
        need(math.dist(pos(g)[:2], at[:2]) < 15, g + " did not get to the place")
@check("the sandstorm and the facilities of the host's world are the same for a guest further in the story, his own story stays as it is, and all is his own again when the host is gone", "HostScenes", rig="story")
def host_scenes_for_both():
    import core; was = core._broken_now[0]; travel(STORY_AT); broken("HostScenes"); time.sleep(8); own = scenes_of("g1"); mine = settled("g1"); alone = scenes_unlike(); need(any(n == STORM for n, *_ in alone) and len(alone) > 1, "the two worlds do not differ by themselves here: %s" % alone)
    broken(was); must(until(lambda: not scenes_unlike(), 25, .5), "%d scenes are not as at the host: %s" % (len(scenes_unlike()), scenes_unlike()[:8])); st = next(v for i, v in scenes_of("g1").items() if facts2.guid(i).startswith(STORM)); need(st[0] == 1, "the host has no sandstorm"); must(st[1] == 1, "the sandstorm does not run at the guest")
    time.sleep(10); now = switches("g1"); moved = [facts2.guid(i)[:8] for i, v in now.items() if v[0] != mine.get(i, (0,))[0]]; must(not moved, "%d of the guest's story switches moved with it: %s" % (len(moved), moved[:8])); must(not scenes_unlike(), "they came apart again: %s" % scenes_unlike()[:8])
    need(run_step({"kill": "host"}), "the host's game could not be ended")
    differ = lambda: [facts2.guid(i)[:8] for i, v in scenes_of("g1").items() if v[0] != own[i][0]]
    try: must(until(lambda: phase("g1") == "world" and not differ(), 25, .5), "the host is gone, and %d scenes are not the guest's own again: %s" % (len(differ()), differ()[:8]))
    finally: back("host", *(("g1",) if phase("g1") != "world" else ()))
    return "%d scenes differed by themselves, the same for both with the mod, his own again after" % len(alone)

@check("no feature of the mod broke or switched itself off")
def no_faults():
    bad = [g + ": " + l[24:170] for g in G for l in log(g) if "FAULT" in l and "| parts" not in l]; must(not bad, "%d lines: %s" % (len(bad), bad[:2])); return "both logs clean"

@check("the picture runs without long stops, and nobody jumps, over the whole run")
def frames_over_the_run():
    r = [x for x in W.rows if all(g in x for g in G)]; need(len(r) > 100, "watched too short"); bad = {g: sum(x[g]["game_state"]["frame_max_ms"] > 250 for x in r) for g in G}
    must(max(bad.values()) < len(r) * .01, "stops over a quarter second: %s of %d looks" % (bad, len(r))); return "%d looks, long stops %s" % (len(r), bad)

def unhurt():
    for g in G:
        m = M(g); a = m.q(m.base + 0x623E9C8); need(a, "%s: no place for his health" % g)
        if m.i(a + 0x2264F8) <= 0: ask(g, "write 0x%x %s" % (a + 0x2264F8, struct.pack("<i", 1).hex()))
def camp(g, off):
    import mechwake as MW; m = M(g); n = 0
    for k, v in MW.post_facts(g).items():
        if k: ask(g, "call 0x14229C080 0x%x 0x%x 0x%x %d 0" % (m.q(m.base + 0x62473C8), m.base + 0x33FC0A8, v[0] + 0x10, off)); n += 1
    return n
def machines(metres=250):
    import enemies_compare as EC; rows = EC.look(STORY_AT, metres, [33, 34, 35, 36, 37]); return rows, [sum(1 for r in rows if r[i] and r[i]["here"] == "there") for i in (0, 1)]
@check("a camp of Ghost Mechs that only the host's story has: the same soldiers stand in both games, at the same places, and are away in both again", "MechCamps", rig="story")
def mech_camp_for_both():
    travel(STORY_AT); unhurt(); rows, n = machines(); need(n == [0, 0], "somebody stands there already: %s" % n); need(camp("host", 0), "no camp near here")
    try:
        need(until(lambda: machines()[1][0] >= 10, 20, .5), "the host's camp does not wake up"); must(until(lambda: machines()[1][1] >= machines()[1][0] - 1, 12, .5), "of the host's %d soldiers %d stand at the guest" % tuple(machines()[1]))
        again, worst, looks, t = {}, {}, 0, time.time()
        while time.time() - t < 40:
            unhurt(); rows, n = machines(); looks += 1
            for a, b, how, bad in rows:
                k = (a or b)["guid"]; again[k] = again.get(k, 0) + 1 if bad else 0; worst[k] = max(worst.get(k, 0), again[k])
                must(again[k] < 6, "%s %s differs for 12 s: %s, %s" % ((a or b)["what"], k[:8], bad, [r and (r["state"], r["here"], [round(v) for v in r["at"]]) for r in (a, b)]))
            time.sleep(2)
    finally: camp("host", 1)
    must(until(lambda: machines()[1] == [0, 0], 25, .5), "put away again at the host: there are still %s" % machines()[1]); return "%d soldiers, %d looks, nobody different for longer than %d s" % (n[0], looks, 2 * max(worst.values()))

def shots_heard(a, w, metres, spot, n=3):
    from earhear import Ear; import numpy as np
    for _ in range(3):
        put(w, spot[0] - metres, spot[1], spot[2] + 3); time.sleep(3); awake(w); r = math.dist(pos(a)[:3], pos(w)[:3])
        if abs(r - metres) < metres * .4 + 4: break
    else: need(False, "%s does not get to %d m from him: %.0f" % (w, metres, r))
    def top(do):
        e = Ear(w).start(); do(); time.sleep(1.2); return float(np.sort(e.stop())[-5])
    import measure_fade as F
    q = top(lambda: None); l = []
    for _ in range(n): l.append(top(lambda: F.fire(a))); time.sleep(.5)
    return q, sorted(l)[n // 2], r
def gun_in_hand(g):
    import measure_fade as F
    for i in (0, 2, 1, 3, 0, 0):
        t0 = F_ears(g); a = math.radians(45 * i); F.equip(g, math.sin(a), math.cos(a), 0); time.sleep(1.2); F.fire(g); time.sleep(1)
        got = any(re.search("_shot|_fire", e["name"]) and "oneshot" not in e["name"] for e in F_EARS[g].since(t0))
        if got: return True
    return False
F_EARS = {}
def F_ears(g):
    import measure_fade as F
    if g not in F_EARS or F_EARS[g].off or not F_EARS[g].is_alive(): F_EARS[g] = F.Ears(g); F_EARS[g].start(); time.sleep(.6)
    return time.time()
@check("the other player's gun gets quieter with the distance, and far away it is not heard at all", "ShortLevel", rig="story")
def his_gun_gets_quieter():
    spot = (1060, 1661, 128); said = []
    for a, w in (("host", "g1"), ("g1", "host")):
        for g in G: pad(g, buttons="b", ms=150)
        for _ in range(3):
            put(a, *spot); time.sleep(4); awake(a)
            if math.dist(pos(a)[:2], spot[:2]) < 9: break
        try:
            need(gun_in_hand(a), "%s has no gun that shoots" % a); at = pos(a)[:3]
            quiet, near, r1 = shots_heard(a, w, 12, at); need(near > quiet + 6, "%s does not hear him shoot at %.0f m: %.0f dB, without him %.0f" % (w, r1, near, quiet))
            hush, far, r2 = shots_heard(a, w, 50, at); said.append("%s hears %s: %.0f dB at %.0f m, %.0f at %.0f m (without him %.0f)" % (w, a, near, r1, far, r2, hush))
            must(far < near - 7, "as loud as if he stood here: " + said[-1])
        finally:
            if a in F_EARS: F_EARS[a].off = True
    return "; ".join(said)

@check("in a fight a mech soldier lets a dog or a drone off his back: it is there for both, and gone for both", "Reinforce", rig="story")
def reinforcements_for_both():
    travel(STORY_AT); unhurt(); rows, n = machines(); need(n == [0, 0], "somebody stands there already: %s" % n); need(camp("host", 0), "no camp near here")
    small = lambda: [r for r in machines()[0] if (r[0] or r[1])["k"] in (35, 36)]; seen, alone, t, shot = set(), {}, time.time(), 0
    try:
        need(until(lambda: machines()[1][0] >= 10, 20, .5), "the host's camp does not wake up")
        while time.time() - t < 150 and not (seen and time.time() - first > 30):
            unhurt()
            if time.time() - shot > 6: F_ears("host"); import measure_fade as F; F.fire("host"); shot = time.time()
            for a, b, how, bad in small():
                k = (a or b)["guid"]; there = [bool(r and r["here"] == "there") for r in (a, b)]
                if not any(there): continue
                if not seen: first = time.time()
                seen.add((a or b)["what"] + " " + k[:8])
                if all(there): alone.pop(k, None); continue
                since = alone.setdefault(k, time.time()); must(time.time() - since < 15, "%s %s is there for 15 s in one game only: %s" % ((a or b)["what"], k[:8], there))
            time.sleep(1)
        need(seen, "in 150 s nobody let one go")
    finally:
        camp("host", 1)
        if "host" in F_EARS: F_EARS["host"].off = True
    return "%s: both had them" % ", ".join(sorted(seen))

@check("a mech soldier the host breaks and leaves, while the guest is far away, is broken for the guest too when he comes", rig="story")
def broken_while_away():
    a = sys.argv[:]; import mechhit as MH; sys.argv = a
    travel(STORY_AT); unhurt(); rows, n = machines(); need(n == [0, 0], "somebody stands there already: %s" % n)
    put("g1", STORY_AT[0] - 420, STORY_AT[1], STORY_AT[2] + 30); time.sleep(3); need(camp("host", 0), "no camp near here")
    of = lambda g, k: next((r[G.index(g)] for r in machines()[0] if r[G.index(g)] and r[G.index(g)]["guid"] == k), None)
    try:
        need(until(lambda: machines()[1][0] >= 10, 20, .5), "the host's camp does not wake up"); unhurt()
        up = [r[0] for r in machines()[0] if r[0] and r[0]["k"] == 33 and r[0]["here"] == "there" and r[0]["state"] == "up"]; need(up, "nobody is up"); k = up[0]["guid"]
        MH.MM["host"] = MH.Mem("host"); MH.hit("host", k, MH.info("host", k)[1] * 2.0); need(until(lambda: (of("host", k) or {}).get("state") == "dead", 8, .5), "he does not break: %s" % (of("host", k) or {}).get("state"))
        time.sleep(4); put("host", STORY_AT[0], STORY_AT[1] - 450, STORY_AT[2] + 40); time.sleep(6); put("g1", STORY_AT[0] - 12, STORY_AT[1] + 6, STORY_AT[2] + 2); awake("g1"); t = time.time(); seen = None
        while time.time() - t < 40:
            unhurt(); r = of("g1", k); seen = r and (r["state"], r["here"])
            if time.time() - t > 25: need(machines()[1][1] >= 8, "no camp at the guest"); must(not r or r["here"] != "there" or r["state"] == "dead", "broken at the host, and at the guest he is %s" % (seen,))
            time.sleep(1)
    finally: camp("host", 1)
    return "%s: at the guest %s" % (k[:8], seen or "gone")

MULES = (-370.0, -590.0, 225.0)
def mules(metres=120):
    import enemies_compare as EC; return [r for r in EC.look(MULES, metres, [1]) if r[0] and r[1]]
@check("a man of a MULE camp whom the host kills stays down for the guest too, and does not get up again")
def dead_stays_down():
    import hit as HIT; travel(MULES); unhurt()
    need(until(lambda: [r for r in mules() if all(r[i]["state"] == "up" and r[i]["here"] == "there" for i in (0, 1))], 30, .5), "nobody of the camp is up in both games")
    r = next(r for r in mules() if all(r[i]["state"] == "up" and r[i]["here"] == "there" for i in (0, 1))); k = r[0]["guid"]; m = HIT.Mem("host")
    e = next((e for e in HIT.bodies(m, 1) if m.rd(e + 0x288, 16).hex() == k), 0); need(e, "his body is not found"); was = HIT.bodies; HIT.bodies = lambda M, kind: [e]
    try: HIT.hit("host", 1, 1e5, sort=3)
    finally: HIT.bodies = was
    of = lambda i: next((r[i] for r in mules(200) if r[0]["guid"] == k), None); st = lambda i: (of(i) or {}).get("state", "gone").split(",")[0]
    need(until(lambda: st(0) == "dead", 10, .3), "the host's hit does not kill him: %s" % st(0)); must(until(lambda: st(1) in ("lies", "dead"), 25, .3), "25 s later he does not lie at the guest: %s" % st(1)); seen = {}; t = time.time()
    while time.time() - t < 100:
        unhurt(); s = st(1); seen[s] = seen.get(s, 0) + 1; must(s not in ("up", "stumbles"), "%.0f s after his death he gets up again at the guest" % (time.time() - t)); time.sleep(1)
    return "%s: 100 s long at the guest %s" % (k[:8], seen)
