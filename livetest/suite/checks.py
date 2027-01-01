from core import *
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
    L = {g: [x for x in L[g] if x[0] != STONE and x[2] not in OWN] for g in G}; n = only(L); need(min(map(len, L.values())) > 50, "too few things found")
    import collections; kinds = {g: collections.Counter("%s %s %d m" % (x[2], x[0], dist(x[1], mid) // 10 * 10) for x in n[g]).most_common(8) for g in G}
    must(not any(n.values()), "only in one world: %s of %s | %s" % ({g: len(n[g]) for g in G}, {g: len(L[g]) for g in G}, kinds)); return "%d things, all in both" % len(L["host"])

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
@check("another porter's vehicle that the host has moved has the same like count at the guest, and can be liked there", "RideLikes")
def his_vehicle_can_be_liked():
    awake("host"); m, n = M("host"), M("g1"); boards = lambda g: [x for x in M(g).things((-420, -970, 204), 400).values() if "Coffin" in M(g).cls(x[0]) and M(g).i(x[0] + 0x498) == 2]
    at_g1 = {n.i(y[0] + 0x1074): y[2] for y in boards("g1")}; still_ = [x for x in boards("host") if math.dist(x[2], at_g1.get(m.i(x[0] + 0x1074), (0, 0, 9e9))) < .1]; need(still_, "no board of another porter that nobody has moved yet: this needs fresh games")
    p = min(still_, key=lambda x: math.dist(x[2], pos("host")[:3]))[2]; put("host", p[0] - 2.4, p[1], p[2] + .8, 0); time.sleep(1.5); need(get_on("host", 3, 5), "the host does not get onto the board from any of four sides"); pad("host", ly=1, rt=1, ms=1200); time.sleep(2.5); need(off("host"), "he does not get off"); time.sleep(3)
    b = min((x for x in boards("host") if math.dist(x[2], pos("host")[:3]) < 12), key=lambda x: math.dist(x[2], pos("host")[:3]), default=None); need(b, "no board of another porter beside the host")
    there = lambda: ride_at("g1", b[2]); need(until(lambda: there() and M("g1").i(there() + 0x498) == 4, 10), "the guest has no copy of it"); real = record("host", b[0]); need(real, "the real one has no like record")
    must(until(lambda: record("g1", there()), 5), "the guest's copy cannot be liked: the game has no like record for it"); mine = record("g1", there())
    must(mine["type"] == real["type"], "another kind of thing for likes: %d, the real one %d" % (mine["type"], real["type"])); shown = lambda g, v: (lambda r: r["total"] + r["given"] + r["c10"])(record(g, v)); must(until(lambda: shown("g1", there()) == shown("host", b[0]), 5), "%d likes at the guest, %d on the real one" % (shown("g1", there()), shown("host", b[0])))
    awake("g1"); got = M("host").i(var("host", "ds2coop::g_ride_likes") + 8); x, y, z = b[2][:3]
    for dx, dy in ((-2.0, 0), (2.0, 0), (0, 2.0), (0, -2.0)):
        put("g1", x + dx, y + dy, z + .6, math.atan2(-dy, -dx)); time.sleep(2)
        for i in range(3): pad("g1", buttons="back", ms=120); time.sleep(.5)
        if until(lambda: M("host").i(var("host", "ds2coop::g_ride_likes") + 8) > got, 6): break
    n = M("host").i(var("host", "ds2coop::g_ride_likes") + 8) - got; must(n > 0, "he pressed Like at it from four sides and the host's game heard of none"); return "%d likes on it at both, %d given by the guest were heard" % (shown("host", b[0]), n)

@check("no feature of the mod broke or switched itself off")
def no_faults():
    bad = [g + ": " + l[24:170] for g in G for l in log(g) if "FAULT" in l and "| parts" not in l]; must(not bad, "%d lines: %s" % (len(bad), bad[:2])); return "both logs clean"

@check("the picture runs without long stops, and nobody jumps, over the whole run")
def frames_over_the_run():
    r = [x for x in W.rows if all(g in x for g in G)]; need(len(r) > 100, "watched too short"); bad = {g: sum(x[g]["game_state"]["frame_max_ms"] > 250 for x in r) for g in G}
    must(max(bad.values()) < len(r) * .01, "stops over a quarter second: %s of %d looks" % (bad, len(r))); return "%d looks, long stops %s" % (len(r), bad)
