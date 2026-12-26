static bool RingShows(float z, float high) {
    auto cut = [](float v) { return v < 0 ? 0.0f : v > 1 ? 1.0f : v; };
    const float shown = cut((cut(z / high) - 1) * -8.696f);
    return 1 - 0.5001f * cut((shown - 0.7f) * -3.3333f) >= 0.5f;
}

struct MarkList {
    alignas(16) BYTE rep[0x80], first[0x60], box[0x20], second[0x200], part[2][0x50];
};
static MarkList g_m_mine, g_m_his;
static alignas(16) BYTE g_m_none[0x100];
static BYTE* MNone() { return g_m_none; }
static void MBuild(MarkList* m, BYTE* e, uint32_t mark) {
    memset(static_cast<void*>(m), 0, sizeof(*m));
    const uint16_t two = 2;
    const int child = 0x3C;
    Put(e, 0x70, U(m->rep)), Put(m->rep, 0x40, U(m->first));
    BYTE *jump = m->first + 0x20, *group = m->second + 0x20, *leaf = group + 0x14 + child;
    Put(jump, 0, U(m->box)), jump[0xA] = 8, Put(m->box, 0, U(m->second));
    group[0xA] = 3, memcpy(group + 8, &two, 2), memcpy(group + 0x14, &child, 4);
    leaf[0xA] = 4, memcpy(leaf + 8, &two, 2);
    for (int i = 0; i < 2; ++i) {
        const uint32_t bits = 0x80F10123u | mark << 17;
        memcpy(m->part[i], &bits, 4), Put(leaf, 0x48 + i * 0x10, U(m->part[i]));
    }
}
static void MarkRehearsal() {
    static const void* none = reinterpret_cast<const void*>(&MNone);
    StandIn(0x24ED050, none);
    static BYTE mine[0x400], his[0x400];
    Check(DrawnMark(mine) == -1, "mark: nothing is drawn yet");
    CopyMark(mine, his);
    Check(!g_items.marks, "mark: ...and nothing is touched");
    MBuild(&g_m_mine, mine, 4), MBuild(&g_m_his, his, 0);
    Check(DrawnMark(mine) == 4 && DrawnMark(his) == 0, "mark: read like in the real lists");
    CopyMark(mine, his);
    const uint32_t a = Rd<uint32_t>(g_m_his.part[0], 0), b = Rd<uint32_t>(g_m_his.part[1], 0);
    Check(DrawnMark(his) == 4 && a == (0x80F10123u | 4u << 17) && b == a && g_items.marks == 1, "mark: the game's own function gives his piece Sam's mark, on every part, and changes nothing else");
    CopyMark(mine, his);
    Check(g_items.marks == 1, "mark: set once, not every time");
    MBuild(&g_m_his, his, 0), CopyMark(mine, his);
    Check(DrawnMark(his) == 4 && g_items.marks == 2, "mark: set again when the game has made the list anew");
    MBuild(&g_m_mine, mine, 0), CopyMark(mine, his);
    Check(DrawnMark(his) == 0, "mark: taken away when mine has none");
    g_items.marks = 0;

    const float turn[9] = {0.6f, 0.8f, 0, -0.8f, 0.6f, 0, 0, 0, 1};
    const double at[3] = {0.091, 0.485, 0.486};
    int drawn = 0, before = 0;
    for (int i = -8; i <= 8; ++i) drawn += RingShows(i * 0.005f, 0.10f), before += RingShows(i * 0.005f + static_cast<float>(at[2]), 0.10f);
    Check(drawn == 17 && before == 0, "ring: with its own place at the wrist all of it is drawn, with the body's place nothing was");
    drawn = before = 0;
    for (int i = -8; i <= 8; ++i) drawn += RingShows(i * 0.005f, 0.06f), before += RingShows(i * 0.005f + static_cast<float>(at[2]), 0.06f);
    Check(drawn == 17 && before == 0, "ring: the same for the healing ring");
    float joint[12] = {0.1f, 0.2f, 0.3f, 0.9273618f, 0.05f, -0.02f, 0.11f, 0, 1, 1, 1, 1}, was[12];
    memcpy(was, joint, sizeof(was));
    MoveJoint(joint, at, turn);
    const bool moved = fabsf(joint[6] - 0.596f) < 1e-5f;
    JointBack(joint, at, turn);
    bool back = true;
    for (int i = 0; i < 12; ++i) back = back && fabsf(joint[i] - was[i]) < 1e-5f;
    Check(moved && back, "ring: to the body's place and back gives the same joint");
}
