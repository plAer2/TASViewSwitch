# TASSupport layout snapshots

`TASSupport` does not expose its playback state through a loader interface, so
`TASViewSwitch` reads its public `m_State` / `m_CurrentRecord` fields through
matching class declarations. Three layouts are known:

| Directory | TASSupport source | Author | Layout |
| --- | --- | --- | --- |
| `TASSupport2024-10/` | commit `159f70a71fe80de859c65fcb782ddc101a44f6f5` (2024-10-11) | `Gamepiaynmo & Kakuty` | 2024-10 |
| `TASSupport2024-12/` | commit `ac1705493179c208e1d7897cfe8f04a40539ff07` (2024-12-14) | `Kakuty & Gamepiaynmo` | 2024-12 |
| `TASSupport2025/` | commit `5452e1129b53018d1eea5fec9e51e79c87b3ae86` (2026-08-27) | `Kakuty & Gamepiaynmo` | 2025+ |

Only headers are vendored. TASSupport's implementation is not compiled,
linked or redistributed. Each directory keeps the MIT license of the source
project.

At load time the Mod probes the live TASSupport object against these layouts
using its default key-binding fields and the `m_State` range. If a future
TASSupport changes the fields, add its headers here, add a matching reader in
`src/`, and rebuild.
