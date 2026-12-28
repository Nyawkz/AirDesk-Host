# First Windows Host prototype

This is an early local-network proof of concept, not the finished AirDesk streaming engine.

## Run

1. Download the executable from a verified GitHub Actions build artifact (a public Release will be published after the prototype is validated).
2. Run `AirDeskHost.exe` on Windows.
3. Copy the printed `http://LAN-IP:8765/` address into a browser on the same Wi-Fi network.
4. The Host asks whether remote mouse control should be enabled. The default is **No**.
5. Keep the console open while the receiver is connected. Press Ctrl+C to stop the Host.

If Windows Firewall asks, allow access only on a trusted Private network.

## Included

- Captures the primary Windows desktop using GDI BitBlt.
- Encodes each frame as JPEG using Windows Imaging Component.
- Serves a small receiver page over the local network.
- Receiver polls for frames and can send normalized pointer coordinates.
- Left-click and pointer movement are available only after the Host operator opts in at startup.

## Not included yet

- 60 FPS video, WebRTC, H.264/HEVC hardware encoding or adaptive bitrate.
- Secure QR/code pairing or receiver authentication.
- Keyboard, right-click, scroll or multi-touch gestures.
- Multiple display selection or true extended desktop.
- IddCx virtual display driver, installer, signing or automatic updates.

## Security warning

The prototype uses plain HTTP and has no receiver authentication. Anyone with access to the same reachable LAN endpoint can view the captured desktop. If remote mouse control is enabled, a device that can reach the endpoint can move and click the Host PC. Use only on a trusted private network, disable remote input unless needed, and never expose TCP port 8765 to the internet.
