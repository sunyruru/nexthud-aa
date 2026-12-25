// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
//
// Listening to nbt-aad's route guidance on its way to the KOMBI, as nbt-aad itself reads iDrive's list requests
// (milestone-7/src/cluster/ric_sniff.hpp, ported here without the C++ library): BPF records in, Ethernet frames, TCP
// segments, whole SOME/IP messages out. Nothing is sent and nothing on the head unit is changed: nbt-aad keeps talking to
// the KOMBI as it always does, so the cluster keeps its arrows, media, clock and track list.
//
// Freestanding and free of I/O (aa_qnx.cpp opens /dev/bpf, adapter_host.cpp a Linux packet socket).
#pragma once
#include "kombidec.h"

namespace sn {

using kd::u8;
using kd::u16;
using kd::u32;

// One TCP segment of an IPv4 packet. data points into the frame it was parsed from.
struct Seg {
  u32 src, dst, sport, dport, seq;
  bool syn, fin, rst;
  const u8 *data;
  u32 len;
};

// An Ethernet frame (with or without one 802.1Q tag) -> its TCP segment. False for anything else, for IP fragments and for
// frames too short for their own headers. A frame the capture cut short gives the bytes that are there.
inline bool parseTcp(const u8 *f, u32 n, Seg &s) {
  if (n < 14)
    return false;
  u32 o = 14, et = ((u32)f[12] << 8) | f[13];
  if (et == 0x8100) {
    if (n < 18)
      return false;
    et = ((u32)f[16] << 8) | f[17];
    o = 18;
  }
  if (et != 0x0800 || n < o + 20)
    return false;
  const u8 *ip = f + o;
  if ((ip[0] >> 4) != 4 || ip[9] != 6)
    return false;
  u32 ihl = (u32)(ip[0] & 15) * 4;
  if (ihl < 20)
    return false;
  if ((((u32)ip[6] & 0x1F) << 8 | ip[7]) != 0)  // not the first fragment
    return false;
  u32 tot = ((u32)ip[2] << 8) | ip[3], avail = n - o;
  if (tot > avail)
    tot = avail;
  if (tot < ihl + 20)
    return false;
  const u8 *t = ip + ihl;
  u32 doff = (u32)(t[12] >> 4) * 4;
  if (doff < 20 || ihl + doff > tot)
    return false;
  s.src = kd::be32(ip + 12);
  s.dst = kd::be32(ip + 16);
  s.sport = ((u32)t[0] << 8) | t[1];
  s.dport = ((u32)t[2] << 8) | t[3];
  s.seq = kd::be32(t + 4);
  s.syn = (t[13] & 0x02) != 0;
  s.fin = (t[13] & 0x01) != 0;
  s.rst = (t[13] & 0x04) != 0;
  s.data = t + doff;
  s.len = tot - ihl - doff;
  return true;
}

// SOME/IP messages out of the TCP segments of a few connections (one stream per source port, the least recent replaced).
// A retransmission is ignored (the part beyond what was seen is taken); after a missed segment, or bytes that are not a
// SOME/IP header, the stream starts again at the next segment (nbt-aad writes one request per send, so a segment start is a
// message start).
const u32 kStreams = 4;
const u32 kMaxMessage = 4096;
const u32 kStreamBuf = 8192;

struct Stream {
  bool used, synced;
  u32 port, next, stamp, n;
  alignas(8) u8 buf[kStreamBuf];
};

struct Sniffer {
  Stream s[kStreams];
  u32 tick;
  u32 segments, messages, repeats, gaps, junk;
};

inline void reset(Sniffer &z) {
  for (u32 i = 0; i < kStreams; i++) {
    z.s[i].used = false;
    z.s[i].n = 0;
  }
  z.tick = z.segments = z.messages = z.repeats = z.gaps = z.junk = 0;
}

inline Stream &stream(Sniffer &z, u32 port) {
  Stream *oldest = &z.s[0];
  for (u32 i = 0; i < kStreams; i++) {
    Stream &s = z.s[i];
    if (s.used && s.port == port) {
      s.stamp = ++z.tick;
      return s;
    }
    if (!s.used) {
      oldest = &s;
      break;
    }
    if (s.stamp < oldest->stamp)
      oldest = &s;
  }
  oldest->used = true;
  oldest->synced = false;
  oldest->port = port;
  oldest->next = 0;
  oldest->n = 0;
  oldest->stamp = ++z.tick;
  return *oldest;
}

// each(const u8 *message, u32 total, u32 sport): a whole SOME/IP message (16-byte header + body).
template <class F> inline void feed(Sniffer &z, const Seg &seg, F each) {
  if (seg.rst || (seg.fin && !seg.len)) {  // the connection ends: its stream is free again
    for (u32 i = 0; i < kStreams; i++)
      if (z.s[i].used && z.s[i].port == seg.sport)
        z.s[i].used = false;
    return;
  }
  if (!seg.len && !seg.syn)
    return;
  z.segments++;
  Stream &st = stream(z, seg.sport);
  const u8 *d = seg.data;
  u32 len = seg.len, seq = seg.seq;
  if (seg.syn) {
    st.n = 0;
    st.next = seq + 1;
    st.synced = true;
    if (!len)
      return;
    seq++;
  } else if (!st.synced) {
    st.next = seq;
    st.synced = true;
  }
  int dist = (int)(seq - st.next);
  if (dist < 0) {  // seen before, at least in part
    u32 skip = (u32)-dist;
    if (skip >= len) {
      z.repeats++;
      return;
    }
    d += skip;
    len -= skip;
  } else if (dist > 0) {  // a segment is missing
    z.gaps++;
    st.n = 0;
  }
  st.next = seq + seg.len;
  if (len > kStreamBuf - st.n) {
    z.junk++;
    st.n = 0;
    if (len > kStreamBuf)
      return;
  }
  for (u32 i = 0; i < len; i++)
    st.buf[st.n + i] = d[i];
  st.n += len;
  u32 o = 0;
  while (st.n - o >= 16) {
    const u8 *p = st.buf + o;
    u32 ml = kd::be32(p + 4);
    if (ml < 8 || ml > kMaxMessage || p[12] != 0x01) {  // not a SOME/IP header: start again with the next segment
      z.junk++;
      st.n = 0;
      o = 0;
      break;
    }
    if (st.n - o < 8 + ml)
      break;
    z.messages++;
    each(p, 8 + ml, seg.sport);
    o += 8 + ml;
  }
  if (o) {
    for (u32 i = o; i < st.n; i++)
      st.buf[i - o] = st.buf[i];
    st.n -= o;
  }
}

// The kernel-side packet filter (classic BPF, the layout of struct bpf_insn): TCP over IPv4 to one address, with or without
// one 802.1Q tag. Ports and the rest are checked here, after parseTcp.
struct Insn {
  u16 code;
  u8 jt, jf;
  u32 k;
};
const u32 kFilterLen = 15;

inline Insn stmt(u16 code, u32 k) {
  Insn i = { code, 0, 0, k };
  return i;
}
inline Insn jeq(u32 k, int self, int t, int f) {  // "if A == k go to instruction t, else to f", placed at instruction self
  Insn i = { 0x15, (u8)(t - self - 1), (u8)(f - self - 1), k };
  return i;
}
inline void kombiFilter(u32 ip, Insn *f) {
  f[0] = stmt(0x28, 12);  // A = ethertype
  f[1] = jeq(0x0800, 1, 2, 6);
  f[2] = stmt(0x30, 23);  // A = IP protocol
  f[3] = jeq(6, 3, 4, 14);
  f[4] = stmt(0x20, 30);  // A = destination address
  f[5] = jeq(ip, 5, 13, 14);
  f[6] = jeq(0x8100, 6, 7, 14);  // one VLAN tag: the same three checks, 4 bytes further on
  f[7] = stmt(0x28, 16);
  f[8] = jeq(0x0800, 8, 9, 14);
  f[9] = stmt(0x30, 27);
  f[10] = jeq(6, 10, 11, 14);
  f[11] = stmt(0x20, 34);
  f[12] = jeq(ip, 12, 13, 14);
  f[13] = stmt(0x06, 0xFFFF);  // take the whole packet
  f[14] = stmt(0x06, 0);       // drop
}

// The records of one read() from a BPF device: <header> <captured frame>, padded to `align` bytes (a power of two),
// repeated. The header is struct bpf_hdr on the 32-bit head unit, little-endian: 8 bytes of timestamp, the captured length
// at 8, the original length at 12, the header's own length at 16. That length is taken from the record (the kernel writes
// 18 bytes where a compiler pads the struct to 20: nbt-aad v1.9.58 dropped every packet on that).
const u32 kBpfHdrMin = 18;
inline u32 le32(const u8 *p) { return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24); }
template <class F> inline u32 bpfRecords(const u8 *buf, u32 n, u32 align, F each) {
  u32 o = 0, count = 0;
  while (n - o >= kBpfHdrMin) {
    u32 cap = le32(buf + o + 8), hl = (u32)buf[o + 16] | ((u32)buf[o + 17] << 8);
    if (hl < kBpfHdrMin || hl > n - o || cap > n - o - hl)
      break;
    each(buf + o + hl, cap);
    count++;
    u32 step = (hl + cap + align - 1) & ~(align - 1);
    if (step > n - o)
      break;
    o += step;
  }
  return count;
}

}  // namespace sn
