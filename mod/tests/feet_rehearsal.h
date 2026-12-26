#pragma once

static int g_s_world = 0;
static double GroundOf(double x, double y, float* n) {
    n[0] = n[1] = 0, n[2] = 1;
    if (g_s_world == 1) return floor(y / 0.3) * 0.17;
    if (g_s_world == 2) return y * 0.3 + (n[1] = -0.2873f, n[2] = 0.9578f, 0.0);
    if (g_s_world == 3) return x > 100 ? -5 : 0;
    if (g_s_world == 7) return x > 1 ? -0.17 : 0;
    if (g_s_world == 5) return x > 1 ? -0.8 : -4;
    if (g_s_world == 6) return x > 1 ? 0.4 : -4;
    if (g_s_world == 8 || g_s_world == 13) return y > -0.75 ? -0.10 : -0.22;
    if (g_s_world == 9 || (g_s_world == 10 && x > 1)) return floor(y / 0.3) * 0.17;
    if (g_s_world == 10) return y > -0.75 ? -0.10 : -0.22;
    if (g_s_world == 11) return x > 1 ? -0.22 : -0.10;
    if (g_s_world == 12) return x > 1 ? 0.30 : -0.10;
    return 0;
}
static double BodyGroundOf(double x, double y, float* n, int* layer) {
    n[0] = n[1] = 0, n[2] = 1, *layer = 1;
    if (g_s_world == 8 || ((g_s_world == 10 || g_s_world == 11 || g_s_world == 12) && x <= 1)) return *layer = 0x6F, 0.0;
    if (g_s_world == 12) return 0.0;
    if (g_s_world == 13) return *layer = -1, 0.0;
    if (g_s_world == 9 || g_s_world == 10) return *layer = 0x13, y / 0.3 * 0.17;
    if (g_s_world == 11 && x > 1) return *layer = -1, -9;
    return GroundOf(x, y, n);
}
static bool SRay(const double* from, const double* to, double* hit, float* n) {
    if (from[2] == to[2]) {
        if (g_s_world != 4 || from[0] > 1 || to[0] < 1) return false;
        return hit[0] = 1, hit[1] = from[1], hit[2] = from[2], n[0] = -1, n[1] = n[2] = 0, true;
    }
    const double z = GroundOf(from[0], from[1], n);
    hit[0] = from[0], hit[1] = from[1], hit[2] = z;
    g_ray_layer = 1;
    return z <= from[2] && z >= to[2];
}
static bool SBodyRay(const double* from, const double* to, double* hit, float* n) {
    if (from[2] == to[2]) return SRay(from, to, hit, n);
    int layer = -1;
    const double z = BodyGroundOf(from[0], from[1], n, &layer);
    hit[0] = from[0], hit[1] = from[1], hit[2] = z;
    g_ray_layer = layer;
    return z <= from[2] && z >= to[2];
}
alignas(16) static BYTE g_s_bones[kJoints * 0x20], g_s_skeleton[0x40];
static float g_s_stand[kJoints * 12];
static void SJoint(int j, int parent, const char* name, float x, float y, float z) {
    const int16_t p = static_cast<int16_t>(parent);
    if (name) Put(g_s_bones, j * 0x20 + 0x10, U(name));
    memcpy(g_s_bones + j * 0x20 + 0x1C, &p, 2);
    float* f = g_s_stand + j * 12;
    f[0] = f[1] = f[2] = 0, f[3] = 1, f[4] = x, f[5] = y, f[6] = z, f[7] = 0, f[8] = f[9] = f[10] = f[11] = 1;
}
static void SSam(double x, double y, double z) {
    const LONG64 n = g_echo.ring_count;
    PoseRecord& r = g_echo.ring[n % kRing];
    const float straight[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    r.qpc = 1000 * g_echo.freq + n * g_echo.freq / 100;
    PutD(r.transform, 0, x), PutD(r.transform, 8, y), PutD(r.transform, 16, z), memcpy(r.transform + 24, straight, 36);
    memcpy(r.joints, g_s_stand, sizeof(r.joints));
    ++g_echo.ring_count;
}
static void SHim(double x, double y, double z) {
    const LONG64 n = g_echo.ring_count;
    const float straight[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    g_body.live = {static_cast<int>((n - 2) % kRing), static_cast<int>((n - 1) % kRing), 1.0f}, g_body.track = g_body.live, g_body.mix = 0;
    ChoosePose();
    g_show.at[0] = x, g_show.at[1] = y, g_show.at[2] = z;
    memcpy(g_body.spot, g_show.at, 24), memcpy(g_body.spot + 24, straight, 36);
    FitFeet(g_s_skeleton, 0.01);
}
static void SFoot(int s, double* world, float* turn) {
    float at[3];
    Whole(g_body.pose, g_s_bones, g_feet.joint[s][2], at, turn);
    ToWorld(g_body.spot, at, world);
}
static float SLength(int a, int b) {
    float p[3], q[3], t[4], d = 0;
    Whole(g_body.pose, g_s_bones, a, p, t), Whole(g_body.pose, g_s_bones, b, q, t);
    for (int i = 0; i < 3; ++i) d += (p[i] - q[i]) * (p[i] - q[i]);
    return sqrtf(d);
}

static int g_s_layers = 0;
static int SCast(void* unused, const double* ray, RayHit* hit, int most, RayFilter* f, void* other, uint8_t both) {
    BYTE thing[0x60] = {};
    auto takes = [&](uint32_t layer) {
        BYTE* at = thing;
        memcpy(thing + 0x50, &layer, 4);
        return reinterpret_cast<uint8_t (*)(const RayFilter*, BYTE* const*)>(f->calls[3])(f, &at) != 0;
    };
    const bool good = !unused && !other && most == 1 && both == 1 && f->layer == 0x4A && f->group == 0xFF && !f->zero && !f->ignored && !f->list && hit->body == ~0ull && !hit->thing &&
                      reinterpret_cast<uint8_t (*)(const RayFilter*)>(f->calls[2])(f) && takes(0x7F801) && takes(0x18) && takes(0x45) && !takes(0x7F869) && !takes(0x5C) && !takes(0x24) && !takes(0x35);
    if (!good) return 7;
    if (ray[5] > 1) return 0;
    static BYTE answer[0x60], unseen[0x60];
    const uint32_t floor_layer = 0x6F;
    memcpy(answer + 0x50, &floor_layer, 4);
    BYTE* a = answer;
    reinterpret_cast<uint8_t (*)(const RayFilter*, BYTE* const*)>(f->calls[3])(f, &a);
    hit->thing = ray[1] == 7 ? unseen : answer;
    hit->at[0] = ray[0], hit->at[1] = ray[1], hit->at[2] = 1, hit->normal[2] = 1, hit->share = ray[2] == 1 ? 0.0f : 0.5f;
    return 1;
}
static int SBodyCast(void*, const double*, RayHit* hit, int, RayFilter* f, void*, uint8_t) {
    BYTE thing[0x60] = {};
    auto takes = [&](uint32_t layer) {
        BYTE* at = thing;
        memcpy(thing + 0x50, &layer, 4);
        return reinterpret_cast<uint8_t (*)(const RayFilter*, BYTE* const*)>(f->calls[3])(f, &at) != 0;
    };
    if (f->layer != 8 || !takes(1) || !takes(0x77) || !takes(0x6F) || !takes(0x16) || !takes(0x18) || takes(9) || takes(8) || takes(0x53) || takes(0x69) || takes(6)) return 7;
    return hit->share = 0.5f, 1;
}
static int g_s_asked = 0;
static int SBrokenCast(void*, const double*, RayHit*, int, RayFilter*, void*, uint8_t) { return ++g_s_asked, *reinterpret_cast<volatile int*>(0x18); }
static int FaultLeaves(volatile LONG* dead, bool in_search) {
    const double from[3] = {5, 6, 2}, to[3] = {5, 6, 0};
    double hit[3];
    float n[3];
    __try {
        if (in_search) Guarded(dead, "feet on the ground", [&] { GameRay<kLegLayer>(from, to, hit, n); });
        else Guarded(dead, "feet on the ground", [&] { *reinterpret_cast<volatile int*>(0x18) = 1; });
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 1;
    }
    return 0;
}
static bool SMeet(const BYTE*, int a, int b) { return ++g_s_layers, a == 0x4A && (b == 1 || b == 0x18 || b == 0x45); }
static void RayRehearsal() {
    const double from[3] = {5, 6, 2}, to[3] = {5, 6, 0}, high[3] = {5, 6, 1.5}, inside[3] = {5, 6, 1};
    double hit[3] = {};
    float n[3] = {};
    Check(g_feet.ray == &GameRay<kLegLayer> && g_feet.body_ray == &GameRay<kBodyLayer> && !g_feet.ray(from, to, hit, n), "ground: no world, no question");
    BYTE meet_was[14];
    memcpy(meet_was, g_img + kLayersMeet, 14);
    StandIn(kCastRay, reinterpret_cast<const void*>(&SCast)), StandIn(kLayersMeet, reinterpret_cast<const void*>(&SMeet));
    static BYTE world[0x2C0];
    SetGlobal(kPhysics, world), SetGlobal(kPhysicsWorld, world), SetGlobal(kLayerTable, world);
    Check(!GameRay<kLegLayer>(from, to, hit, n), "ground: a world that is not ready is not asked");
    Put(world, 0x2B0, U(world));
    Check(GameRay<kLegLayer>(from, to, hit, n) && hit[0] == 5 && hit[2] == 1 && n[2] == 1 && g_s_layers == 7, "ground: asked like Sam's own legs do, cargo does not count");
    Check(g_ray_layer == 0x6F, "ground: the answer's layer is known from what the game asked my filter about");
    const double elsewhere[3] = {5, 7, 2}, elsewhere_to[3] = {5, 7, 0};
    Check(GameRay<kLegLayer>(elsewhere, elsewhere_to, hit, n) && g_ray_layer == -1, "ground: an answer my filter never saw has no known layer");
    Check(!GameRay<kLegLayer>(from, high, hit, n) && !GameRay<kLegLayer>(inside, to, hit, n) && g_s_layers == 7, "ground: nothing there, or a start inside a rock: no answer");
    StandIn(kCastRay, reinterpret_cast<const void*>(&SBodyCast));
    Check(GameRay<kBodyLayer>(from, to, hit, n), "ground: cliffs stop his body, people, vehicles and cargo do not count");
    StandIn(kCastRay, reinterpret_cast<const void*>(&SBrokenCast));
    const double nonsense[3] = {NAN, 6, 2}, far_away[3] = {5, 6, 1e9};
    Check(!GameRay<kLegLayer>(nonsense, to, hit, n) && !GameRay<kLegLayer>(from, far_away, hit, n) && g_s_asked == 0, "ground: the game is never asked with nonsense numbers");
    volatile LONG dead = 0, other = 0;
    const int inside_search = FaultLeaves(&dead, true);
    t_in_search = false;
    Check(inside_search == 1 && dead && g_s_asked == 1, "ground: a fault inside the game's search is not hidden (its locks would freeze the game later)");
    Check(FaultLeaves(&other, false) == 0 && other, "ground: any other fault is still caught and switches off one thing only");
    SetGlobal(kPhysics, nullptr), SetGlobal(kPhysicsWorld, nullptr), SetGlobal(kLayerTable, nullptr);
    PutBack(g_img + kLayersMeet, meet_was, 14);
}
static void FeetRehearsal() {
    RayRehearsal();
    const LONG64 keep = g_echo.ring_count;
    const Show show = g_show;
    alignas(16) BYTE spot[0x40];
    memcpy(spot, g_body.spot, 0x40);
    for (int j = 0; j < kJoints; ++j) SJoint(j, j ? 1 : -1, "x", 0, 0, 0);
    SJoint(0, -1, "JNT_C_B_000_Root", 0, 0, 0), SJoint(1, 0, "JNT_C_B_001_Hips", 0, 0, 0.95f);
    SJoint(9, 1, "JNT_R_B_003_Hand", 0.35f, 0, -0.10f), SJoint(39, 1, "JNT_L_B_003_Hand", -0.35f, 0, -0.10f);
    SJoint(63, 1, "JNT_R_B_100_Leg", 0.1f, 0, 0), SJoint(64, 63, "JNT_R_B_101_Leg", 0, 0.03f, -0.43f), SJoint(65, 64, "JNT_R_B_102_Foot", 0, -0.03f, -0.42f), SJoint(66, 65, "JNT_R_B_103_Toe", 0, 0.15f, -0.07f);
    SJoint(68, 1, "JNT_L_B_100_Leg", -0.1f, 0, 0), SJoint(69, 68, "JNT_L_B_101_Leg", 0, 0.03f, -0.43f), SJoint(70, 69, "JNT_L_B_102_Foot", 0, -0.03f, -0.42f), SJoint(71, 70, "JNT_L_B_103_Toe", 0, 0.15f, -0.07f);
    Put(g_s_skeleton, 0x38, U(g_s_bones));
    g_feet.ray = &SRay, g_feet.body_ray = &SBodyRay;
    ForgetFeet();
    double left[3], right[3];
    float turn[4];
    auto settle = [&](double sx, double sy, double sz, double x, double y, double z) {
        for (int i = 0; i < 120; ++i) SSam(sx, sy, sz), SHim(x, y, z);
        SFoot(0, left, turn), SFoot(1, right, turn);
    };
    g_s_world = 0;
    settle(0, 0, 0, 0, -1.5, 0);
    Check(g_feet.joint[0][0] == 68 && g_feet.joint[1][2] == 65 && !memcmp(g_body.pose, g_s_stand, sizeof(g_s_stand)) && g_show.at[2] == 0, "feet: on flat ground his pose stays exactly mine");

    g_s_world = 1;
    const float ahead = 0.2f;
    g_s_stand[70 * 12 + 5] = -0.03f + ahead;
    settle(0, 0.02, 0, 0, -1.4, floor(-1.4 / 0.3) * 0.17);
    const double step_l = floor((-1.4 + ahead) / 0.3) * 0.17, step_r = floor(-1.4 / 0.3) * 0.17;
    Check(fabs(step_l - step_r - 0.17) < 1e-9 && fabs(left[2] - step_l - 0.10) < 0.004 && fabs(right[2] - step_r - 0.10) < 0.004, "feet: on stairs each foot stands on its own step (within 4 mm)");
    Check(fabs(left[0] + 0.1) < 1e-3 && fabs(left[1] - (-1.4 + ahead)) < 2e-3, "feet: ...and exactly above the place it had");
    Check(g_feet.leg_known && fabs(g_feet.leg_at[0][2][0] - left[0]) < 1e-9 && fabs(g_feet.leg_at[0][2][1] - left[1]) < 1e-9 && fabs(g_feet.leg_at[0][2][2] - left[2]) < 1e-9 &&
              fabs(g_feet.leg_at[1][2][2] - right[2]) < 1e-9 && g_feet.leg_at[0][0][2] > g_feet.leg_at[0][1][2] && g_feet.leg_at[0][1][2] > g_feet.leg_at[0][2][2],
          "feet: where his hips, knees and ankles are shown is kept for the stones he walks into");
    const float thigh = sqrtf(0.03f * 0.03f + 0.43f * 0.43f), calf = sqrtf((ahead - 0.03f) * (ahead - 0.03f) + 0.42f * 0.42f);
    Check(fabsf(SLength(68, 69) - thigh) < 1e-4f && fabsf(SLength(69, 70) - calf) < 1e-4f && fabsf(SLength(63, 64) - thigh) < 1e-4f, "feet: no bone gets longer or shorter");
    float knee[3], hip[3];
    Whole(g_body.pose, g_s_bones, 69, knee, turn), Whole(g_body.pose, g_s_bones, 68, hip, turn);
    Check(knee[1] > 0.1f && knee[2] > 0.5f, "feet: the knee bends forward");

    g_s_stand[70 * 12 + 5] = -0.03f;
    settle(0, 0.02, 0, 0, -1.4, floor(-1.4 / 0.3) * 0.17 + 0.17);
    Check(fabs(g_show.at[2] - floor(-1.4 / 0.3) * 0.17) < 0.003 && Rd<double>(g_body.spot, 16) == g_show.at[2] && fabs(left[2] - g_show.at[2] - 0.10) < 0.003, "feet: both feet lower: his whole body goes down");

    settle(0, -1.4, floor(-1.4 / 0.3) * 0.17, 0, -1.4, floor(-1.4 / 0.3) * 0.17);
    Check(!memcmp(g_body.pose, g_s_stand, sizeof(g_s_stand)) && fabs(g_feet.lift[0]) < 1e-6, "feet: at my own spot on the stairs nothing is changed");

    settle(0, 0.02, 1.0, 0, -1.4, floor(-1.4 / 0.3) * 0.17);
    Check(!memcmp(g_body.pose, g_s_stand, sizeof(g_s_stand)), "feet: in the air nothing is changed");

    g_s_world = 3;
    settle(0, 0, 0, 99.95, 0, 0);
    Check(!memcmp(g_body.pose, g_s_stand, sizeof(g_s_stand)), "feet: a foot over a ledge does not reach for the bottom");

    g_s_world = 2;
    settle(0, 0, 0, 0, 3, 0.9);
    Check(!memcmp(g_body.pose, g_s_stand, sizeof(g_s_stand)) || (fabs(left[2] - 1.0) < 0.02), "feet: the same slope under both of us: the pose stays");
    ForgetFeet();
    g_s_world = 0;
    for (int i = 0; i < 3; ++i) SSam(0, 0, 0), SHim(0, 0, 0);
    g_s_world = 2;
    float flat_turn[4];
    for (int i = 0; i < 120; ++i) {
        SHim(0, 3, 0.9);
    }
    SFoot(0, left, flat_turn);
    const float down_hill[3] = {0, 1, 0};
    float toe[3];
    TurnPoint(flat_turn, down_hill, toe);
    Check(fabsf(toe[2] / toe[1] - 0.3f) < 0.01f, "feet: on a slope the foot lies flat on it");
    Check(fabs(left[2] - (GroundOf(left[0], left[1], toe) + 0.10)) < 0.01, "feet: ...at the right height");

    g_s_world = 1;
    g_s_stand[70 * 12 + 5] = -0.03f + ahead;
    ForgetFeet();
    settle(0, 0.02, 0, 0, -1.4, floor(-1.4 / 0.3) * 0.17);
    float skel[3 * 12] = {}, was[3 * 12];
    BYTE bone[3 * 0x20] = {};
    const int16_t parents[3] = {-1, 0, 1};
    const float places[3][3] = {{0, 0, 0}, {-0.18f, 0.05f, 0.5f}, {0, 0, -0.3f}};
    for (int j = 0; j < 3; ++j) memcpy(bone + j * 0x20 + 0x1C, &parents[j], 2), skel[j * 12 + 3] = skel[j * 12 + 8] = 1, memcpy(skel + j * 12 + 4, places[j], 12);
    memcpy(was, skel, sizeof(was));
    FollowLegs(skel, bone, 3);
    float at[3], old[3];
    Whole(skel, bone, 2, at, turn), Whole(was, bone, 2, old, turn);
    const Segment& shin = g_feet.leg[0][1];
    float ankle[3];
    Whole(g_body.pose, g_s_bones, 70, ankle, turn), Whole(g_body.pose, g_s_bones, 69, knee, turn);
    Check(fabsf(FromSegment(at, knee, ankle) - FromSegment(old, shin.from, shin.end)) < 1e-3f && at[2] > old[2] + 0.05f, "feet: his exoskeleton bends with the leg, at the same distance");
    Piece& worn = g_items.piece[3];
    const Piece keep_worn = worn;
    const GearCheck keep_gear = g_gear;
    float pulled[3 * 12];
    memcpy(pulled, skel, sizeof(pulled)), pulled[2 * 12 + 6] -= 0.10f;
    worn.joints = 3, g_gear = GearCheck{};
    g_gear.step = 16, CheckGear(worn, bone, was, skel), g_gear.step = 17, CheckGear(worn, bone, was, skel);
    const bool whole_gear = g_gear.checked == 1 && !g_gear.stretched && !g_gear.jumped && g_gear.most < 0.03f;
    if (!whole_gear) printf("  gear: checked %d stretched %d jumped %d most %.3f\n", g_gear.checked, g_gear.stretched, g_gear.jumped, g_gear.most);
    g_gear = GearCheck{};
    g_gear.step = 16, CheckGear(worn, bone, was, skel), g_gear.step = 17, CheckGear(worn, bone, was, pulled);
    Check(whole_gear && g_gear.checked == 1 && g_gear.stretched == 1 && g_gear.jumped == 1 && fabsf(g_gear.jump - 0.10f) < 1e-3f, "feet: the log sees a part of the exoskeleton that stretches or jumps, and none when it only bends");
    memcpy(&worn, &keep_worn, sizeof(Piece)), g_gear = keep_gear;
    float tool[12] = {0, 0, 0, 1, -0.35f, 0, 0.8f, 0, 1, 1, 1, 1}, tool_was[12];
    memcpy(tool_was, tool, sizeof(tool));
    FollowLegs(tool, bone, 1);
    Check(!memcmp(tool, tool_was, sizeof(tool)), "feet: what he holds in his hand stays in his hand");

    ForgetFeet();
    g_s_stand[70 * 12 + 5] = -0.03f;
    double last = 0, worst = 0;
    for (int i = 0; i < 300; ++i) {
        const double y = -2 + i * 0.01;
        SSam(0, 0.02, 0), SHim(0, y, floor(y / 0.3) * 0.17);
        SFoot(0, left, turn);
        if (i && fabs(left[2] - last) > worst) worst = fabs(left[2] - last);
        last = left[2];
    }
    Check(worst < 0.2, "feet: he walks up the stairs");
    double beside[3];
    bool floats = false;
    auto walk = [&](int world, double x, double y, double z) {
        g_s_world = world;
        for (int i = 0; i < 300; ++i) beside[0] = x, beside[1] = y, beside[2] = z, BesideSpot(beside, 0.01, floats);
    };
    walk(0, 0, 0, 0);
    Check(fabs(beside[0] - 1.5) < 0.01 && fabs(beside[2]) < 0.001, "beside me: 1.5 m away on free ground");
    walk(4, 0, 0, 0);
    Check(fabs(beside[0] - 0.65) < 0.01, "beside me: a wall there: he stays in front of it");
    walk(3, 99, 0, 0);
    Check(fabs(beside[0] - 99) < 0.01 && fabs(beside[2]) < 0.001, "beside me: a drop there: he walks on my path");
    walk(0, 0, 0, 0);
    floats = true;
    walk(5, 0, 0, 0);
    Check(fabs(beside[0] - 1.5) < 0.01 && fabs(beside[2]) < 0.001, "beside me: I float in a river, he floats at the same height and not on the river bed");
    walk(6, 0, 0, 0);
    Check(fabs(beside[2] - 0.4) < 0.01, "beside me: a bank there: he is on it, not in it");
    floats = false;
    walk(0, 0, 0, 0);
    walk(7, 0, 0, 0);
    const double stood = beside[2];
    double most = 0;
    for (int i = 0; i < 60; ++i) {
        const double up = 1.2 * sin(i / 60.0 * 3.14159265);
        beside[0] = 0, beside[1] = 0, beside[2] = up, BesideSpot(beside, 0.01, false);
        if (fabs(beside[2] - up - stood) > most) most = fabs(beside[2] - up - stood);
    }
    Check(fabs(stood + 0.17) < 0.001 && most < 0.005, "beside me: one step lower he jumps exactly my jump, the ground does not pull at him");
    const Seat seat = {0.8, 0.5};
    auto ride = [&](int world, double z) {
        g_s_world = world;
        for (int i = 0; i < 300; ++i) beside[0] = 0, beside[1] = 0, beside[2] = z + 0.8, BesideSpot(beside, 0.01, false, &seat);
    };
    ride(0, 0);
    Check(fabs(beside[0] - 1.6) < 0.01 && fabs(beside[2] - 0.8) < 0.001, "beside me on a ride: next to it, not in it, and as high as mine");
    ride(7, 0);
    Check(beside[2] - 0.8 < -0.1 && beside[2] - 0.8 > -0.18, "beside me on a ride: one step lower his stands lower too (up to 7 cm off at a sharp edge: the ground under my ride is guessed from both sides)");
    walk(0, 0, 0, 0);
    ForgetFeet();
    g_s_world = 1, g_ears.state = kFloating;
    settle(0, 0.02, 0, 0, -1.4, floor(-1.4 / 0.3) * 0.17);
    const bool calm = !memcmp(g_body.pose, g_s_stand, sizeof(g_s_stand));
    g_ears.state = 1;
    ForgetFeet();
    settle(0, 0.02, 0, 0, -1.4, floor(-1.4 / 0.3) * 0.17);
    g_s_world = 0, g_ears.state = 0;
    Check(calm, "feet: while he floats his legs are exactly mine");

    ForgetFeet();
    g_s_world = 8;
    const LONG on_body = g_feet.soles[1];
    settle(0, 0, 0, 0, -1.5, 0);
    Check(!memcmp(g_body.pose, g_s_stand, sizeof(g_s_stand)) && g_show.at[2] == 0 && g_feet.soles[1] > on_body && fabsf(g_feet.body_most - 0.10f) < 1e-4f,
          "feet: on concrete only the body stands on, his boots stay on it, not in the ground below");
    Check(g_feet.trust[0x6F] == 8 && g_feet.stand_on[0] == 1 && g_feet.stand_on[1] == 1, "feet: ...and my feet showed that this layer is ground");
    g_s_stand[70 * 12 + 6] = -0.17f;
    settle(0, 0, 0, 0, -1.5, 0);
    const bool kept = !memcmp(g_body.pose, g_s_stand, sizeof(g_s_stand)) && g_feet.stand_on[0] == 1;
    g_s_stand[70 * 12 + 6] = -0.42f;
    Check(kept, "feet: a foot in the air keeps the ground it last stood on");

    ForgetFeet();
    g_s_world = 0;
    const LONG sunk = g_feet.soles[2];
    settle(0, 0, -0.15, 0, -1.5, -0.15);
    Check(!memcmp(g_body.pose, g_s_stand, sizeof(g_s_stand)) && fabs(g_show.at[2] + 0.15) < 1e-9 && g_feet.soles[2] > sunk && fabsf(g_feet.sunk_most - 0.15f) < 1e-3f,
          "feet: sunk into snow he sinks exactly as deep as I do, and it is counted");

    ForgetFeet();
    g_s_world = 9;
    g_s_stand[70 * 12 + 5] = -0.03f + ahead;
    settle(0, 0.05, 0, 0, -1.4, floor(-1.4 / 0.3) * 0.17);
    Check(fabs(left[2] - step_l - 0.10) < 0.004 && fabs(right[2] - step_r - 0.10) < 0.004 && g_feet.stand_on[0] == 0 && g_feet.trust[0x13] < 0,
          "feet: stairs under a ramp only the body stands on: each foot on its own step, and the ramp is known as no ground for feet");

    ForgetFeet();
    g_s_world = 10;
    const LONG by_trust = g_feet.by_trust;
    settle(0, 0, 0, 5, -1.4, floor(-1.4 / 0.3) * 0.17);
    Check(g_feet.stand_on[1] == 1 && fabs(left[2] - step_l - 0.10) < 0.004 && fabs(right[2] - step_r - 0.10) < 0.004 && g_feet.by_trust > by_trust,
          "feet: I on concrete, he on stairs under a ramp: his feet on the steps all the same");

    ForgetFeet();
    g_s_world = 11;
    g_s_stand[70 * 12 + 5] = -0.03f;
    settle(0, 0, 0, 5, 0, 0);
    Check(fabs(g_show.at[2] + 0.22) < 0.003 && g_feet.stand_on[0] == 1, "feet: where only the legs find ground he stands on that");
    ForgetFeet();
    memset(g_feet.trust, 0, sizeof(g_feet.trust));
    g_s_world = 13;
    settle(0, 0, 0, 0, -1.5, 0);
    Check(!memcmp(g_body.pose, g_s_stand, sizeof(g_s_stand)) && g_show.at[2] == 0, "feet: concrete whose layer is not known: what my feet stand on decides for his");
    ForgetFeet();
    g_s_world = 12;
    settle(0, 0, 0, 5, 0, 0);
    Check(fabs(g_show.at[2] - 0.30) < 0.003 && g_feet.stand_on[0] == 1, "feet: a crate only the legs find: he stands on it, not in it");
    memset(g_feet.trust, 0, sizeof(g_feet.trust));
    g_s_world = 0;
    walk(0, 0, 0, 0);
    g_feet.ray = g_feet.body_ray = nullptr;
    ForgetFeet();
    settle(0, 0.02, 0, 0, -1.4, 0);
    Check(!memcmp(g_body.pose, g_s_stand, sizeof(g_s_stand)), "feet: without an answer from the game nothing is changed");
    ForgetFeet();
    g_show = show, g_body.blend_ok = false, g_body.mix = 0;
    memcpy(g_body.spot, spot, 0x40);
    g_echo.ring_count = keep;
}
