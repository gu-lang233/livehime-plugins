# dsh-spout2 使用说明

## 1. 概述

`dsh-spout2` 是面向 **bilibili 直播姬** 的 Spout2 画面接收插件。它注册一个 OBS source：

- source id：`spout_capture`
- 中文显示名：`Spout2 捕获`
- 英文显示名：`Spout2 Capture`
- 类型：`OBS_SOURCE_TYPE_INPUT`（视频源），无 Qt 依赖

插件基于 Off World Live `obs-spout2-plugin` 1.9.0 的 Spout2 采集逻辑改写，
移除了依赖 Qt 与 OBS 前端的输出/滤镜部分，使其可以在直播姬自研前端中加载。

已在 **bilibili 直播姬 8.17.1.11402（libobs 32.0.4，64 位）** 中实测：

- 模块加载并注册 `spout_capture`；
- 无发送端时等待（日志 `No active Spout cameras`）；
- 启动 640×360 测试发送端后自动发现并渲染（日志 `rendering texture`）；
- 发送端退出后复位，重新启动后可再次接入；
- sidecar 配置运行时更新后立即重新接入发送端。

## 2. 安装文件

发行包 `dsh-spout2-v1.0.0.zip` 解压后包含 `dsh-spout2/` 目录：

| 路径 | 放到直播姬版本目录的 | 说明 |
|---|---|---|
| `plugins\dsh-spout2.dll` | `plugins\dsh-spout2.dll` | 插件主模块 |
| `plugins\SpoutLibrary.dll` | `plugins\SpoutLibrary.dll` | Spout2 64 位运行库，必须与主模块同目录 |
| `data\plugins\dsh-spout2\locale\en-US.ini` | 同路径 | 英文界面文本 |
| `data\plugins\dsh-spout2\locale\zh-CN.ini` | 同路径 | 中文界面文本 |

“直播姬版本目录”是包含 `livehime.exe` 的目录，例如
`D:\bilibili直播姬\livehime\8.17.1.11402`。

### 安装方法

**手动复制：**

1. 完全退出直播姬（以及插件管理器、OBS 等可能占用 DLL 的进程）。
2. 把解压目录中的 `plugins` 与 `data` 复制到直播姬版本目录；遇到同名文件选择覆盖。
3. 启动直播姬。

**通过直播姬插件管理器：**

1. 打开 `livehime_plugin_manager.exe`（项目：
   <https://github.com/gu-lang233/livehime-plugin-manager>）。
2. 在「插件管理」页点击「安装插件包...」，选择解压后的 `dsh-spout2` 目录。
3. 管理器会自动备份将被覆盖的文件，并把 DLL 与数据目录复制到直播姬。

安装插件只把模块放入直播姬目录，**不会自动添加场景源**。

## 3. 添加源与修改属性

插件本身没有独立配置窗口；新增源与修改属性统一通过直播姬插件管理器的「属性面板」页完成：

1. 退出直播姬。
2. 打开管理器并切到「属性面板」。
3. 插件模块选择 `dsh-spout2.dll`；
4. 属性类型选择 `Spout2 捕获 (spout_capture) [input]`；
5. 若场景中还没有该源，点击蓝色「添加到直播姬」；管理器会使用默认设置创建名为
   「Spout2 捕获」的源并加入当前场景；
6. 在「场景实例」下拉中选择已有实例，嵌入的 OBS 属性面板会显示属性；
7. 修改后点击面板右下角「应用到场景」。管理器会写回场景 JSON、备份原场景，并将
   `spout_capture` 的改动同步到 sidecar 配置文件；
8. 重新启动直播姬使新场景生效。

如果场景中没有该类型的实例，管理器会展示只读的默认设置预览；此时「添加到直播姬」可用。

## 4. 属性说明

### SpoutSenders（发送端）

- `usefirstavailablesender`（界面显示「使用第一个可用的来源」）：自动选择当前第一个活跃发送端。
- 或选择一个固定发送端名称；列表中会枚举当前活跃的 Spout 发送端。

### 合成模式

| 值 | 界面文本 | 说明 |
|---|---|---|
| 1 | 不透明 / Opaque | 使用不透明效果绘制，忽略 alpha |
| 2 | Alpha（旧版转换）/ Converted Premultiplied Alpha (legacy) | 使用预乘 alpha 效果 |
| 3 | 默认 / Default | OBS 默认效果（默认值） |
| 4 | 预乘 Alpha / Premultiplied Alpha | 使用预乘 alpha 混合（ONE, INVSRCALPHA） |

### 寻找新来源速率

检查发送端列表与重连的间隔（毫秒）：

| 界面文本 | 值（ms） |
|---|---|
| 疯狂 / crazy | 1 |
| 快 / fast | 100（默认） |
| 一般 / normal | 500 |
| 慢 / slow | 1000 |

## 5. 场景 JSON 与 sidecar 配置

### 场景 settings

场景 JSON 中源对象的 `settings` 使用 OBS 属性键名：

```json
{
  "spoutsenders": "usefirstavailablesender",
  "tickspeedlimit": 100,
  "compositemode": 3
}
```

管理器保存时会保留场景中未修改的字段与未知键。

### sidecar 配置文件（可选）

路径选择顺序：

1. 环境变量 `DSH_SPOUT2_CONFIG` 指定的文件；
2. 否则 `%LOCALAPPDATA%\dsh-spout2\settings.ini`。

文件为 UTF-8 文本（可带 BOM），每行 `键=值`，支持 `#` 或 `;` 注释：

```ini
sender=OBS
composite_mode=3
tick_speed_limit=100
```

键名与取值：

| sidecar 键 | 对应场景键 | 取值 |
|---|---|---|
| `sender` | `spoutsenders` | `usefirstavailablesender`、空值或固定发送端名 |
| `composite_mode` | `compositemode` | 1–4 |
| `tick_speed_limit` | `tickspeedlimit` | 1–60000（毫秒） |

读取规则：

- 源创建或调用 `update` 时，先应用场景 settings，再读取 sidecar；sidecar 中合法且非空的键会覆盖同类场景值；
- 插件渲染时约每 500 ms 检查一次 sidecar；检测到值变化后会重新初始化接收器并应用新值；
- 非法值、解析失败或文件不存在时，不覆盖当前值；
- 删除 sidecar 不会立即让运行中的源回退；需重启直播姬、重新创建源或重新应用场景设置，
  之后才会使用场景 JSON 中的值。

## 6. 发送端

任何能发布 Spout2 共享纹理发送端的程序都可以作为来源，例如：

- 安装 Spout2 输出插件的 OBS Studio（Tools → Spout Output Settings 等，视插件版本而定）；
- VTube Studio；
- TouchDesigner、Resolume 或其他 Spout 发送端。

发送端与直播姬需在同一个 Windows 桌面会话中运行，并使用 64 位 Spout2 运行库（本插件为 x64）。

**关于 OBS 原版 win-spout：** OBS 的 `win-spout.dll` 依赖 Qt6 与 OBS 前端的
`obs-frontend-api` 窗口/菜单，且同样注册 `spout_capture`，因此不能直接装进直播姬。
正确用法是让 OBS 负责发送（Spout Output），直播姬侧使用本插件接收。

## 7. 日志与排错

插件日志以 `[dsh-spout2]` 为前缀（位于直播姬日志中）。常见日志：

- `GetSpout() ok`：SpoutLibrary 初始化成功；
- `No active Spout cameras`：当前没有活跃发送端，源会按检查间隔继续等待；
- `Sender Name <name> not found`：固定发送端当前不存在；
- `Sender <name> is of dimensions 640 x 360`：发现发送端及其尺寸；
- `rendering texture`：已获取共享纹理并开始绘制；
- `Sender <name> has changed / gone away. Resetting`：发送端尺寸/格式变化或退出，正在复位；
- `sidecar config applied: ...`：sidecar 中的值有变化并已应用。

若预览没有画面：

1. 确认发送端正在运行并处于发送状态，名称与属性中的选择一致（或使用自动选择）；
2. 确认发送端与直播姬在同一桌面会话、同一显卡适配器可访问共享纹理；
3. 确认 `SpoutLibrary.dll` 与 `dsh-spout2.dll` 同目录；
4. 在管理器属性面板确认「合成模式」以及源是否在场景中可见、未被隐藏；
5. 尝试把检查间隔调小或重启直播姬后重新添加源。

## 8. 卸载

1. 完全退出直播姬；
2. 如使用了管理器，可在「插件管理」中选择 `dsh-spout2.dll` 并点击「删除所选」，
   管理器会把 DLL 与 `data\plugins\dsh-spout2` 移到备份目录；
3. 或手动删除直播姬版本目录下的：
   - `plugins\dsh-spout2.dll`
   - `plugins\SpoutLibrary.dll`（若没有其他插件使用）
   - `data\plugins\dsh-spout2\`
4. 可选删除 `%LOCALAPPDATA%\dsh-spout2\settings.ini`；
5. 若场景中已有 Spout2 源，可先在管理器中删除对应场景源/实例，或恢复添加前的场景备份，
   避免直播姬在启动时报告缺失的源插件。

## 9. 从源码构建

环境要求：Windows x64、Visual Studio 2022 MSVC x64 C++ 工具链、已安装 bilibili 直播姬、
Windows PowerShell 5.1 或 PowerShell 7；发行包与仓库已自带 OBS libobs 头文件、
SpoutLibrary 头文件/导入库/运行库。

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
```

如果脚本未自动找到直播姬：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1 `
  -LivehimeDir "D:\bilibili直播姬\livehime\8.17.1.11402"
```

脚本调用 `make_obs_lib.ps1`，用本机直播姬的 `obs.dll` 导出表生成 `build\obs\obs.lib`，
再用 `cl.exe` 编译 `plugins\spout2\src\dsh_spout2.cpp`；默认输出
`build\spout2\dsh-spout2.dll`。二次构建可加 `-SkipDeps`。

生成发行包：

```powershell
python .\scripts\package_release.py --out .\dist\dsh-spout2-v1.0.0.zip
```

## 10. 限制与注意事项

1. 仅实现 source：不提供 Spout2 输出或滤镜。
2. 当前按 libobs 32.0.4 头文件构建；直播姬更新后若 API/ABI 变化需同步更新并重新构建。
3. 直播姬升级或重装可能替换版本目录，需要重新安装插件文件。
4. `SpoutLibrary.dll` 必须与 `dsh-spout2.dll` 位于相同的 `plugins\` 目录。
5. sidecar 运行中轮询是近似 500 ms 的轮询式重载，而非事件通知。
6. 本项目与 bilibili、OBS Project、Off World Live、Spout2 作者无隶属关系。

## 11. 许可证与致谢

- 本项目：GNU General Public License v2.0（GPL-2.0-only），见仓库 `LICENSE`；
- Off World Live `obs-spout2-plugin` 1.9.0：GPL-2.0-only，Spout2 采集逻辑来源；
- OBS Studio 32.0.4 libobs 头文件：GPL-2.0-or-later；
- Spout2 / SpoutLibrary：BSD-2-Clause，Copyright (c) 2016-2023 Lynn Jarvis。

完整第三方声明见 `THIRD_PARTY_NOTICES.md` 与 `LICENSES/`。
