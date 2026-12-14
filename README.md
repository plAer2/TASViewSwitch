# TASViewSwitch

[GitHub 仓库](https://github.com/plAer2/TASViewSwitch) · [发布页](https://github.com/plAer2/TASViewSwitch/releases)

面向 Ballance TAS 播放的“按帧换视角”原生 Mod（BML+ 0.3.x 的旧式 `IMod` 接口，产物扩展名为 `.bmodp`）。

它在 **TASSupport 正在播放 TAS 文件** 时，按照 cfg 中预先写死的帧号与角度，驱动原版相机系统的视觉朝向基准 `Cam_Orient`。视线跟随仍然完全由原版相机跟随脚本完成；本 Mod **从不写入 `Cam_OrientRef`、`Cam_Pos`、`Cam_Target`、键盘输入或物理**，所以 Mod 的视觉偏移不会改变控制方向。TAS 自带原版 Shift+左右镜头键仍按原版规则旋转操作方向；本 Mod 会在这类原版动画期间让出 `Cam_Orient`，避免自己的视觉偏移进入控制帧。这与 [ControlDirCamera](https://github.com/misiroqwq/BallanceMods/tree/main/ControlDirCamera) 的“视角不影响操作方向”思路一致。

> **版本范围（请先看）**
>
> - 本 Mod 使用 BML+ **0.3.x** 的旧式原生 Mod 接口；仓库中的 [TASSupport](https://github.com/doyaGu/BallanceMods/tree/main/TASSupport) 和 [ControlDirCamera](https://github.com/misiroqwq/BallanceMods/tree/main/ControlDirCamera) 也属于这一代接口。
> - **不适用于 BML+ 0.4.x / doyaGu/BallanceTAS 新框架 / Ballanced SDL**：0.4 改用了新的原生 Mod API，旧 `IMod` 二进制不能加载，0.4 也不再运行旧 TASSupport。
> - 支持 TASSupport 的 **2024-10、2024-12、2025+** 三种重写版布局（作者字符串含 `Kakuty`，即 doyaGu/BallanceMods 中的版本）。2024-10 对应 2024 年 10 月构建、日志显示 `TASSupport v0.3.0` 的常见整合包版本。旧版 2021 Gamepiaynmo TASSupport 的类布局不同，本 Mod 会检测到并保持不生效，详见下文。

## 满足的要求

1. **只在 TAS 文件播放模式生效**：通过 TASSupport 的播放状态判断；非 TAS 播放、未安装 TASSupport、TASSupport 版本不匹配时都不改变相机。
2. **可手动设置开关**：cfg 中的 `General.Enabled`（也可在 BML+ 的 Mod 菜单中改）。
3. **在 cfg 中写死切换次数、每次的角度和帧号**：
   - `Switch.Count`：总次数；
   - `Switch.Frame_i`：第 i 次在第几帧发生（1 起始，32 位有符号整数）；
   - `Switch.Angle_i`：第 i 次的水平角度变化（`-180` 到 `180`，单位度）。
4. **视觉与原版换视角一致，且不影响按键方向**：直接驱动原版视觉朝向基准 `Cam_Orient`，使用原版相机跟随系统产生惯性；`Cam_OrientRef` 保持不动。若 TAS 自带原版 Shift+左右镜头键，本 Mod 会让出原生动画的交接过程，避免自己的视觉偏移进入控制帧。

## 安装

1. 准备使用 TASSupport 的 BallancePlayer 环境（BML+ 0.3.x，Win32）。
2. 将 [`dist/TASViewSwitch.bmodp`](dist/TASViewSwitch.bmodp) 复制到游戏的 `ModLoader/Mods/`。
3. 确保 TASSupport 的 `.bmodp` 也在 `ModLoader/Mods/`，且使用下文“TASSupport 兼容性”所说的重写版。
4. 启动一次游戏。加载器会生成 `ModLoader/Configs/TASViewSwitch.cfg`，或把你提供的同名 cfg 读入。
5. 编辑 cfg（建议先退出游戏），然后重新启动游戏开始播放 TAS。

本仓库的 [`config/TASViewSwitch.cfg`](config/TASViewSwitch.cfg) 是一个可直接复制到 `ModLoader/Configs/` 的示例（含两次切视角）。

如果日志（`ModLoader/ModLoader.log`）中能看到 `Using TASSupport ... (layout ...)`、`N switch slot(s) configured, M valid`，以及播放时的 `Switch #i applied at TAS frame ...; visual target ...` 和 `Camera orientation sweep finished ...`，就说明规则已被读取并执行。若 TASSupport 没有被找到或版本不匹配，本 Mod 不会改变相机，并会在日志里说明原因。

## 配置

### cfg 格式

BML+ 0.3.x 的 cfg 不是 `[Section]` + `key=value` 的 INI，而是带类型标记的花括号格式：

```text
# 注释
General {

	B Enabled 1

}

Switch {

	I Count 3
	I Frame_1 1000
	F Angle_1 90.0

	I Frame_2 2000
	F Angle_2 -45.0

	I Frame_3 5000
	F Angle_3 180.0

}

Easing {

	I Ease_MS 250

}
```

- `B` 表示布尔（`0`/`1`），`I` 表示整数，`F` 表示浮点数。
- 属性名和类别名区分大小写，不能加空格。
- 类型标记不能省或混用；例如角度写成 `I Angle_1 90` 会被当作类型错误，在日志中提示并按 0 处理，不会自动转换成浮点数。
- 手工编辑文件后要**重启游戏**才会重新读取；游戏运行中通过 Mod 菜单修改则会立即生效。
- 动态生成的 `Frame_i` / `Angle_i` 也会出现在 Mod 菜单里；条目较多时直接在 cfg 中写更省事。
- **从 1.2.0 起删除了 `Ease_Overshoot`**。旧 cfg 中残留的这一行不会生效，可以删除。

### 字段

| 字段 | 类型 | 含义 |
| --- | --- | --- |
| `General.Enabled` | `B` | 总开关。默认 `1`。关闭时释放视觉偏移并交还原版相机系统。 |
| `Switch.Count` | `I` | 需要切换的总次数，有效范围 `0` 到 `256`。 |
| `Switch.Frame_i` | `I` | 第 i 次切换发生的 TAS 播放帧，必须 `>= 1`。 |
| `Switch.Angle_i` | `F` | 第 i 次的水平角度变化，必须在 `[-180, 180]` 内。正值、负值方向见下。 |
| `Easing.Ease_MS` | `I` | 完成 90° 视觉朝向旋转所需的时间（毫秒），按游戏时间计算。默认 `250`，即原版 360°/s；`0` 表示不让 `Cam_Orient` 逐帧过渡（原版相机跟随本身的惯性仍在）。 |

### 原版换视角的逆向结果

我们直接在这套 BML+ 0.3.4 + TASSupport 0.3.0 环境中记录了原版按镜头键时的实体轨迹。原版相机换向的实际机制是：

1. 复现 `Cam_Orient`（视觉朝向基准）绕世界 Y 轴线性旋转 90°，角速度恒为 **360°/s**，用时恰好 **0.25 秒**。这与 TAS 帧率无关：在 264fps TAS 中分 66 帧，在 132fps TAS 中分 33 帧（已分别实测）。
2. 在这 0.25 秒内，**`Cam_OrientRef` 保持旧朝向不动**。视觉旋转结束后约 2 帧，原版脚本才把 `Cam_OrientRef` 更新为新朝向；这也是社区观察到的“按下镜头键后约 0.25 秒操作方向才变化”。本机 264fps 实测中，视觉朝向从 201 帧开始变化，`Cam_OrientRef` 到 268 帧才跳到新值。
3. `InGameCam` 的位置与朝向由原版相机跟随脚本驱动，会滞后于 `Cam_Orient` 并平滑收敛，因此我们看到的“镜头惯性”和轨迹完全来自原版相机系统，而不是一个额外的弹簧。
4. 本机键盘数组的镜头键槽位（第 5 个，索引 4）实测绑定为左 Shift（`CKKEY_LSHIFT = 42`）；无论它在游戏设置里显示/重绑定为 Ctrl 还是 Shift，触发的是同一套视觉逻辑。

**本 Mod 的做法**：只按上述 360°/s 规律驱动 `Cam_Orient`，让原版镜头跟随脚本产生完整视觉轨迹；**永远不写 `Cam_OrientRef`**。实测直接驱动 `Cam_Orient`、保持 `Cam_OrientRef` 不动时，渲染相机的逐帧位置/朝向与原版转向完全一致（264fps 下 600 帧内最大位置差约 `5.6e-5`，132fps 下 500 帧内约 `5.2e-5`）。

因此：

- `Ease_MS = 250`（默认）就是原版速度；改成其他值会改变视觉朝向的扫描速度，不再严格等同原版。
- 缓动只作用于视觉朝向基准，**不参与**按键施力方向的计算。
- 时间基准是游戏时间（`CKTimeManager::GetLastDeltaTime()`），不是渲染帧率；TAS 播放快慢变化不会改变实际视觉时长。
- 如果上一次扫描尚未结束就触发下一次切换，会从当前视觉角度继续以相同角速度追新目标，不会跳变。

### 角度方向

正角度使相机**绕球向右转**（相机位置向球的右侧移动），负角度向左转；与 ControlDirCamera 的 `Camera_Position_Right` 同号。实际画面效果就是原版相机绕球水平旋转一个角度，俯仰、高度、FOV 不变。

各次角度是**增量**：目标角度是本次 TAS 播放到目前为止所有已发生切换的连续累加值（+90、+90、+90 = +270，视觉上等价于 -90），这样连续转向会保持同一方向。`Cam_Orient` 再按原版速度线性跟随这个目标。

### 帧号语义（重要）

`Frame_i = N` 表示 **TASSupport 已经处理完第 N 个 TAS 帧、其 HUD 显示 `#N` 的那一帧**。BML 的 `OnProcess` 在本帧相机脚本之后运行，因此本 Mod 会提前一帧读取规则，让配置在第 N 帧产生的相机轨迹与“在第 N 帧按下原版镜头键”完全一致；规则在当前 TAS 记录长度之后不会触发。

如果你习惯把 TAS 文件的第一帧编号为 0，请把编辑器中的帧号加 1 后填入。例如 TAS 文件第 0 帧（第一帧）对应 `Frame = 1`，文件帧号 999 对应 `Frame = 1000`。

### 多条规则的行为

- 帧号不要求按顺序填写，加载时会按帧号排序；同一帧有多条规则时全部生效（按 cfg 中的序号顺序累加）。
- 帧号小于 1 或角度超出 `[-180, 180]` 的条目会被忽略，并在 `ModLoader/ModLoader.log` 中记录警告；`Count` 仍按写入的值计算。
- `Angle_i = 0` 合法但不会改变画面。
- 每次 TAS 播放只应用每条规则一次；暂停后继续不会重复触发。
- 目标累计角度为 0（开始前或几次切换正好抵消）时，`Cam_Orient` 会先回到自然朝向；归零后本 Mod 不再写它，视觉交还原版相机系统。

### 播放/停止/开关状态

- TAS 播放开始：角度/规则指针归零，所有规则在新一次播放中重新生效。
- TAS 播放停止、离开/重置关卡：将 `Cam_Orient` 对齐回 `Cam_OrientRef`（视觉自然朝向）并释放；原版相机跟随仍会按自身惯性收敛。
- 游戏暂停时（`IsPlaying()` 为假）：保持当前视觉角度，冻结朝向扫描；恢复游戏后继续。
- `Enabled = 1` 时修改 cfg 中角度/帧号：立即按当前 TAS 帧重新计算累计目标，并从当前视觉角度继续跟随。
- `Enabled` 关闭时：释放视觉偏移并清零内部角度；关闭期间规则仍累计目标，但不再推进视觉扫描。再次打开时按当时累计目标重新扫过去，不会重播关闭期间错过的事件动画。

## 实现说明

### 为什么按键方向不变

Ballance 的球施力方向来自 `Cam_OrientRef`（控制参考框），而渲染相机的位置/朝向来自 `Cam_Orient` 及原版相机跟随脚本。TASViewSwitch 不创建替换相机，只做一件事：

1. 读取 `Cam_OrientRef` 的世界朝向；
2. 将其按当前扫描角度绕世界 Y 轴旋转；
3. 把结果写入 `Cam_Orient`（只写朝向，不写位置）。

`Cam_OrientRef`、`Cam_Pos`、`Cam_Target`、键盘状态、时间倍率和物理都没有被写入。原版镜头的俯仰、距离、FOV、弹簧/阻尼跟随、球位和遮挡关系全部保留。

TAS 文件自身录制的 Shift+方向键仍然是原版输入，仍会按原版规则在约 0.25 秒后改变 `Cam_OrientRef` 和操作方向。本 Mod 不拦截这些输入；当 Mod 正保持视觉偏移时，会暂时让出 `Cam_Orient`，让原版镜头动画和 `Cam_OrientRef` 交接完整按原版运行，之后再恢复自己的视觉偏移。如果希望整个 TAS 中操作方向始终保持关卡起始方向，请不要在 TAS 中使用原版镜头键，而改用本 Mod 的 `Frame_i`/`Angle_i`。

### 与原版 Shift 镜头键及变球器共存（1.2.1）

1.2.0 曾在真实的 `sr4.tas` 上出现“触发 trafo 后自然按键方向回到当前视角方向”的问题。实测定位结果：

- **变球器本身不会改控制帧**：把 `sr4.tas` 中两处原版 Shift 镜头键去掉后，对比“不切视角”和“第 1000 帧切 135°”两遍，球位置在 12,791 个共同帧上逐帧相同，`Cam_OrientRef` 在 trafo 前后也没有变化。
- 真正的原因是 `sr4.tas` 在 trafo 开始后不久（文件帧 10700）自带了一次原版 Shift+Left。它按原版规则要等约 0.25 秒后才把新朝向写入 `Cam_OrientRef`；这段时间正好落在 trafo 动画内，玩家不能操作，所以问题看起来像“trafo 完成后才出现”。
- 在 1.2.0 中，Mod 在整段原版镜头动画期间仍把 `Cam_Orient = Cam_OrientRef + 视觉偏移` 写回去，原版脚本结束时把带偏移的 `Cam_Orient` 交给了 `Cam_OrientRef`，于是 Mod 的视觉偏移混入了控制方向。
- 1.2.1 中，当 Mod 正在保持视觉偏移且检测到“`Cam_Orient` 自行变化、但 `Cam_OrientRef` 未变”时，会暂时停止写 `Cam_Orient` 并推进视觉扫描，让原版的 0.25 秒镜头动画和 `Cam_OrientRef` 交接照常完成；`Cam_OrientRef` 更新后，才重新按新的控制帧叠加 Mod 的视觉偏移。超时保护为 0.5 秒。

这保证原版镜头键仍按原版规则改变操作方向，而 Mod 的视觉偏移不会混入控制帧。原版对照验证（Mod 关闭 vs 在第 1000 帧加 135° 偏移）在包含两次 trafo 和两次原版 Shift 镜头键的 `sr4.tas` 上，16,197 个共同帧的球位置差异为 0。需要注意：在这些原版镜头动画的约 0.25 秒内，Mod 的视觉偏移会暂时退出，动画结束后重新叠加；这是为了不污染控制帧而做的取舍。

### 相机朝向的驱动方式

`m_YawRamp` 按 `Ease_MS` 换算出的角速度（默认 360°/s）线性推进当前角度。每帧用它计算出世界朝向并写入 `Cam_Orient`。原版 `InGameCam` 跟随脚本下一帧读取该朝向，产生与原版相同的相机位置滞后和朝向收敛。

为避免 BML 的 `OnProcess` 时序造成一帧延迟，Mod 会提前一帧应用规则，并把读取帧限制在 TAS 记录长度内。因此某个规则在第 N 帧产生的相机轨迹与在第 N 帧按下原版镜头键一致。

### TASSupport 兼容性

TASSupport 没有通过 BML+ 的 Mod 间接口公开“正在播放”或“当前帧”。本 Mod 的 `src/TASSupportBridge.*` 会读取它的公开字段 `m_State`、`m_CurrentRecord->GetFrameIndex()` 以及记录长度（2024-10 用 `GetLength()`，之后版本用 `GetFrameCount()`），因此必须选用与运行中的 TASSupport 完全一致的类布局。

已内置三种布局：

| 目录 | TASSupport 源码 | 作者字符串 | 典型版本 |
| --- | --- | --- | --- |
| `third_party/TASSupport2024-10/` | 2024-10-11 重写版 | `Gamepiaynmo & Kakuty` | 日志显示 `TASSupport v0.3.0` 的 2024-10 整合包 |
| `third_party/TASSupport2024-12/` | 2024-12-14 重构版 | `Kakuty & Gamepiaynmo` | 2024-12 之后的构建 |
| `third_party/TASSupport2025/` | 2025-05 以后 / 当前 main | `Kakuty & Gamepiaynmo` | 2025+ 构建 |

加载时 `TASSupportBridge` 会依次用**默认键位字段和 `m_State` 范围**探测运行中的 TASSupport 对象，只有探测通过的布局才会接管。2021 年的原始 Gamepiaynmo TASSupport 没有 `m_State`，作者也不含 `Kakuty`，会被拒绝并在日志中说明。若你更新了 TASSupport 且字段再次变化，需要把对应版本的 `TASSupport.h`/`TASRecord.h` 等头文件加入 `third_party/`、添加一个 `Read...` 适配文件并重新编译；不要直接删改现有适配。

### 与其他相机 Mod 的关系

本 Mod 直接写 `Cam_Orient`。其他同样操作 `Cam_Orient`/`Cam_OrientRef` 的 Mod，或把视口换成私有相机的 Mod（如 ControlDirCamera、TravelMode），可能会覆盖/隐藏本 Mod 的结果，不应同时启用。

## 构建

### 环境

- Windows + Visual Studio 2022（MSVC，Win32/x86）
- CMake 3.20+
- [Virtools SDK 2.1](https://github.com/doyaGu/Virtools-SDK-2.1)
- BML+ 0.3.x SDK。**推荐 BML+ 0.3.4 SDK**，这样编译出的 Mod 最低要求 0.3.4；用 0.3.14 SDK 也能编译，但加载器版本下限会相应变成 0.3.14。

### 命令

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A Win32 `
  -DCMAKE_PREFIX_PATH="C:/path/to/BMLPlus-SDK-v0.3.4-Release" `
  -DVIRTOOLS_SDK_PATH="C:/path/to/Virtools-SDK-2.1"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --prefix "C:/path/to/Ballance/ModLoader"
```

产物为 `build/Release/TASViewSwitch.bmodp`。`cmake --install` 会把它安装到 `<prefix>/Mods/`。

> 本仓库自带的 `dist/TASViewSwitch.bmodp` 是用 BML+ 0.3.4 SDK 编译的，目标是让同一个二进制可被 0.3.4 及之后的 0.3.x 加载器接受（已核对公开接口与导入符号）。若你的游戏只安装了 BML+ 0.3.14，也可以直接用 0.3.14 SDK 重新编译，行为相同。

### 测试

`tests/SwitchScheduleTests.cpp` 是纯主机端测试，覆盖：

- 帧号/角度范围校验与按帧排序；
- 同帧多规则、每条规则只应用一次、播放中重新计算；
- 累计角度归一化与连续累计方向；
- 原版 360°/s 的线性扫描在 264fps（66 帧）与 132fps（33 帧）下的帧数；
- 中途改目标、无过冲、`Ease_MS = 0`；
- 正角度时相机位置与朝向的旋转方向。

这些测试不启动游戏。仓库中的 `dist/TASViewSwitch.bmodp` 已通过编译；导出的 `BMLEntry`/`BMLExit`、x86 目标及对 BMLPlus.dll 的导入符号已在 0.3.4/0.3.10/0.3.14 SDK 的 Loader 导出表上做静态核对。

实机验证（BML+ 0.3.4 + TASSupport 0.3.0，2024-10 布局）：

- 264fps：原版镜头键轨迹与本 Mod 第 201 帧规则轨迹逐帧比对，相机位置最大差约 `5.6e-5`（世界单位），相机偏航差可忽略；`Cam_OrientRef` 在规则的整个视觉扫描和之后的数百帧内保持原值。
- 132fps：同项比对相机位置最大差约 `5.2e-5`，同样保持 `Cam_OrientRef` 不变。
- 控制方向对照：对同一段 `CSR_08.tas`，分别运行“不切视角”和“第 1000 帧切 90°”两遍，比较 3162 个共同帧的球位置（`Cam_Target`）：逐帧差异为 0；带切换的一遍相机朝向确实发生了 90° 变化，且 `Cam_OrientRef` 始终不变。这验证了视觉换视角不会改变按键驱动的球运动方向。
- 原版镜头键与 trafo 对照：在完整保留原版 `sr4.tas` 的情况下，运行“Mod 关闭”和“第 1000 帧切 135°”两遍，运行到第 16,000 帧以后，共比较 16,197 个共同帧，球位置逐帧差异为 0。这两遍都经过了两次 trafo（10698–11359、14209–14870）和两次原版 Shift 镜头键（10700、14212）；这证明 Mod 的视觉偏移没有进入控制帧，原生镜头键的行为与未启用 Mod 时一致，trafo 本身也不会改变控制帧。
- 最终 1.2.1 构建在游戏内用用户当前 cfg（`Frame_1 = 1000`、`Angle_1 = 135`）运行原版 `sr4.tas` 到 TAS 播放结束：日志确认 Mod v1.2.1 正常加载、第 1000 帧切换生效，两处原版 Shift 换视角都被检测并正确让出、恢复。

## 目录

```text
TASViewSwitch/
  CMakeLists.txt
  config/TASViewSwitch.cfg         # 可直接使用的 cfg 示例
  src/
    TASViewSwitch.cpp/.h           # Mod 生命周期、原生视觉朝向驱动
    TASSupportBridge.cpp/.h        # 读取 TASSupport 播放状态/帧号/长度
    TASSupportLayouts.h            # 三种 TASSupport 布局的公共声明
    TASSupportState2024_10.cpp     # 2024-10 布局读取
    TASSupportState2024_12.cpp     # 2024-12 布局读取
    TASSupportState2025.cpp        # 2025+ 布局读取
    SwitchSchedule.h               # 规则校验、排序、累计
    YawRamp.h                      # 原版 360°/s 线性朝向扫描
    YawMath.h                      # 偏航数学
  tests/SwitchScheduleTests.cpp
  third_party/TASSupport2024-10/   # 2024-10 TASSupport 类声明（MIT）
  third_party/TASSupport2024-12/   # 2024-12 TASSupport 类声明（MIT）
  third_party/TASSupport2025/      # 2025+ TASSupport 类声明（MIT）
  dist/TASViewSwitch.bmodp         # 已编译的原生 Mod
```

## 已知限制

- 仅横向（绕世界 Y 轴）偏航，不支持俯仰/滚转变化。
- 原版镜头键每次固定转 90°；本 Mod 允许任意角度，但统一使用原版 360°/s 角速度（180° 需要 0.5 秒）。
- TAS 自带的原版 Shift+左右镜头键仍会按原版规则改变 `Cam_OrientRef` 和操作方向；本 Mod 会暂时让出 `Cam_Orient` 使交接保持原版，再恢复自己的视觉偏移。若希望操作方向始终是关卡起始方向，请从 TAS 中移除原版镜头键，只用本 Mod 的 `Frame_i`/`Angle_i`。
- `Ease_MS` 不等于 250 时，视觉朝向扫描速度不再与原版一致；原版相机跟随的惯性和滞后仍由游戏自身产生。
- 依赖 TASSupport 重写版的公开成员布局；已适配 2024-10、2024-12、2025+，但不兼容 2021 旧 Gamepiaynmo TASSupport、BML+ 0.4、doyaGu/BallanceTAS 新框架、Ballanced SDL。
- 与其他操作 `Cam_Orient`/`Cam_OrientRef` 或替换视口相机的 Mod 可能冲突。

## 参考与致谢

- [doyaGu/BallanceModLoaderPlus](https://github.com/doyaGu/BallanceModLoaderPlus) — Mod 接口、配置与相机相关示例
- [doyaGu/Ballanced](https://github.com/doyaGu/Ballanced) — Ballance 逆向源码工程（运行时与行为构建块）
- [doyaGu/BallanceMods — TASSupport](https://github.com/doyaGu/BallanceMods/tree/main/TASSupport) — TAS 播放状态与帧号语义
- [misiroqwq/BallanceMods — ControlDirCamera](https://github.com/misiroqwq/BallanceMods/tree/main/ControlDirCamera) — 自定义相机绕球旋转与“视角不影响操作方向”的参考
- [Ballance Wiki — 视角](https://ballance.jxpxxzj.cn/index.php?title=%E8%A7%86%E8%A7%92) — 原版 90° 换视角与镜头惯性的大众观察记录
- [emdzej/openballance — Camera](https://github.com/emdzej/openballance/blob/main/docs/guide/theory.md) — 原版相机由两组弹簧跟随器驱动的说明

`third_party/TASSupport*` 内的文件版权归其原作者所有，许可见各目录下的 `LICENSE`。

## 变更记录

- **1.2.1**：修复在 Mod 持有视觉偏移时，TAS 自带的原版 Shift+左右镜头键把 Mod 偏移复制进 `Cam_OrientRef`、进而污染操作方向的问题；`sr4.tas` 中表现为 trafo 后方向异常。现在会检测原版镜头动画，让出 `Cam_Orient` 直到原版完成 `Cam_OrientRef` 交接，再恢复视觉偏移。验证确认 trafo 本身不改控制帧，且完整 `sr4.tas` 在 Mod 开启与关闭下的球轨迹逐帧一致。
- **1.2.0**：改为直接驱动原版视觉朝向基准 `Cam_Orient`，复用游戏原生的 360°/s 线性换向（90° / 0.25 s）和相机跟随惯性；保留原版 `Cam_OrientRef` 不动以保证按键方向不变。移除 1.1.0 的自定义弹簧与 `Ease_Overshoot`。`Ease_MS` 现在表示 90° 朝向扫描时长（250 = 原版）。
- **1.1.0**：曾加入自定义二阶弹簧缓动（250 ms、6% 过冲）；经实机逆向确认其与原版换视角机制不符，已在 1.2.0 替换。
- **1.0.1**：适配 TASSupport 的 2024-10、2024-12、2025+ 三种公开类布局；修复在 2024-10 版 TASSupport 上把 `CKKEY_SPACE`（57）误读为播放状态、导致 Mod 保持 inactive 的问题。
- **1.0.0**：首个版本。
