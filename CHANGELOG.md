# Changelog

## v9 — 2026-12-31 (final)

- Coalesced-frame parsing now compacts the buffer in batches instead of moving the remaining data for every frame.
- Bridge startup uses one-time initialization: callbacks are registered before the network thread starts, and the enabled state is read through an atomic.
- Added standalone C++20 protocol tests and a GitHub Actions workflow covering fragmentation, coalesced frames, length boundaries, queues, and connection generations.
- Pinned the patch to LF line endings so it applies directly after a Windows checkout.
- Local and [Actions protocol tests](https://github.com/liketolike/azahar-ir-bridge/actions/runs/52989457734) pass. The [Windows MXE build](https://github.com/liketolike/azahar-ir-bridge/actions/runs/52989457690) succeeded and uploaded its artifact.
- Documentation translated to English and the project sealed at v9. On 2026-12-31 a local-wireless Gen 7 event was distributed and received successfully in game; the infrared in-game chain remains unverified with an infrared event.

Probe IDs P01–P08 come from the distribution simulation (a simulated distributor Host and simulated game Client communicating over the real bridge protocol). Fixed: P01, P02, P03, P06, P07, P08. Pending: P04, P05 (semantics to be confirmed from real logs before changing).

## v8 — 2026-12-31

Theme: `ir:u` command semantics cross-checked against libctru definitions and the 3dbrew notes already cited in code (the 3dbrew IR page body was not found by search that day). Fixed P08; simulation gained S23 (Finalize/re-Initialize plus repeated Require lifecycle), now 31 scenarios, 29 passing / 0 ordinary failures / 2 probes pending (P04/P05); ASan/UBSan clean, protocol tests pass. GitHub commit `e52ff49`, Actions build #9 succeeded.

- **P08: partial `ir:u` receive silently resumed across a link drop.** When the bridge link dropped, only queued bytes were cleared; an in-progress `ir:u` receive survived, so after reconnecting the next card was spliced onto the pre-drop partial data with no way for the game to tell. Now a link drop cancels the in-progress receive and notifies the game (recv-finished event); the received byte count is retained for WaitRecvTransfer, and the game can start a new receive. Behavior is unchanged while the link stays up during normal distribution.
- P04/P05 deliberately not fixed: for P04, requiring a local Require before reporting connected could break a handshake where only the distributor side calls Require; for P05, clearing the guest buffer on peer disconnect could delete a gift packet the game has not read yet. Both need real-log confirmation of the semantics first.

## v7 — 2026-12-30

Fixed three probe issues; simulation gained 4 scenarios (S19–S22), now 30 scenarios, 27 passing / 0 ordinary failures / 3 probes pending; ASan/UBSan clean, protocol tests pass with new large-send fragmentation cases. GitHub commit `cf27fbd`, Actions build #8 succeeded; the downloaded exe was verified to contain the v7 fix strings and settings UI.

- **P07: small receive buffer deadlock.** When the game's Initialize receive buffer was smaller than one infrared packet (0x3FFF), the whole card stayed stuck in the pending queue. Packets are now split to the guest buffer's actual capacity (capacity − 5, capped at 0x3FFF); real 264B/784B cards are unaffected. Also fixed an oversized head-of-queue packet that could never fit blocking the whole queue (now dropped with an error).
- **P01: single send over 1MiB dropped the link while reporting success.** The receiver treated it as a protocol error and dropped the link and all data, while the sender reported success. The sender now splits large payloads into 262128B bridge frames (16×0x3FFF, packet-aligned) before sending.
- **P02: `ir:u` single frame over 256KiB silently discarded.** The receiver now enqueues in slices and drains as it goes; the 256KiB cap only bounds buffering when nothing is consuming, and an active receive can consume arbitrarily large sends.

Note: an old-version peer sending a single frame over 1MiB still triggers a protocol-error link drop (fragmentation requires v7 on both sides); do not mix versions. Real cards are far below the threshold, so practical impact is low.

## v6 — 2026-12-29

Fixed two probe issues more likely to affect the real handshake; simulation gained 4 scenarios (S15–S18), now 26 scenarios, 20 passing / 0 ordinary failures / 6 probes pending; ASan/UBSan clean, protocol tests pass. GitHub commit `91ca6c4`, Actions build #7 succeeded; exe verified to contain the v6 fix strings and settings UI.

- **P03: network_id not updated after machine_id changed.** After the game changed its machine_id, received packets still carried the old id, and a game filtering by the new id would drop them. Now synced immediately.
- **P06: identical network_id after same-role negotiation.** When two Clients or two Hosts were misconfigured and negotiation flipped a role, both sides ended up with the same id. Game-explicit ids (`machine_id_explicit`, never overwritten) are now distinguished from role-default ids (re-derived from the effective role, Host=1 / Client=2); ids are cleared on savestate load and Finalize so they do not leak into the next session.

## v5 — 2026-12-28

First daily review after resuming, deep-diving disconnect/reconnect races. Protocol tests including a new reconnect-race simulation all pass; the patch applies cleanly to baseline `47578f8`; GitHub commit `5024457`, Actions build #6 succeeded, exe verified to contain the v5 strings.

- Old-connection callbacks had no identity: if the peer closed mid-write of a large packet and reconnected immediately, stale callbacks could close the new connection, evict its write queue, or cross data. Each connection now carries a generation token (LinkGeneration); stale callbacks discard themselves, the write queue is held by shared_ptr against dangling references, and connecting is re-entrancy-guarded.
- A mistyped Client address silently never connected: it now falls back to `127.0.0.1` and logs an error.
- Dual-instance instructions corrected: pick the receiving channel by event type, and keep both the infrared bridge and the local-wireless room open.

The distribution simulation was built the same day (22 scenarios, 14 passing / 0 ordinary failures / 8 probe failures P01–P08), and priorities were recalibrated: a real Gen 6 Wonder Card core is only 264B and the full version 784B, so the P01/P02 large-payload issues are unlikely to trigger in real distribution and rank below P03/P06/P07.

## v4 — 2026-12-25

- The infrared bridge toggle moved into product settings: Emulation → Configure → Network → Infrared Bridge at the bottom, modes Disabled / Host / Client, default address `127.0.0.1`, default port `24873`, persisted; restart each emulator after changing. The `AZAHAR_IR_BRIDGE*` environment variables still override.
- GitHub Actions build #5 succeeded; exe verified to contain the settings UI strings.
- Packaging fixes (exe unchanged): the dual-instance setup script and instructions aligned with the settings-toggle flow, spelling out the `Azahar-A\azahar.exe` (Host) / `Azahar-B\azahar.exe` (Client) paths to avoid launching the original folder's exe; script converted to CRLF.

## v3.1 — 2026-12-25

Same binary as v3, packaging fixes only: the dual-instance setup script actually generates the launch scripts, and the instructions describe the distribution/receiving flow (v3's instructions described generic trading/battling; do not use v3).

## v3 — 2026-12-24

Audit fixes for the distribution scenario; GitHub build #3 succeeded. Packaging was defective (setup script did not generate launch scripts, instructions off-topic) and has been superseded by v3.1 and later; do not use.

## v2 — 2026-12-23

- Fixed an audit-found clang++ compile failure; Actions build succeeded and the dual-instance Windows package was delivered.
- The bridge implements `ir:u` commands and `ir:USER` peer forwarding over TCP port 24873; protocol unit tests pass.

## Pending probes

- **P04**: data received before RequireConnection already reports connected.
- **P05**: stale packets remain in the guest buffer after the peer disconnects.

The correct semantics for both need confirmation from real logs before changing. The infrared in-game distribution chain has not been verified with an infrared event; without real logs perfection cannot be guaranteed, and the simulation only proves protocol-layer coverage.
