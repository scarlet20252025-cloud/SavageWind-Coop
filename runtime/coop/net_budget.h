#pragma once
// (NETSAVE, 2026-12-19) Send pacing for the fixed-size 20 Hz packets of coop_net.c.
//
// Why: the FRP dashboard showed the co-op UDP proxy carried ~1.19 GB of traffic (543 MB in / 651 MB out) in one
// evening's 3-player session - 98% of that server's inbound traffic. A game stream sent at 20 Hz (50 ms) is built from
// fixed-size datagrams, and three of them were sent every tick even with nothing to say:
//   CoopEnemyPacket 1280 B (+8 tag)  whenever ep.hour >= 0, even with count == 0 (no enemies/animals/NPCs nearby)
//   CoopEventPacket 1024 B (+8 tag)  for 2 s after receiving any event (ack window), empty, every 50 ms: 40 packets
//   CoopAsTreePacket 288 B (+8 tag)  every tick even when the whole tree was identical to the last one sent
// These helpers only pace sends; wire layout and protocol stay the same. SAVAGEWIND_COOP_NETSAVE=0 in coop_net.c turns
// all three back to the 0.6.9.1 every-tick pace without a rebuild (A/B switch).
// (NETSAVE2, 2026-12-19) The tree dirty check compares every field of CoopAsTree (AS inputs, fx, champion bits, eating,
// charge, horse-aim...), not just as/seq: a changed tree still goes out at the next 20 Hz tick, and ASFLUSH still sends an
// AS/restart change at once. Only a tree identical for a whole tick is skipped, so no animation/effect value is delayed.
#define NET_ENEMY_HEARTBEAT_NS 1000000000ull  // empty enemy packet (hour field) once a second; rest.inc accepts hour age < 5 s
#define NET_ACK_EVERY_NS       500000000ull  // ack-only event packets during the 2 s window: 5 per burst instead of 40
#define NET_TREE_HEARTBEAT_NS  500000000ull  // unchanged AS tree: keep-alive; a change is sent at once (ASFLUSH or next tick)

// count > 0: live entries every tick. last_count != 0: just emptied, tell the other side now. hour changed: the hour
// field only rides in this packet. Otherwise heartbeat.
static inline bool net_enemy_due(int count, float hour, int last_count, float last_hour, uint64_t now, uint64_t last_ns) {
    if (count > 0 || last_count != 0) return true;
    if (hour != last_hour) return true;
    return last_ns == 0 || now - last_ns >= NET_ENEMY_HEARTBEAT_NS;
}
// pending > 0: events to send every tick (reliable, unacked ones are repeated). Else ack-only in the window, at most
// once per NET_ACK_EVERY_NS (ack_next_ns is set to 0 when new events arrive, so the first ack still goes at once).
static inline bool net_event_due(int pending, bool ack_window, uint64_t now, uint64_t ack_next_ns) {
    return pending > 0 || (ack_window && now >= ack_next_ns);
}
// changed: the local AS tree differs from what was last sent. Else keep-alive.
static inline bool net_tree_due(bool changed, uint64_t now, uint64_t last_ns) {
    return changed || last_ns == 0 || now - last_ns >= NET_TREE_HEARTBEAT_NS;
}
