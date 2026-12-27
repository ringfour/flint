# Patch inventory

All revisions and release checksums live in [versions.env](versions.env). The numbered filenames are the application order. The series reproduces the working g43 source differences. Independent necessity of every geometry change has not been established. No upstream submission has been made.

## Fieldwork Lighter 0.13.11

- 0001 is the standalone local SocketCAN configuration. Linux 6.18.52 has modules disabled here. Netlink and bit timing are explicit. The three USB drivers depend on the USB stack already present. Check the resolved configuration in scripts/kernel, then run tests/can.sh and tests/vxcan.sh in disposable namespaces. Retire when upstream builds the same features in.
- 0002 changes the build.rs archive check and link target to FlintICD. scripts/host and scripts/link replace the upstream GPU build invocation. The static dispatch adapter negotiates ICD interface 5 through 7. A dynamically loaded private driver failed validation in the original signed host. Test static-check, symbol audit, the VM log and the guest renderer. Remove when Lighter provides this backend.
- 0003 refreshes only the Linux patch context in 0015, 0020 and 0027 for the exact kernel tarball. The original series required fuzz. Check by applying all 57 kernel patches with fuzz disabled and booting Docker. Drop on an upstream context refresh.

Lighter sources retain their MIT/Apache notices. Linux derivative hunks retain GPL-2.0-only terms. The staged release includes Lighter's notices and licenses. No other CLI, network, USB, guest init or service code is patched.

## virglrenderer and Venus

Apply Lighter's own host/gpu/patches/0001-eventfd-on-macos.patch first. Its datagram wakeup serves the threaded fence poller. Retire when upstream provides a macOS equivalent. The local MIT 0001-metal-host.patch uses page-rounded shared storage and EXT_external_memory_host for mapped allocations, duplicates the backing FD for the VMM and leaves private memory with the ICD. The old Metal buffer path expected different import semantics. No artificial dma-buf capability. Test queue completion, EGL readback and sustained simultaneous workloads. Retire with equivalent upstream import, export and lifetime handling. Cross-device sharing and teardown races remain unqualified. Venus protocol 1.1.3 is unmodified.

## Mesa 26.3.3

The imported MIT patches come via [Steamac](https://github.com/fxgl/steamac/tree/3008834e2d6f0dcb533c2c678115f7b3b155deff/host/kosmickrisp/patches). See the individual patch headers and notices for authorship. Each group can be retired when its upstream replacement passes the indicated test.

| Patches | Origin and purpose | Regression |
|---|---|---|
| 0001–0008 | Junmin Lee, [!44786](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/44786). Indirect dispatch, geometry lowering, adjacency, feature exposure, primitive indices, fences and side effects | EGL geometry output and primitive count |
| 0009–0015 | Willie Abrams, [!44928](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/44928). Metadata, transform feedback, passthrough GS, stream selection, queries, byte-count draw and exposure | tests/gl-level.c with and without GS |
| 0016 | Willie Abrams, [!44929](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/44929). Private backing for imported tiled images | Depth and color readback |
| 0017 | Brian Misiak, [!44221](https://gitlab.freedesktop.org/mesa/mesa/-/merge_requests/44221). Distinct device-local memory type | Zink allocation and blit |
| 0018 | Local. Reject nil Metal shared events at creation. No timeout change | Allocation failure must surface as initialization failure |
| 0024 | Steamac. Carry offsets for single-texel buffer views | Nonzero offsets in compute |
| 0042 | Local adaptation of Steamac RGB32. Three R32 reads and size conversion | Signed, unsigned and float compute readback |
| images/d32s8.patch | Local MIT guest-only DRI config for XQuartz 32-bit depth and 8-bit stencil | RViz GLX visual selection on both Ubuntu releases |

No equivalent MR identified for other local patches. No game-specific guest stack imported. Keep the optional guest package separate until stock DRI selects the required visual.

## Display

Original local relay and proxy, MIT. Run python3 display/test_proxy.py and tests/smoke. The two-slot transport stays optional while XQuartz behavior and resource lifetime are evaluated. Retire if stock performance suffices.

Offer independent changes upstream in this order. Start with CAN and its test, discuss the static host integration with Fieldwork, submit generic driver fixes to their respective maintainers, then offer the relay if wanted. Rebase and remove patches only after qualification.
