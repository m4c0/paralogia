#include "test-battle.com.shd.h"

#if HLSL
StructuredBuffer<glb_t> b0 : register(t0);
StructuredBuffer<sqr_t> b1 : register(t1);
#endif
#define B0 B(const device glb_t * b0)
#define B1 B(const device sqr_t * b1)

struct vs_out {
  float4 pos POS;
  float4 colour LOC(0); 
};
struct fs_out {
  float4 colour TGT(0);
};

vertex vs_out vs_main(B0 B1 uint vid VID, uint iid IID) {
  float2 fp = float2(vid & 1, (vid >> 1) & 1);

  float2 p = mix(b1[iid].from, b1[iid].to, fp);

  float ax = aspect(b0[0].scr_sz.x, b0[0].scr_sz.y);
  float ay = aspect(b0[0].scr_sz.y, b0[0].scr_sz.x);
  p = (p - b0[0].trans) / (b0[0].scale * float2(ax, ay));

  float4 c = float4(
    (b1[iid].colour >> 24) & 0xFF,
    (b1[iid].colour >> 16) & 0xFF,
    (b1[iid].colour >> 8) & 0xFF,
    b1[iid].colour & 0xFF
  ) / 256.f;

  vs_out res;
  res.pos = float4(p * float2(1, -1), 0.0f, 1.0f);
  res.colour = c;
  return res;
}

fragment fs_out fs_main(vs_out vs IN) {
  fs_out res;
  res.colour = vs.colour;
  return res;
}

