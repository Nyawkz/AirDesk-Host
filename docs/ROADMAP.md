# AirDesk Host roadmap

## Milestone 0 — native proof of concept

- Windows executable built with CMake/MSVC.
- Local HTTP receiver page served by the Host.
- Primary-screen capture encoded as JPEG through Windows Imaging Component.
- Basic pointer movement and left-click injection.
- No cloud relay.

This milestone is intentionally a diagnostic prototype, not a production-quality low-latency display system. It uses periodic JPEG requests and is not expected to deliver 60 FPS.

## Milestone 1 — production stream

- Replace GDI polling with Windows Graphics Capture or Desktop Duplication.
- Add a hardware encoder (H.264 / HEVC where supported).
- Add WebRTC transport, congestion control and adaptive bitrate.
- Implement secure one-time pairing and explicit approval.
- Add keyboard events, pointer buttons, scroll and touch gestures.
- Expose FPS, quality, bitrate and display selection to the web client.

## Milestone 2 — true extended desktop

- Implement an IddCx indirect display driver.
- Package and sign the driver separately.
- Add safe install/uninstall and Windows recovery instructions.
- Expose virtual display resolution and refresh-rate configuration.

## Security gates

Before production use: TLS or a secure peer-to-peer transport, pairing authentication, origin checks, rate limits, LAN-only binding, explicit consent and input validation are required. The initial prototype uses plain HTTP on the local network and must never be port-forwarded to the internet.
