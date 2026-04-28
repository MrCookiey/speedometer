---
tags:
   - project-docs
   - planning
   - speedometer
created: 2026-04-21
updated: 2026-04-25
status: active
---
# Project Docs

High-level planning and domain knowledge documents.

## Overview

[[architecture-overview]] — High-level architecture of the system:
- Hardware layer: Pi 5 + TFT LCD + car wiring
- Signal type: analog/pulse (not CAN bus)
- Processing: frequency counting + conversion
- Output: TFT display + original cluster pass-through

## Pipeline Flow

[[data-pipeline]] — Detailed pipeline stages:
1. Raw signals arrive at instrument cluster via factory wiring
2. Pi 5 taps signals in-line (GPIO frequency counter / MCP3008 ADC)
3. Pulse frequency → speed_kph / RPM conversion
4. Clean data → TFT LCD display
5. Parallel pass-through to original cluster

## Implementation Status

[[implementation-notes]] — Hardware list and known blockers:
- Hardware: Pi 5 ($60), 3.5" TFT LCD ($10-15), MCP3008 ADC ($3-5)
- No external libraries needed — all Linux native
- Blockers: VSS wire color, VSS scaling factor, voltage level verification
- Testing strategy: synthetic pulses → hardcoded values → live car

## Wiring Protocol

[[can-bus-protocol]] — Signal protocol and data interpretation:
- VSS signal details (source, connector, type)
- RPM/Tach signal details
- MPX protocol limitations for other gauges

## Related Notes

| Note | Purpose |
|------|---------|
| [[architecture-overview]] | Architecture overview |
| [[data-pipeline]] | Pipeline stages and flow |
| [[implementation-notes]] | Hardware list, blockers, testing |
| [[can-bus-protocol]] | Signal protocol details |
| [[2002_to_2005_Wiring_Diagram.pdf]] | Factory wiring diagram |

---
