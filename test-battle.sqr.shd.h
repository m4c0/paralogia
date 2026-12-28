#include "test-battle.com.shd.h"

#if HLSL
StructuredBuffer<glb_t> b0 : register(t0);
StructuredBuffer<sqr_t> b1 : register(t1);
#endif
#define B0 B(const device glb_t * b0)
#define B1 B(const device sqr_t * b1)

struct vs_out {
  float4 pos    POS;
  float4 colour LOC(0); 
  float4 aabb   LOC(1); 
  float2 pp     LOC(2); 
  float2 radius LOC(3);
};
struct fs_out {
  float4 colour TGT(0);
};

vertex vs_out vs_main(B0 B1 uint vid VID, uint iid IID) {
  float2 fp = float2(vid & 1, (vid >> 1) & 1);

  float2 p0 = b1[iid].from;
  float2 p1 = b1[iid].to;
  float2 aa = min(p0, p1);
  float2 bb = max(p0, p1);

  float2 r = b1[iid].radius - float2(0, 0.0001);

  float2 pp = aa - r.x + fp * (bb - aa + 2 * r.x);

  float ax = aspect(b0[0].scr_sz.x, b0[0].scr_sz.y);
  float ay = aspect(b0[0].scr_sz.y, b0[0].scr_sz.x);
  float2 a = float2(ax, ay);
  float2 p = (b1[iid].flags & 1)
    ? pp / (300 * a)
    : (pp - b0[0].trans) / (b0[0].scale * a);

  float4 c = float4(
    (b1[iid].colour >> 24) & 0xFF,
    (b1[iid].colour >> 16) & 0xFF,
    (b1[iid].colour >> 8) & 0xFF,
    b1[iid].colour & 0xFF
  ) / 256.f;

  vs_out res;
  res.pos    = float4(p * float2(1, -1), 0.0f, 1.0f);
  res.colour = c;
  res.aabb   = float4(aa, bb);
  res.pp     = pp;
  res.radius = r;
  return res;
}

fragment fs_out fs_main(vs_out vs IN) {
  float2 p = vs.pp - (vs.aabb.xy + vs.aabb.zw) / 2;
  float2 dd = abs(p) - (vs.aabb.zw - vs.aabb.xy) / 2;
  float d = length(max(dd, 0)) + min(max(dd.x, dd.y), 0.);
  d = smoothstep(vs.radius.x, vs.radius.y, d);

  fs_out res;
  res.colour = float4(vs.colour.rgb, vs.colour.a * d);
  return res;
}

