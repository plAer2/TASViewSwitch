# TASSupport 2025 headers

These files are copied from the `TASSupport` directory of
[doyaGu/BallanceMods](https://github.com/doyaGu/BallanceMods/tree/main/TASSupport)
at commit `5452e1129b53018d1eea5fec9e51e79c87b3ae86` (2026-08-27).

- `TASSupport.h`
- `TASRecord.h`
- `Serializable.h`
- `physics_RT.h`
- `LICENSE` (MIT, Copyright (c) 2024 kakuty)

Only the class declaration is needed. `TASViewSwitch` does not compile or link
TASSupport's implementation and does not bundle it. The declaration is used to
read `TASSupport::m_State` and `TASSupport::m_CurrentRecord` because TASSupport
does not expose its playback state through an inter-Mod API. The other known
layouts are in the sibling `TASSupport2024-10` and `TASSupport2024-12`
directories.

If TASSupport changes those fields, update these headers and rebuild the Mod.
