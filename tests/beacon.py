"""Emit a short-lived test receiver advertisement on one selected local interface.
Only tests discovery. No audio socket, no file writes, no automatic pairing.
"""
import argparse, socket, struct, time, ipaddress
ap=argparse.ArgumentParser()
ap.add_argument("interface", type=ipaddress.IPv4Address)
ap.add_argument("--seconds", type=int, default=10)
opts=ap.parse_args()
def label(name):
    return b"".join(bytes([len(x)]) + x.encode("ascii") for x in name.split("."))+b"\0"
def record(name, kind, data):
    return label(name)+struct.pack("!HHIH",kind,1,12,len(data))+data
typ="_dualmic._udp.local"
instance="rx-abcdef987654-DualMic Test."+typ
host="dm-abcdef987654.local"
advert=struct.pack("!6H",0,0x8400,0,1,0,2)
advert+=record(typ,12,label(instance))
advert+=record(instance,33,struct.pack("!HHH",0,0,12001)+label(host))
advert+=record(host,1,opts.interface.packed)
with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as s:
    s.setsockopt(socket.IPPROTO_IP,socket.IP_MULTICAST_IF,opts.interface.packed)
    s.setsockopt(socket.IPPROTO_IP,socket.IP_MULTICAST_TTL,1)
    s.setsockopt(socket.IPPROTO_IP,socket.IP_MULTICAST_LOOP,1)
    for _ in range(min(opts.seconds,60)):
        s.sendto(advert,("224.0.0.251",5353))
        time.sleep(1)

