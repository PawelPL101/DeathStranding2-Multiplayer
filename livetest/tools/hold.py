from play import *
def hold(places,sec=12):
    t=time.time()
    while time.time()-t<sec:
        for g,(x,y,z) in places.items():
            try: put(g,x,y,z)
            except KeyError: time.sleep(1)
        time.sleep(.7)
    for i in range(40):
        try:
            if all(ask(g,'status')['game_state']['phase'] in('world','dead') for g in places): break
        except KeyError: pass
        time.sleep(1)
    time.sleep(2.5)
    return {g:[round(v,1) for v in pos(g)[:3]] for g in places}
