#!/bin/bash
# In an ARM64 Linux container with qemu-system-arm, busybox-static, can-utils,
# iproute2, util-linux, cpio, gzip. No NIC, host devices or persistent disk.
set -euo pipefail
mkdir -p /tmp/initrd
cd /tmp/initrd
mkdir -p dev proc sys tmp run bin etc lib usr/lib
cp "$(command -v busybox)" bin/
for a in sh mount mkdir sleep cat grep rm poweroff;do ln -s busybox "bin/$a";done
for a in ip candump cansend; do
 exe=$(command -v "$a")
 cp "$exe" bin/
 for lib in $(ldd "$exe" |awk '/=> \//{print $3} $1~/^\//{print $1}');do
  mkdir -p ".$(dirname "$lib")"
  cp -L "$lib" ".$lib"
 done
done
cp /tests/{can,vxcan}.sh .
mkdir var; ln -s /run var/run
cat >init <<'INIT'
#!/bin/sh
export PATH=/bin
mount -t devtmpfs none /dev
mount -t proc none /proc
mount -t sysfs none /sys
mount -t tmpfs none /run
cat /proc/version
sh -ex /can.sh && sh -ex /vxcan.sh && echo FLINT_CAN_OK
poweroff -f
INIT
chmod +x init
find . |cpio --quiet -o -H newc | gzip >/tmp/root.gz
timeout 150 qemu-system-aarch64 -machine virt,gic-version=3 -cpu max -smp 2 -m 1024 -nographic -no-reboot -nic none -kernel /out/Image -initrd /tmp/root.gz -append 'console=ttyAMA0 rdinit=/init panic=1' |tee /tmp/boot
grep -q '^FLINT_CAN_OK' /tmp/boot
