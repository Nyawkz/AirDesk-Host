# AirDesk Host

Native Windows companion for [AirDesk](https://github.com/Nyawkz/AirDesk).

The Host is responsible for capabilities that a browser cannot provide: Windows desktop capture, local session hosting, input injection and (in a separate driver package) virtual-display support.

## Current status

This repository is at the native foundation stage. The first milestone is a Windows-only local capture/control prototype. It is **not yet a production streaming release**. The production target is a WebRTC-based peer-to-peer transport with adaptive bitrate and a separately packaged IddCx indirect display driver.

## Build

Requirements:
- Windows 10/11 x64
- Visual Studio 2022 Build Tools with the Desktop development with C++ workload
- CMake 3.24+

Build with CMake:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

The GitHub Actions workflow builds the native executable on Windows and attaches it to tagged releases.

## Security

The Host must only be used on a trusted local network. The prototype control endpoint is not encrypted and must not be exposed to the public internet. Do not forward its port from a router.

## Roadmap

- [x] Native Windows project and CI build
- [ ] Windows Graphics Capture / Desktop Duplication capture pipeline
- [ ] WebRTC transport, hardware encoding and adaptive bitrate
- [ ] Secure QR/code pairing and explicit Host approval
- [ ] Touch-to-mouse and keyboard input
- [ ] IddCx virtual display driver for true extended desktop
- [ ] Signed installer and update channel

## Links

- Website: https://nyawkz.github.io/AirDesk/
- Website source: https://github.com/Nyawkz/AirDesk
- Releases: https://github.com/Nyawkz/AirDesk-Host/releases/latest

## License

MIT. See [LICENSE](LICENSE).
