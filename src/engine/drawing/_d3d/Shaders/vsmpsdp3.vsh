vs.1.1
// Matrix palette variant with a three-vector basis.
// The input declaration for this variant has not been recovered.

; Input registers
; v0     position
; v1     first three blend weights
; v2     packed matrix offsets
; v5     texture coordinates
; v6     first basis vector
; v7     second basis vector
; v8     third basis vector
; a0.x   current matrix offset

; c0..c3    projection
; c7        weight, index and color scales
; c8        light direction
; c16..     three rows per bone
; r0        accumulated position
; r1        first transformed vector
; r5        second transformed vector
; r6        third transformed vector

// Initialize homogeneous coordinates.

sge r0.w, v0, v0
mov r1.w, r0.w
mov r5.w, r0.w

// The packed offsets arrive in D3DCOLOR order.

mul r3, v2.zyxw, c7.z

// First influence
mov a0.x, r3.x

dp4 r0.x, v0, c[a0.x + 16]
dp4 r0.y, v0, c[a0.x + 17]
dp4 r0.z, v0, c[a0.x + 18]
mul r0.xyz, v1.x, r0

dp3 r1.x, v6, c[a0.x + 16]
dp3 r1.y, v6, c[a0.x + 17]
dp3 r1.z, v6, c[a0.x + 18]
mul r1.xyz, v1.x, r1

dp3 r5.x, v7, c[a0.x + 16]
dp3 r5.y, v7, c[a0.x + 17]
dp3 r5.z, v7, c[a0.x + 18]
mul r5.xyz, v1.x, r5

dp3 r6.x, v8, c[a0.x + 16]
dp3 r6.y, v8, c[a0.x + 17]
dp3 r6.z, v8, c[a0.x + 18]
mul r6.xyz, v1.x, r6

// Second influence
mov a0.x, r3.y

dp4 r2.x, v0, c[a0.x + 16]
dp4 r2.y, v0, c[a0.x + 17]
dp4 r2.z, v0, c[a0.x + 18]
mad r0.xyz, v1.y, r2, r0

dp3 r2.x, v6, c[a0.x + 16]
dp3 r2.y, v6, c[a0.x + 17]
dp3 r2.z, v6, c[a0.x + 18]
mad r1.xyz, v1.y, r2, r1

dp3 r2.x, v7, c[a0.x + 16]
dp3 r2.y, v7, c[a0.x + 17]
dp3 r2.z, v7, c[a0.x + 18]
mad r5.xyz, v1.y, r2, r5

dp3 r2.x, v8, c[a0.x + 16]
dp3 r2.y, v8, c[a0.x + 17]
dp3 r2.z, v8, c[a0.x + 18]
mad r6.xyz, v1.y, r2, r6

// Third influence
mov a0.x, r3.z

dp4 r2.x, v0, c[a0.x + 16]
dp4 r2.y, v0, c[a0.x + 17]
dp4 r2.z, v0, c[a0.x + 18]
mad r0.xyz, v1.z, r2, r0

dp3 r2.x, v6, c[a0.x + 16]
dp3 r2.y, v6, c[a0.x + 17]
dp3 r2.z, v6, c[a0.x + 18]
mad r1.xyz, v1.z, r2, r1

dp3 r2.x, v7, c[a0.x + 16]
dp3 r2.y, v7, c[a0.x + 17]
dp3 r2.z, v7, c[a0.x + 18]
mad r5.xyz, v1.z, r2, r5

dp3 r2.x, v8, c[a0.x + 16]
dp3 r2.y, v8, c[a0.x + 17]
dp3 r2.z, v8, c[a0.x + 18]
mad r6.xyz, v1.z, r2, r6

// Recover the fourth blend weight.
dp4 r4.w, v1, c7.yyyx

// Fourth influence
mov a0.x, r3.w

dp4 r2.x, v0, c[a0.x + 16]
dp4 r2.y, v0, c[a0.x + 17]
dp4 r2.z, v0, c[a0.x + 18]
mad r0.xyz, r4.w, r2, r0

dp3 r2.x, v6, c[a0.x + 16]
dp3 r2.y, v6, c[a0.x + 17]
dp3 r2.z, v6, c[a0.x + 18]
mad r1.xyz, r4.w, r2, r1

dp3 r2.x, v7, c[a0.x + 16]
dp3 r2.y, v7, c[a0.x + 17]
dp3 r2.z, v7, c[a0.x + 18]
mad r5.xyz, r4.w, r2, r5

dp3 r2.x, v8, c[a0.x + 16]
dp3 r2.y, v8, c[a0.x + 17]
dp3 r2.z, v8, c[a0.x + 18]
mad r6.xyz, r4.w, r2, r6

// Convert the light direction to the transformed basis.
//
// The three weighted vectors occupy r1, r5 and r6.
// Each dot product uses xyz only.
// The light comes from a single constant register.
//
// Normalize after all four influences have been accumulated.

dp3 r8.x, r1.xyzz, c8
dp3 r8.y, r5.xyzz, c8
dp3 r8.z, r6.xyzz, c8

// Normalize the light vector.
dp3 r8.w, r8, r8
rsq r8.w, r8.w
mul r8, r8, r8.w

// Bias and scale into the vertex color range.
add r8, r8, c7.x
mul oD0, r8, c7.w
mov oD0.w, c7.x

// Project the weighted position.
dp4 oPos.x, r0, c0
dp4 oPos.y, r0, c1
dp4 oPos.z, r0, c2
dp4 oPos.w, r0, c3
/* Output registers
oPos   homogeneous clip position
oD0    encoded direction with constant alpha
oT0    unchanged texture coordinates

Differences from vsmps.vsh

Matrix addressing
The first matrix starts at c16.
The other shader reserves c16 for a color.

The first weighted result uses v6.
The other two use v7 and v8.
The other shader instead transforms v3.

Color
There is no vertex color multiplier in this variant.
The fourth lane of c7 supplies the direction scale.
The other program uses that lane as its lower lighting bound.

Fog
This variant makes no fog output. */

// Base texture
mov oT0.xy, v5