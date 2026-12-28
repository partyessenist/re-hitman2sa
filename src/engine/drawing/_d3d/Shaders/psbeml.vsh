ps.1.0

// Read the bump map.
tex t0

texbem t1, t0

mul r0.rgb, v0, t1
+mov r0.a, v0

// Keep the incoming alpha while modulating the color.
// The two arithmetic operations issue together.
