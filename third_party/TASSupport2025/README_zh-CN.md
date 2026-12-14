# TASSupport 头文件

本目录文件复制自
[doyaGu/BallanceMods](https://github.com/doyaGu/BallanceMods/tree/main/TASSupport)
的 `TASSupport` 目录，commit 为
`5452e1129b53018d1eea5fec9e51e79c87b3ae86`（2026-08-27）。

- `TASSupport.h`
- `TASRecord.h`
- `Serializable.h`
- `physics_RT.h`
- `LICENSE`（MIT，Copyright (c) 2024 kakuty）

这里仅需要类声明；本 Mod 不编译、不链接、也不打包 TASSupport 的实现。由于
TASSupport 没有通过 Mod 间接口公开播放状态，本 Mod 引用这些头文件以读取
`TASSupport::m_State` 与 `TASSupport::m_CurrentRecord`。另外两个已知布局在
`TASSupport2024-10` 与 `TASSupport2024-12` 目录中。

如果 TASSupport 修改了这两个字段，请同步更新这些头文件并重新编译本 Mod。
