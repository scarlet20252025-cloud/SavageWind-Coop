# Co-op 房门逆向与滑动门碰撞同步记录（2026-12-17）

本文件记录真实开门探针、AI child 实验和滑动门碰撞方案的引擎级证据，避免后续把“Open 子状态”误当成“门已打开”。

## Actor data（TwnObj_Village_SheikerDoor_A_01.sbactorpack）

- `Actor/AIProgram/SlideDoor.baiprog`：Root（`BasicStatusRoot`）→ `DoorRoot`（`ClassName: DoorRoot`, `GroupName: BaseAI`）；`ChildIdx`: `Close`, `Open`, `Wait`。
- `DoorRoot` 的 `SInst`：`Open_L_AS/Open_R_AS=Slide`，`Close_L_AS/Close_R_AS=Close_Slide`，`CloseWaitFrame=135.0`，`IsCheckBack=true`。
- Action：`Close`/`Open`（`DoorOpenAndClose`）、`Wait`（`DummyAction`）；Demo 动作另列 `Demo_DoorOpenAndClose`。
- `Actor/AttClientList/TownDoor.batcllist`：AttClient `Open` → `Door_Open`。`Door_Open.batcl`：`AttType: Action`，`ActionType: Open`，带 Angle 检查（0.785398 rad）与 AreaBox（`Offset -0.75,1.25,0`，`Min -0.625,-0.5,-1.5`，`Max 0.625,0.5,1.5`）。玩家本地动作系统通过该 AttClient 触发门打开。
- `Actor/Physics/TwnObj_Village_SheikerDoor_A_01.bphysics`：`Body` 来自 `TwnObj_Village_SheikerDoor_A_01.hkrb`，`Keyframed`，`EntityGround`，碰撞体名 `Collsion_TwnObj_Village_Sheikerdoor_A_01`。

## Runtime objects / offsets observed in Kakariko SheikerDoor_A_01

- Door actor pointer: tracked by `walk_actors` on `TwnObj_*Door*` (distance ≤ 25 m in probe; `doors.inc` sync uses 3 m).
- AI objects: `actor+0x558` control block tree; candidate with `LD64(obj+8)==actor` and vtable in `0x7001c90000..0x7001c9ffff`. The DoorRoot object is the one whose `A_AI_IS_CHILD` accepts `Wait`/`Open`/`Close` (observed vtable `0x7001c501c8` for this door; do not hardcode the vtable for other packs).
- AI child-state qwords: `ai+0x18` and `ai+0x20`; e.g. Wait `ffff000200ff0001 / 2ffff`, Open `2000100ff0001 / 1ffff`, Close `2000000ff0001 / ffff`.
- Native action fields (changed on real player open, not by bare child switch): `ai+0xb0`, `+0xc8`, `+0xd0` (new pointers each Open), `+0xc0`, `+0xe8` (Wait = `0x4307000043070000`, two floats `135.0,135.0` = CloseWaitFrame), `+0xf0` (`bf800000` = -1.0f).
- Rigid body: `actor+0x190` → physics instance; `body=LD64(pi+0x78)` (havok body, vtable `RIGID_BODY_VT`); wrapper `rb=LD64(body+0x18)` with `LD64(rb+0x78)==body`; body position at `body+0x1a0` (3 floats). `enemy_body(actor)` also finds the body in observed door.
- Functions used: `A_AI_CHANGE_CHILD=0x70015375d4` (`void f(ai, const char *child, void *params)`), `A_AI_IS_CHILD=0x7001537800` (`bool f(ai, SafeString *name)`), `A_RB_MOVE_KEYFRAMED=0x70012d4e18` (keyframed body move), `A_PLAY_AS=0x700149f250` (door look AS via `play_anim`).
- Do **not** call `as_name_slot` on a door actor (earlier measured crash reading `0xffffffffffffffff`); read door state via DoorRoot AI child names instead.

## Native probe (read-only; `SAVAGEWIND_COOP_DOORPROBE=1`)

User opened/closed the Sheiker door repeatedly in single-player at 18:28:03, 18:32:30, 18:33:00, 18:33:09, 18:36:02:

```
PROBE local AS -> DoorSlideOpenR
PROBE TwnObj_Village_SheikerDoor_A_01 AI state 3 -> 1 (Open) localAS=DoorSlideOpenR
ai+0x18: ... ; ai+0x20: ...
ai+0xb0: 0 -> pointer ; ai+0xc8/0xd0 -> pointer ; ai+0xe8: 0 -> 4307000043070000 ; ai+0xf0: 0 -> bf800000
PROBE ... AI state 1 -> 3 (Wait) localAS=Wait       (≈1 s later; normal, not failure)
PROBE ... AI state 3 -> 2 (Close) ; then 2 -> 3 (Wait)
```

Thus a real open is: player action (`AttClient Open` / Link `DoorSlideOpenR`) → DoorRoot AI `Wait→Open` (+ action runtime fields) → back to Wait while the door action runs; later `Close`.

## AI child-only experiment (`SAVAGEWIND_COOP_DOORAI=1`, default OFF)

At the door actor 13.9 m away in the Kakariko save, calling `A_AI_CHANGE_CHILD(door_ai, "Open", NULL)` (and also with a zero parameter buffer) produced:
- DoorRoot AI `Open 0→1` (same transient child transition as native) then back to `Wait`;
- only `ai+0x18`/`ai+0x20` changed; `ai+0xb0/+0xc0/+0xc8/+0xd0/+0xe8/+0xf0` stayed 0;
- door actor matrix and rigid-body position stayed at `(1845.13, 223.27, 956.47)` (no move).
Conclusion: bare child switch is **not** the native open; it misses the action start/params. Keep DOORAI default OFF; do not report it as a fix.

## Sliding-door collision sync (DOORSLIDE, `runtime/coop/doors.inc`, default ON)

- Detection: `doors_frame` per remote avatar (multi included) reads its `Door*` AS and finds nearest `TwnObj_*Door*` within 3 m.
- Only sliding doors (`as` contains `Slide` or name contains `Sheiker`) are synced; push/pull/gatefold doors remain local (no look-only fake sync).
- Actions: `play_anim(door, "Slide", 0)` for the mesh; capture the door actor matrix; `rb=door_body_rb(door)`; save `orig`; shift target = base translation + normalized local-X column × 1.5 m × (+1 if Door*R else -1); `wp_move_keyframed(c, rb, moved)` (A_RB_MOVE_KEYFRAMED) to move the door's collision body. After `DOOR_OPEN_NS` (3.5 s), `doors_frame` moves the body back to `orig` and plays `Close_Slide`.
- Automated single-player test (`SAVAGEWIND_COOP_DOORAI_TEST=1`, nearest door, calls `doors_open` at door then `doors_frame` at +4 s) measured:
  - body `(1845.13, 223.27, 956.47)` → peak `(1846.52, 223.27, 955.96)` (≈1.5 m displacement);
  - close restores body to `(1845.13, 223.27, 956.47)` over ~3 s (keyframed interpolation; logs show small steps);
  - actor matrix does not move (mesh is animation-driven; collision is the rigid body).
- Env: `SAVAGEWIND_COOP_DOORS=0` disables all door sync; `SAVAGEWIND_COOP_DOORAI_TEST=1` runs the automated test; `SAVAGEWIND_COOP_DOORPROBE=1` enables verbose read-only probe (production default off); `SAVAGEWIND_COOP_DOORAI=1` is experimental child switch only.
- Final build 2026-12-17 18:58: exe SHA-256 `11fa606ea49b03e1cb0d1e87...` (full hash in build log/delivery), zip SHA-256 `45bcf7c083ecc1f90953074d...`; 17 `tests/test_coop_net.c` modes PASS; installed to local `Co-op`.
- **Unverified boundary**: single-player automated rigid-body move verified; two-player live walk-through / push/pull/gatefold / exact visual-collision direction have not been tested yet. Whether the door's rigid body is the exact blocking collider in all cases is inferred from `.bphysics` (Keyframed RigidBody_0) and body motion, not yet a multiplayer walk-through.
- Remaining research: invoke the true AttClient/Action `Open` trigger (params/action start) instead of model+body emulation; extend to push/pull/gatefold doors; verify with two players.

## Test logs

- `E:\肥鱼不乐园\botw-coop-research\door-probe-20261217.log` (user's real opens).
- `direrr.log` / `direrr.log` in `Co-op/play` for automated runs; full build log `E:\肥鱼不乐园\botw-coop-research\build-20261217-doorslide-final.log`.
