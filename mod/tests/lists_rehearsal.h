#pragma once

static int LsSent(const Table& t) {
    int n = 0;
    for (int k = 0; k < t.fields; ++k) n += t.field[k].bytes;
    return n;
}
static void ListNumbersRehearsal() {
    static Tables mine, his, less;
    const TableSet kept = g_net.mine;
    static Shell shells[kShells];
    if (!g_net.mine.shells) g_net.mine = Played(), g_net.mine.shells = shells;
    const LONG events = g_events_written;
    SetTables(&mine, g_net.mine), SetTables(&his, Played());
    const struct { int number; const void *mine, *his; const char* what; } known[] = {
        {kGroundTable, g_ground.mine, g_ground.his.row, "cargo"}, {kHandTable, g_ground.hand, g_ground.his.hand, "cargo in hands"}, {kFoundTable, g_finds.mine, g_finds.his, "things found"},
        {kRideTable, g_my_rides.ride, g_his_rides.row, "vehicles"}, {kBlowTable, g_my_blows.row, g_his_blows.row, "hits on vehicles"}, {kSeatTable, &g_seats.mine, &g_his_seat.row, "the second seat"},
        {43, g_kicks.mine, g_kicks.his, "kick"}, {kGradeTable, g_grades.mine, g_grades.his, "porter grade"}, {60, g_spots.mine, g_spots.his, "place beside the host"}, {kDoorTable, g_doors.mine, g_doors.his, "lift and doors"},
        {kStrangerTable, g_grades.my_strangers, g_grades.his_strangers, "porter grade of others who built here"}};
    for (const auto& k : known) {
        const bool right = mine.table[k.number].first == static_cast<const void*>(k.mine) && his.table[k.number].first == static_cast<const void*>(k.his);
        char what[160];
        _snprintf_s(what, _TRUNCATE, "lists: %s: list %d is there on both sides, as the game builds them", k.what, k.number);
        Check(right, what);
    }
    int apart = 0, empty = 0;
    for (int i = 0; i < kListsBuilt; ++i) {
        const Table &a = mine.table[i], &b = his.table[i];
        const bool nobodys = i == 35 || i == 36 || i == 37 || i == 41 || i == 42 || (i >= 44 && i < 59);
        if (!nobodys && (!a.fields || !b.fields)) ++empty, printf("  lists: number %d is empty (told %d, played %d)\n", i, a.fields, b.fields);
        if (a.fields && b.fields && (a.first == b.first || LsSent(a) != LsSent(b) || a.slots != b.slots || a.log != b.log || a.path_each != b.path_each)) ++apart, printf("  lists: number %d is not the same on both sides\n", i);
    }
    Check(mine.tables == kListsBuilt && his.tables == kListsBuilt && !empty, "lists: every list that has a part is filled on both sides");
    Check(!apart && OpenTables(&mine) && OpenTables(&his), "lists: what one side tells has the size of what the other one plays, and all of them open");
    const bool quiet = g_events_written == events;
    less = mine, less.table[kGroundTable].fields = 0;
    ListsMissing(less);
    Check(quiet && !ListsMissing(mine) && !ListsMissing(his) && ListsMissing(less) == 1, "lists: one that is left out is found, and the log says which");
    g_net.mine = kept;
}
