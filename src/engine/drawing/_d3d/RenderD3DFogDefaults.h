#ifndef RENDER_D3D_FOG_DEFAULTS_H
#define RENDER_D3D_FOG_DEFAULTS_H

// Windows retains two near/far pairs. Only the platform copy has known
// users. The other override is inferred from the spacing of the device
// globals. The inclusion sites and variable names remain provisional.
static float g_renderFogOverride = 0.0f;
static float g_renderFogNear = 0.65f;
static float g_renderFogFar = 0.95f;

#endif
