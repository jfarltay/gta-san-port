# Phase 2 — Android platform adapter foundation (steps 6–10)

This phase hardens the Android host boundary and native lifecycle. It does not claim the GTA game core is linked yet.

## Step 6 — lifecycle ownership
The native runtime now resets host-owned state on startup and exposes explicit host, surface, and stopped states. Invalid surface dimensions and calls after shutdown cannot promote the runtime to surface-ready.

## Step 7 — surface geometry and recreation
The runtime records drawable width/height only while a valid surface exists. Surface loss clears dimensions and returns to host-ready. A recreated surface can become ready again without carrying stale geometry.

## Step 8 — frame/input handoff
The frame boundary now records rendered-frame count and fixed-step clock ticks, and snapshots the latest touch/gyro/key input. This is an Android-to-engine handoff seam; it is not yet the GTA simulation tick.

## Step 9 — user-supplied game-data layout check
The mount service can validate the minimum expected directory entries:
- `data/gta.dat`
- `models/gta3.img`

Only file presence/type is checked. The app does not download, bundle, or provide proprietary Rockstar files, and this check does not mean the game has loaded them.

## Step 10 — native regression tests
The native test now exercises lifecycle transitions, surface dimensions, frame gating after surface loss, shutdown, and game-data layout validation. CI compiles and runs this test without requiring an Android device.

## Current limitation
The diagnostic GLES2 scene remains in the render worker. The upstream engine's RenderWare/plugin initialization and `CGame::Process()`/render path are still not invoked. Those require Android implementations of upstream platform dependencies and a verified plugin registration sequence.
