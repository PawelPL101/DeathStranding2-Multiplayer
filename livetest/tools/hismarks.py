import sys; A = sys.argv[1:]; sys.argv = ["x"]
from t import *
import marks, modvar, struct
def his(g):
    m = marks.Mem(g); a = modvar.addr(m, "ds2coop::g_his_marks"); w = struct.unpack("<4i", m.rd(a, 16)); n = max(0, min(100, w[2])); raw = m.rd(a + 16, 16 * 100)
    return dict(on_map=w[0], in_world=w[1], count=n, routes=w[3], has=[("ABCDE"[raw[i * 16 + 12]], raw[i * 16 + 13], raw[i * 16 + 14], [round(v, 1) for v in struct.unpack_from("<3f", raw, i * 16)]) for i in range(n)])
if __name__ == "__main__":
    for g in ("host", "g1"): print(g, "own", [(x["set"], x["point"], x["number"], x["at"]) for x in marks.own(g)], "| his", his(g))
