#!/bin/sh
# Only for the disposable QEMU boot, never run in a user's network namespace.
set -eu
/bin/ip netns add peer
trap '/bin/ip link del vx0 2>/dev/null || true; /bin/ip netns del peer' EXIT
/bin/ip link add vx0 type vxcan peer name vx1
/bin/ip link set vx1 netns peer
/bin/ip link set vx0 up
/bin/ip -n peer link set vx1 up
/bin/ip netns exec peer candump -T 5000 -n 1 -L vx1 >/tmp/peer &
pid=$!
sleep 1
cansend vx0 321#A1B2
wait "$pid"
cat /tmp/peer
grep -qi '321#A1B2' /tmp/peer
echo 'PASS VXCAN across two namespaces'
