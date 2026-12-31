# azahar-ir-bridge

An **infrared bridge patch** for [Azahar](https://github.com/azahar-emu/azahar) (Nintendo 3DS emulator): it forwards infrared communication (`ir:u` and `ir:USER`) between two Azahar instances over a local TCP connection, simulating two 3DS consoles with their infrared ports aligned.

Target scenario: replicating the Gen 6 / Gen 7 Local Distributor process — instance A runs the distributor software as Host, instance B runs a Pokémon game and receives via Mystery Gift. The event data decides whether distribution uses local wireless or infrared, so keep both channels open: choose "Get via Local Wireless" for local-wireless events and "Get via Infrared" only for infrared events.

## Current version

**v9** (2026-12-31), final release. Use the same version on both A and B. Back up saves before upgrading; when upgrading you can copy the old `Azahar-A\user` and `Azahar-B\user` folders over as-is.

v9 optimizes coalesced-frame parsing and bridge startup ordering, adds standalone protocol tests with CI, and pins the patch line endings. See [CHANGELOG.md](CHANGELOG.md) for details.

## Usage

1. Extract the Windows package and run the dual-instance setup script to create `Azahar-A` and `Azahar-B`. Do not play from the original `Azahar-IR` folder. Give the two instances different usernames and back up saves first. Install the distributor CIA and event data in A; put the Pokémon game and save in B.
2. In A (`Azahar-A\azahar.exe`), set Emulation → Configure → Network → Infrared Bridge to **Host** and save. In B (`Azahar-B\azahar.exe`), set it to **Client**, keep address `127.0.0.1` and port `24873`, and save.
3. **Restart both emulators** so the settings take effect (the bridge reads its configuration when first created).
4. Join the same Multiplayer room: A creates an Unlisted room, B connects directly to `127.0.0.1`. Keep both the infrared bridge and the local-wireless room open.
5. Make sure the date is within the event's distribution period (Azahar uses the PC date). Open the distributor in A (a black screen is normal), hold **X+Y** to start distribution, press **A** at the suspended prompt, and leave A running without loading a savestate.
6. In B, open Mystery Gift from the title screen and pick the receiving channel matching the event type. Confirm when the distribution is found and let the transfer finish without closing either instance. Afterwards, claim the gift from the deliveryman in a Pokémon Center, save, and check the Wonder Card album.
7. Whether it succeeds or fails, keep both `user\log\azahar_log.txt` files after closing the emulators; the logs show whether it stalled at connection, handshake, or transfer.

The `AZAHAR_IR_BRIDGE*` environment variables still override the settings, for scripted launches.

## Building

The patch is based on Azahar master `47578f8`. The Windows build is produced by GitHub Actions (see the repository's Actions runs); the resulting `azahar.exe` was verified to contain the infrared bridge settings UI and the corresponding version's fix strings.

## Verification status

- v9 adds standalone tests for the protocol header covering fragmentation, coalesced frames, length boundaries, queues, and connection generations. With Python 3.10+ and a C++20 compiler installed, run `python tests/run_protocol_tests.py --compiler g++` (or `--compiler clang++`). The **Test IR bridge protocol** GitHub Actions workflow runs the same tests.
- On Windows checkouts, `.gitattributes` keeps the patch in LF so `git apply` works. Bridge startup uses one-time initialization and registers the first callback before starting the network thread. Coalesced-frame parsing compacts the buffer at most once per read.
- The recorded distribution simulation result is 29 of 31 scenarios passing, 0 ordinary failures, and 2 probes pending confirmation (P04/P05), with ASan/UBSan checks passing. That simulation program was not committed to this repository, so its results cannot be reproduced with the standalone tests above.
- On 2026-12-31 the full in-game chain was verified on real hardware-equivalent conditions for a **local-wireless** Gen 7 event (distributor in A, Ultra Moon in B, gift received and claimable); stock Azahar can do the same for local-wireless events. The **infrared** in-game chain has not yet been verified with an infrared event, so it cannot be guaranteed. Which of `ir:u` / `ir:USER` the distributor and games actually use, the Initialize buffer size, and whether SetOwnMachineId is called can only be confirmed from real logs.

See [CHANGELOG.md](CHANGELOG.md) for what each version fixed.
