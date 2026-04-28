---
tags:
    - index
    - moc
    - speedometer
created: 2026-04-25
updated: 2026-04-25
status: active
---
# Speedometer Vault Index

Master index for the standalone LCD speedometer project for a 2002 Lexus IS300.

## Project Note

- [[10 Projects/Speedometer/project-map|Project Map]] — Overview and links to all clusters

## By Topic

### Hardware & Wiring
- [[30 Notes/hardware-knowledge|Hardware Knowledge]] — Car wiring specs, signal types, Pi 5 pin assignments
- [[40 References/signal-protection|Signal Protection]] — Voltage divider calculations, parts list
- [[10 Projects/Speedometer/implementation-notes|Implementation Notes]] — Hardware list, known blockers

### Firmware & Code
- [[30 Notes/firmware-architecture|Firmware Architecture]] — Build system, directory layout, design principles
- [[30 Notes/signal-processing|Signal Processing]] — Frequency measurement, conversion logic, test scenarios
- [[30 Notes/display-rendering|Display Rendering]] — TFT LCD rendering, gauge layout, color zones

### Data Flow
- [[10 Projects/Speedometer/architecture-overview|Architecture Overview]] — High-level system architecture
- [[30 Notes/data-pipeline|Data Pipeline]] — Pipeline stages, hardware signal flow

### Research
- [[20 Research/can-bus-protocol|Signal Protocol]] — VSS/RPM signal specs, connector pins, frequency ranges

### Archive
- [[90 Archive/conversation-backup-2026-04-21|Conversation Backup 2026-04-21]] — Build day log

## Project Status

| Item | Status |
|------|--------|
| Pi 5 firmware (C++) | DONE |
| Test mode with pulse generator | DONE |
| VSS wire color verification | BLOCKED — needs wiring diagram |
| VSS scaling factor confirmation | BLOCKED — needs service manual |
| Hardware procurement | PENDING |
| Live car testing | PENDING |

## Next Actions

See [[30 Notes/next-actions|Next Actions]] note for prioritized task list.

---
