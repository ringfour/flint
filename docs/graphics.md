# Graphics and XQuartz

Stock X11 is the default. Start applications as foreground children so the session ends with the application. The relay uses a per-session random cookie on loopback and authenticates separately over the XQuartz launchd socket. Anyone with the mounted cookie has X11 client access. Only use trusted containers. No xhost changes.

```sh
flint probe
FLINT_DISPLAY=x11-mitshm flint probe
flint start docker --context lighter compose run --rm graphics
FLINT_DISPLAY=x11-mitshm flint start docker --context lighter compose run --rm graphics vkcube --c 120
flint start sh -c 'docker --context lighter run --rm --device lighter.sh/gpu=all \
  -e DISPLAY="$X11_DISPLAY" -e XAUTHORITY=/run/xquartz.auth \
  --mount "type=bind,src=$X11_AUTH_FILE,dst=/run/xquartz.auth,readonly" \
  -e VK_DRIVER_FILES=/usr/share/vulkan/icd.d/virtio_icd.aarch64.json \
  -e MESA_LOADER_DRIVER_OVERRIDE=zink -e LIBGL_KOPPER_DRI2=true \
  -e MESA_VK_WSI_DEBUG=sw,noshm flint-smoke:45 glxinfo -B'
flint stop
```

[compose.yaml](../compose.yaml) uses the Fedora 45 test image with distribution graphics packages. Set QT_QPA_PLATFORM=xcb for Qt if needed. Leave guest WSI on sw,noshm. Pixels still cross the VM socket. The experimental proxy translates eligible little-endian 24-depth, 32-bpp ZPixmap requests to local MIT-SHM 1.2 AttachFd and ShmPutImage. It reserves a private XID, translates sequence numbers and consumes completion events before slot reuse. Up to four connections use two 8 MiB slots each. Other paths use normal X11. A completion records server consumption only. Check for nonzero 'shm' counts. Use FLINT_DISPLAY=x11-stock for fallback. FLINT_TRACE_ERRORS=1 traces stock protocol error numbers. Run `flint stop` after an interrupted session. If Xauthority fails, verify XQuartz and xdpyinfo in the same login.

Run the triangle benchmark from the repository root. Choose `gl` or `vk`, followed by width, height and swap interval. Use `0` for uncapped rendering, `1` to request synchronization or `-1` for offscreen rendering. The measurements count completed application loops, not visible frames.

```sh
FLINT_DISPLAY=x11-mitshm flint start docker --context lighter compose run --rm \
  -v "$PWD/tests:/tests:ro" graphics /tests/triangle gl 1280 800 0
```
