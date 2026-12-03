#!/usr/bin/env bash
# lab.sh - traceroute lab with only iproute2
# host <-veth-> [ns rtr] <-> dummy0 (10.0.1.0/24)
# Usage: sudo ./lab.sh <command>

NS=rtr
TARGET=10.0.1.5

need_root() { [ "$EUID" -eq 0 ] || { echo "run as root"; exit 1; }; }
inrtr()     { ip netns exec "$NS" "$@"; }

up() {
    ip netns add "$NS" || return 1
    ip link add veth-host type veth peer name veth-rtr
    ip link set veth-rtr netns "$NS"

    ip addr add 10.0.0.1/24 dev veth-host
    ip link set veth-host up

    inrtr ip addr add 10.0.0.2/24 dev veth-rtr
    inrtr ip link set veth-rtr up
    inrtr ip link set lo up
    inrtr sysctl -qw net.ipv4.ip_forward=1
    inrtr ip link add dummy0 type dummy
    inrtr ip addr add 10.0.1.1/24 dev dummy0
    inrtr ip link set dummy0 up

    ip route add 10.0.1.0/24 via 10.0.0.2
    echo "lab ready, target: $TARGET"
}

down() {
    ip netns del "$NS" 2>/dev/null
    ip link del veth-host 2>/dev/null
    ip route del 10.0.1.0/24 2>/dev/null
    echo "lab removed"
}

# back to baseline: connected route present, no special route, default MTU
clear_rules() {
    inrtr ip route del unreachable "$TARGET"/32 2>/dev/null
    inrtr ip route del prohibit    "$TARGET"/32 2>/dev/null
    inrtr ip route del blackhole   "$TARGET"/32 2>/dev/null
    inrtr ip addr del "$TARGET"/32 dev dummy0 2>/dev/null
    inrtr ip addr show dev dummy0 | grep -q 10.0.1.1 || inrtr ip addr add 10.0.1.1/24 dev dummy0
    inrtr ip link set dummy0 mtu 1500
}

case "$1" in
    up)       need_root; up ;;
    down)     need_root; down ;;
    reset)    need_root; clear_rules; echo "baseline: silent target (expect *)" ;;
    noroute)  need_root; clear_rules; inrtr ip addr del 10.0.1.1/24 dev dummy0
              echo "router has no route -> net unreachable (code 0)" ;;
    host)     need_root; clear_rules; inrtr ip route add unreachable "$TARGET"/32
              echo "route type unreachable -> host unreachable (code 1)" ;;
    admin)    need_root; clear_rules; inrtr ip route add prohibit "$TARGET"/32
              echo "route type prohibit -> admin prohibited (code 13)" ;;
    silent)   need_root; clear_rules; inrtr ip route add blackhole "$TARGET"/32
              echo "route type blackhole -> silent drop (expect *)" ;;
    arrive)   need_root; clear_rules; inrtr ip addr add "$TARGET"/32 dev dummy0
              echo "router owns $TARGET -> port unreachable (code 3), normal end of trace" ;;
    mtu)      need_root; inrtr ip link set dummy0 mtu "${2:-600}"
              echo "dummy0 mtu = ${2:-600}" ;;
    status)   need_root; inrtr ip route; inrtr ip addr show dummy0 ;;
    capture)  need_root; tcpdump -ni veth-host icmp ;;
    *) cat <<EOF
Usage: sudo $0 <command>
  up | down | status | capture
  reset     no special route, packets vanish (tests *)
  noroute   no route on router         -> code 0 (!N)
  host      unreachable route          -> code 1 (!H)
  admin     prohibit route             -> code 13 (!A)
  silent    blackhole route            -> * (no ICMP)
  arrive    target is local to router  -> code 3 (normal arrival)
  mtu [n]   set dummy0 MTU (for the !F test)
EOF
       ;;
esac
