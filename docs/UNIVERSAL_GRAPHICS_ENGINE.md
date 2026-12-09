# DroidDeck Universal Graphics Engine

## Status

Phase 0 (architecture and integration contract). This document is the implementation
baseline for the `feature/universal-graphics-engine` branch. It deliberately does
not add a second renderer or intercept Android applications outside DroidDeck's
Wayland session.

## Goal

Provide one per-game graphics policy for every game frame that reaches DroidDeck's
Wayland/Vulkan compositor. The policy coordinates the existing scaler, sharpening,
anti-aliasing, color, HDR, debanding and frame-generation paths. It must preserve
the compositor's zero-copy and synchronization paths whenever an effect is not
required.

"Universal" means independent of the game engine/API once the game's image is
imported by DroidDeck. It does not mean intercepting arbitrary Android surfaces,
other applications, or frames that bypass this compositor.

## Existing integration points

- `waylandcomp/src/vk_present.c` owns Vulkan device/swapchain state, imports client
  images (DMA-BUF, AHardwareBuffer and SHM), and submits the final presentation.
- `waylandcomp/src/effects_chain.c` owns the existing Vulkan post-processing
  resources and shader passes. It already supports Linear, Nearest, SGSR, FSR,
  FSR Fit, Sharpen, NIS and SGSR HQ, plus CAS, FXAA/SMAA, HDR, deband and image
  looks/effects.
- `waylandcomp/src/waylandcomp_jni.c` exposes individual graphics controls to
  `WaylandCompositor` through JNI.
- Frame generation is a separate existing path. The universal policy must
  coordinate with it, not silently reorder its before/after-generated passes.

## Target frame flow

1. Import the client frame using the existing DMA-BUF/AHardwareBuffer/SHM path.
2. Resolve the active game's graphics profile (global defaults plus per-game
   overrides).
3. Validate the profile against the current image format, dimensions, GPU and
   available Vulkan features.
4. Build an execution plan. A no-op plan must keep the current direct/zero-copy
   route; enabled passes use the existing effects chain.
5. Run spatial scaling and pre-generation effects in the established order.
6. Run frame generation when enabled and supported.
7. Run output-space/post-generation effects and present through the existing
   synchronization and swapchain code.
8. Record CPU/GPU timings and report unsupported or bypassed options without
   making the game session fail.

## Design constraints

- No CPU readback in the normal frame path.
- No unconditional intermediate image allocation or extra full-frame copy.
- No blocking JNI calls or Java callbacks from the render hot path.
- No Vulkan resource destruction while submitted work may still be pending.
- Device loss, unknown GPU completion, HDR format changes and swapchain recreation
  must retain their existing recovery/quarantine behavior.
- Every optional effect has a safe off/bypass path.
- Unsupported formats/features degrade gracefully; they must not crash the session.
- Per-game overrides must be isolated and reset when the active game changes.
- Keep frame generation ordering and resource lifetime rules intact.

## Implementation sequence

### Phase 1 — policy and capability model

Introduce a native graphics profile with validated values, explicit defaults and
capability reporting. Keep the current individual JNI setters working while the
new profile API is introduced. Add unit tests for validation and profile merging.

### Phase 2 — frame-path integration

Connect profile resolution to the compositor's frame boundary and build an
execution plan from actual source/output dimensions and Vulkan formats. Reuse
`effects_chain.c`; do not duplicate its shader implementations. Preserve the
plain-blit fast path when the plan has no active effects.

### Phase 3 — per-game controls

Expose a single profile API through JNI and persist global defaults plus per-game
overrides in the launcher. Existing settings remain backward-compatible and map
to the new profile.

### Phase 4 — adaptive performance

Use measured frame/GPU timings to optionally adjust only user-authorized quality
knobs (for example, scaling quality or effect resolution). Add hysteresis and
cooldowns to avoid oscillation. Never change frame-generation mode or image
quality silently.

### Phase 5 — validation

Build all supported Android ABIs, run native/unit tests, and validate on at least
one Adreno and one Mali device. Measure frame time, GPU time, latency, memory use,
and zero-copy retention with the engine disabled and enabled.

## Acceptance criteria

- Games rendered through the DroidDeck Wayland compositor use the same policy
  regardless of whether their frames originate from Vulkan, OpenGL translated by
  the compatibility layer, or another supported client path.
- With all options disabled, the engine adds no extra render pass, image copy,
  CPU readback or per-frame allocation.
- Enabling a feature uses the existing Vulkan effect implementation where one
  exists and reports unsupported combinations explicitly.
- A profile change is applied at a safe frame boundary.
- Existing frame generation, HDR, zero-copy, synchronization and device recovery
  behavior remains intact.
