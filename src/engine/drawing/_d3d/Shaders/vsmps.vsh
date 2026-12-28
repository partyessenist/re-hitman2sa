vs.1.1
// Four-weight matrix palette skinning for ZRenderD3DResource.
// The CPU uploads three rows per bone starting at c17.

; Input registers
; v0   position, implicitly extended with w = 1
; v1   three blend weights, also extended with w = 1
; v2   packed matrix offsets in D3DCOLOR channel order
; v3   normal
; v4   diffuse color
; v5   texture coordinates
; r0   weighted position
; r1   weighted normal

; Shader constants
; c0..c3    clip transform
; c4..c6    world rows supplied by the caller, unused here
; c7        (1, -1, 256, 0)
; c8..c13   three direction and color pairs
; c14       environment direction
; c15       front color
; c16       back color
; c17..c94  matrix palette
; c95       fog end and reciprocal range

// Keep the homogeneous coordinate throughout the weighted sum.
// Only xyz of r0 is updated by the four bone transforms.
sge r0.w, v0, v0

// Undo the D3DCOLOR channel order and scale the offsets.
// Each component addresses the first row of a bone transform.
mul r3, v2.zyxw, c7.z

// First influence initializes both accumulators.
mov a0.x, r3.x

dp4 r0.x, v0, c[a0.x + 17]
dp4 r0.y, v0, c[a0.x + 18]
dp4 r0.z, v0, c[a0.x + 19]
mul r0.xyz, v1.x, r0

dp3 r1.x, v3, c[a0.x + 17]
dp3 r1.y, v3, c[a0.x + 18]
dp3 r1.z, v3, c[a0.x + 19]
mul r1.xyz, v1.x, r1

// Second influence
mov a0.x, r3.y

dp4 r2.x, v0, c[a0.x + 17]
dp4 r2.y, v0, c[a0.x + 18]
dp4 r2.z, v0, c[a0.x + 19]
mad r0.xyz, v1.y, r2, r0

dp3 r2.x, v3, c[a0.x + 17]
dp3 r2.y, v3, c[a0.x + 18]
dp3 r2.z, v3, c[a0.x + 19]
mad r1.xyz, v1.y, r2, r1

// Third influence
mov a0.x, r3.z

dp4 r2.x, v0, c[a0.x + 17]
dp4 r2.y, v0, c[a0.x + 18]
dp4 r2.z, v0, c[a0.x + 19]
mad r0.xyz, v1.z, r2, r0

dp3 r2.x, v3, c[a0.x + 17]
dp3 r2.y, v3, c[a0.x + 18]
dp3 r2.z, v3, c[a0.x + 19]
mad r1.xyz, v1.z, r2, r1

// Remaining weight is 1 - x - y - z.
dp4 r4.w, v1, c7.yyyx

// Fourth influence
mov a0.x, r3.w

dp4 r2.x, v0, c[a0.x + 17]
dp4 r2.y, v0, c[a0.x + 18]
dp4 r2.z, v0, c[a0.x + 19]
mad r0.xyz, r4.w, r2, r0

dp3 r2.x, v3, c[a0.x + 17]
dp3 r2.y, v3, c[a0.x + 18]
dp3 r2.z, v3, c[a0.x + 19]
mad r1.xyz, r4.w, r2, r1

// Project the skinned position.
dp4 oPos.x, r0, c0
dp4 oPos.y, r0, c1
dp4 oPos.z, r0, c2
dp4 oPos.w, r0, c3

// Linear fog
// Recompute projected depth in a readable temporary.
// The scale comes from the current render state.

dp4 r5.x, r0, c2
add r0.x, -r5.x, c95.x
mul oFog.x, r0.x, c95.y

// Lighting uses the blended normal directly.
// Accumulate three directional contributions and the environment.
dp3 r2.x, r1, c8
dp3 r2.y, r1, c10
dp3 r2.z, r1, c12
dp3 r2.w, r1, c14
max r2, r2, c7.w

mul r0.xyz, r2.x, c9
mul r1, r0, v4

mul r0.xyz, r2.y, c11
mad r1, r0, v4, r1

mul r0.xyz, r2.z, c13
mad r1, r0, v4, r1

mul r0.xyz, r2.w, c15
mad r1, r0, v4, r1

add oD0, r1, c16

// Preserve the base texture coordinates.
mov oT0.xy, v5
