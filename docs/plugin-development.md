# 直播姬插件开发与兼容指南（v0.1）

> 状态：v0.1 草案 · 最后更新：2026-12-19  
> 适用基线：bilibili 直播姬 **8.17.1.11402**（64 位，随附 libobs **32.0.4**），Windows 10/11 x64  
> 维护：`livehime-plugins` 社区项目。本文档不是 bilibili 官方文档，也不代表官方对 OBS 插件兼容性的承诺。

本文档面向为 bilibili 直播姬开发第三方插件的作者，也用于约束本仓库中的插件。
它记录两部分内容：

1. **宿主适配事实**：截至上述基线版本，直播姬与 libobs 的实测行为和已知限制；
2. **本仓库约定**：`livehime-plugins` 对目录、构建、发行、许可和测试的工程规范。

## 0. 文档约定

- **必须 / 不得（MUST / MUST NOT）**：本仓库的硬性要求，或缺少它就无法在基线环境工作的条件。
- **应当 / 不应（SHOULD / SHOULD NOT）**：推荐做法；偏离时应在插件的 `README` 或发行说明中解释。
- **可以（MAY）**：可选做法。
- 标记说明：
  - **【实测】**：在本仓库维护者环境中验证过的宿主行为，记录见 [`compatibility.md`](compatibility.md)。
  - **【约定】**：本仓库的工程约定，不是直播姬官方 API 保证。
  - **【限制】**：当前未支持、未验证或已知会失败的情况。

直播姬的插件加载方式和场景文件格式不是公开稳定的接口。本文档中的宿主事实仅对适用基线负责；
升级直播姬后必须按 [`compatibility.md`](compatibility.md) 重新验证，不能把旧版本的实测结论直接外推到新版本。

## 1. 范围与兼容性基线

### 1.1 目标插件形态

本仓库面向的是 **OBS 风格的 libobs 插件模块**：

- 模块实现 OBS 视频源（source）或滤镜（filter），使用 `obs_properties_t` 暴露属性；
- 在直播姬自带的 `obs.dll`（libobs 32.0.4）中注册类型，不使用 Qt/OBS 前端；
- 属性编辑统一交给 [`livehime-plugin-manager`](https://github.com/gu-lang233/livehime-plugin-manager)，插件不单独提供配置窗口（【约定】）。

### 1.2 非目标

- **不是完整 OBS 前端兼容层。** 依赖 `obs-frontend-api`、OBS 主窗口、OBS 场景列表对话框、完整视频/推流上下文或 Qt 界面的插件，不在兼容性保证范围内（【限制】）。
- 当前管理器的属性面板只针对 `[input]` 与 `[filter]` 场景实例；转场实例暂不支持绑定，输出类型不会出现在插件类型列表中（【实测】/【限制】）。
- 一键添加源只支持 `[input]` 类型（【实测】/【约定】）。
- 本文档不把 Spout2 的 sidecar 配置、某个插件的场景字段或内部实现当成所有插件的通用接口。

### 1.3 兼容性声明要求

每个插件在申请发布前，**必须**在 `README` 和 Release 说明中写明：

- 实测的直播姬版本、libobs 版本、Windows 版本与架构；
- 插件版本号、构建工具链；
- 已验证的能力（加载、注册、属性、渲染、场景写入等）和未验证项；
- 依赖的第三方运行库及许可证。

不得使用“兼容全部 OBS 插件”“支持所有直播姬版本”等未经验证的概括表述（【约定】）。

## 2. 模块加载与文件布局

### 2.1 安装目录

直播姬版本目录是包含 `livehime.exe` 的目录，例如：

```text
<LivehimeRoot>\livehime\<version>\
```

本仓库插件采用以下布局（【约定】，已在 8.17.1.11402 上验证）：

```text
<LivehimeVersionDir>\
  plugins\
    <module>.dll                 # 插件主模块
    <runtime-dependency>.dll    # 需要的辅助运行库，必须可被主模块定位
  data\
    plugins\
      <module>\
        locale\
          en-US.ini
          zh-CN.ini
```

- `<module>` **必须**与主 DLL 文件名（不含 `.dll`）一致；管理器和 locale 查找都以它为模块名（【约定】）。
- 主模块及其直接依赖（例如 `dsh-spout2.dll` 与 `SpoutLibrary.dll`）**必须**在同一个 `plugins\` 目录中随插件一起分发（【实测】）。
- 只有导出 `obs_module_load` 的 DLL 才会被识别为 OBS 模块；没有该导出的运行库属于辅助 DLL，不应作为插件模块单独安装（【实测】）。
- 插件**不得**假设进程当前工作目录就是直播姬目录；需要文件时使用模块数据目录或显式路径定位。

### 2.2 模块入口与本地化

标准模块应当使用 OBS 的模块声明和 locale 机制。例如 `dsh-spout2`（【实测】）：

```cpp
OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("dsh-spout2", "en-US")
```

并在 `obs_module_load()` 中注册源/滤镜类型（或调用 `obs_register_source`）。中文和英文界面至少提供
`data\plugins\<module>\locale\zh-CN.ini` 与 `en-US.ini`（【约定】）。

本地化键名必须与属性显示名、源类型显示名对应。例如 `dsh-spout2` 的 `sourcename="Spout2 捕获"`
对应 `obs_source_get_display_name` 的返回值「Spout2 捕获」；该显示名也是管理器“添加到直播姬”时
默认使用的源实例名（重名时管理器自动追加 ` 2`、` 3` 等）（【实测】）。

### 2.3 不得依赖 OBS 前端

插件及其被调用的属性回调**不得**依赖 OBS 的 Qt 前端或 `obs-frontend-api`（【实测】/【约定】）：

- 不创建或查找 OBS 主窗口、OBS 菜单、OBS 前端事件；
- 不链接 Qt；直播姬插件不需要 Qt 运行库；
- 不在属性回调中等待真实主窗口、推流或视频渲染上下文。

失败的典型例子是 OBS 原版 `win-spout.dll`（1.9.0）：它依赖 `Qt6Core` / `Qt6Gui` / `Qt6Widgets`、
`obs-frontend-api`，且同样注册 `spout_capture`。在直播姬的 libobs 环境中尝试加载时，因依赖无法解析
而失败（LoadLibrary 错误 126）（【实测】）。正确用法是把 OBS 的 Spout2 输出当作**发送端**，
在直播姬中使用本仓库的 `dsh-spout2` 接收，而不是把 OBS 的 `win-spout.dll` 直接装进直播姬。

### 2.4 类型 ID 与命名空间

- 新插件的 source/filter ID **应当**使用 `dsh_` 前缀（例如 `dsh_xxx_source`），并登记到
  [`plugin-registry.md`](plugin-registry.md)（【约定】）。
- 现有 `dsh-spout2` 保留 `spout_capture` 这一 ID，以兼容 OBS/Spout2 生态的常见类型名；这是已登记的兼容性例外（【约定】）。
- 不得在同一宿主进程中让两个模块注册相同的类型 ID（【实测】/【约定】）。`spout_capture` 与 OBS 原版 `win-spout.dll` 冲突，不能同时加载。
- 模块名、DLL 文件名、数据目录名属于公开兼容面；重命名必须提升版本，并在 `CHANGELOG` 和发行说明中说明迁移方式（【约定】）。

## 3. 属性模型与编辑兼容

### 3.1 使用标准 OBS 属性 API

插件**必须**通过 `obs_properties_t` / `obs_property_t` 暴露属性，让直播姬插件管理器的
`OBSPropertiesView` 来渲染和修改（【约定】）。当前已支持的标准控件包括列表、滑块、
复选框、文件选择、按钮、分组、说明文本等；属性的动态回调由 OBS 属性视图驱动（【实测】）。

- 属性名、说明、列表项与分组标题**必须**本地化；
- 列表值一经发布**应当**保持稳定，避免已有场景在升级后变义；
- 不提供独立的 Qt/Win32 配置窗口；插件自己的 README 指向管理器作为唯一属性入口（【约定】）。
- 不假设属性页运行在直播姬主渲染线程或真实输出场景中。管理器是在独立 helper 进程里用
  `obs_source_create_private` 创建私有实例来加载属性的（【实测】）；不依赖实际画面即可完成读取与修改的属性才可靠。

### 3.2 默认值、范围与占位值

- 所有属性**应当**提供合法默认值；管理器“添加到直播姬”会读取 `obs_get_source_defaults`（【实测】）。
- 数值型属性应当设置合理的最小值、最大值、步长和格式，并在插件更新/加载时再次校验。
- 如果某个插件沿用了无效的占位值（例如某些 OBS 滤镜为未启用功能提供的越界坐标默认值），插件**不得**
  因此拒绝加载或拒绝保存其他无关属性。
- 管理器只把**实际修改过**的字段写回场景 JSON；未改动且不在当前模式下有效的字段保持原样（【实测】）。
  插件仍需把缺省字段和异常旧值做容错处理。

### 3.3 动态回调与按钮

当 `OBSPropertiesView` 检测到属性变化时，会调用插件的 `obs_property_modified` 等回调，并可触发
`obs_properties_apply_settings` 刷新依赖属性；按钮会触发 `obs_property_button_clicked`（【实测】）。
实现回调时应当：

- 保持快速、无阻塞，不弹出依赖 OBS 前端主窗口的 UI；
- 文件选择类按钮使用 OBS/Qt 属性视图提供的标准文件对话框能力；不假设任意 OBS 内置对话框都可用（【限制】）；
- 对无效输入做静默纠正或返回属性错误信息，而不是让 helper 进程崩溃。

## 4. 场景数据与“一键添加源”约定

### 4.1 场景集合位置与识别方式

直播姬的场景集合通常位于（【实测】）：

```text
%LOCALAPPDATA%\bililive\User Data\<账号目录>\Scene Collection\*.json
```

管理器的属性页扫描这些 JSON 中的 `sources` 与 `filters`，按插件类型 ID 匹配实例并显示为
`[账号目录] 文件名.json › 源: 源名 [› 滤镜: 滤镜名]`（【实测】）。因此：

- 场景源/滤镜的 `id`（或 `versioned_id`）必须与插件注册的类型 ID 一致；
- 修改插件类型 ID 或模块名可能使已有场景实例失配，必须作为破坏性变更处理；
- 管理器当前不绑定转场实例，也不显示输出类型（【限制】）。

### 4.2 添加输入源（`[input]`）的约定

对输入源，管理器当前使用以下规则（【实测】，实现可参考管理器的 `addSourceToLivehime`）：

1. 用 `obs_source_get_display_name` 取默认源名；为空时退化为类型 ID。重名时追加 ` 2`、` 3` 等后缀，保证源名唯一。
2. 用 `obs_get_source_defaults` 取默认设置，构造完整的场景源对象（含版本信息、UUID、mixers、hotkeys 等字段）。
3. 以 `current_scene` 指向的场景为目标场景，生成新的场景项 ID：
   `new_item_id = max(旧 id_counter, 已用最大 item ID + 1)`；随后把场景的 `id_counter` 设为
   `new_item_id + 1`。场景项通过 `source_uuid` 引用新源。
4. 修改前备份场景文件，写临时文件后原子替换，并保留未识别字段。

插件作者应当保证默认设置能直接创建一个可用的实例；不要依赖用户在添加后再手工修复必填项。
新插件的源 ID 应遵循 [`plugin-registry.md`](plugin-registry.md) 的命名约定。

### 4.3 场景文件写入规则

场景 JSON 不是公开稳定 API，字段可能随直播姬更新变化（【限制】）。本仓库工具在读写时遵循（【约定】）：

- 以 UTF-8 JSON 读写，保留未识别的键和原有数组元素顺序；
- 修改前备份到 `backup\<时间戳>-<操作>\`；
- 先写临时文件，再用原子替换覆盖目标；
- 保留 `current_scene`、已有源 UUID、场景项 `source_uuid` 与 `id_counter` 的一致性；
- 修改属性时只合并发生变化的字段，不用插件默认值覆盖整个对象。

**关于直播姬运行中写入（【实测】/【约定】）：**

- 直播姬运行时，管理器会弹窗确认是否继续写场景（默认不继续）；即使继续写入，直播姬内存中的场景
  也不会自动热更新，且之后可能被直播姬重新保存时覆盖；
- 因此修改场景前**应当**先完全退出直播姬；写入后必须重新启动直播姬（或让直播姬重新加载场景）才能生效；
- 插件在直播姬运行期间不得绕过宿主去改写场景集合文件。

## 5. 可选 sidecar 配置（仅适用于声明支持的插件）

> 本节是 `dsh-spout2` 的插件专用扩展，**不是**所有直播姬插件必须遵循的宿主接口，也不是管理器对所有插件的通用行为。
> 如果另一个插件要使用类似机制，必须自行在 README 中写明格式、优先级、轮询周期和兼容性，并在管理器/插件两侧实现支持。

`dsh-spout2` 在场景 `settings` 之外支持（【实测】）：

- 路径优先级：环境变量 `DSH_SPOUT2_CONFIG`；否则 `%LOCALAPPDATA%\dsh-spout2\settings.ini`。
- 文本格式：UTF-8（允许 BOM），每行 `键=值`，支持 `#`、`;` 注释。
- 键映射：`sender` → `spoutsenders`；`composite_mode` → `compositemode`（1–4）；`tick_speed_limit` → `tickspeedlimit`（1–60000 毫秒）。
- 加载顺序：源创建/更新时先应用场景 `settings`，再由 sidecar 中合法且非空的键覆盖；
- 运行时：渲染路径约每 500 ms 检查一次 sidecar，值变化时重新初始化接收端；非法值或读取失败不覆盖当前值；
- 删除 sidecar 不会立即恢复为场景值，需重启直播姬、重建源或重新应用场景设置；
- 插件管理器保存类型为 `spout_capture` 的属性时，会同步写入该 sidecar（例如 `sender`、`composite_mode`、`tick_speed_limit`）；同步失败会提示，但不撤销场景保存（【实测】）。

sidecar 新键/新取值属于 `dsh-spout2` 的兼容面，修改时需在插件 CHANGELOG 中说明。

## 6. 构建、版本与发行规范

### 6.1 工具链与依赖

- 平台：Windows 10/11 x64，Visual Studio 2022 MSVC x64（`vcvars64.bat`）；
- 直播姬基线的 libobs 头文件：OBS Studio **32.0.4**（仓库 `third_party/obs/libobs/`）；
- 不把 `obs.dll`、直播姬本体、OBS 二进制或生成的 `obs.lib` 提交到仓库（【约定】）；
  构建脚本 `scripts/make_obs_lib.ps1` 从用户本机直播姬的 `obs.dll` 导出表生成
  `build\obs\obs.def` / `obs.lib`（【实测】）；
- 插件代码不链接 Qt；只有插件管理器自身使用 Qt（【约定】）。

当前仓库的 `scripts/build.ps1` 与 `scripts/package_release.py` 是针对 `dsh-spout2` 的参考实现，
其中插件路径、源文件名和输出文件名写死为 Spout2（【实测】）。新增插件时应当：

- 提供可重复的构建入口（新增 `scripts/build-<slug>.ps1`，或把根脚本参数化为按插件选择，需同步更新文档）；
- 在实现通用多插件构建前，不得在根 README 中把当前脚本描述成自动发现所有插件的通用构建器。

### 6.2 仓库目录与命名

本仓库约定（【约定】）：

```text
plugins/<slug>/                  # 插件目录（slug 为短名，如 spout2）
  src/                           # 插件源码
  include/                       # 插件私有配置头文件
  data/locale/*.ini              # 本地化，安装到 data/plugins/<module>/locale/
  docs/usage.md                  # 面向用户的使用说明
  docs/images/                   # 截图（只含必要界面，脱敏）
  README.md                      # 安装、属性、构建与许可摘要
  VERSION                        # 插件版本（SemVer）
third_party/                     # OBS 头文件、第三方 SDK 和许可证文本
scripts/                         # 构建、生成 obs.lib、打包脚本
docs/                            # 开发指南、兼容性矩阵、插件登记表
```

命名规则：

- 模块名/DLL 名：`<prefix>-<slug>`（现有：`dsh-spout2`）；
- 发布 Tag：`<slug>-v<semver>`（现有：`spout2-v1.0.0`）；
- 发行包：`<module>-v<semver>.zip`（现有：`dsh-spout2-v1.0.0.zip`），解压后顶层目录为 `<module>/`；
- 发行包内包含：`README.md`、`LICENSE`、`THIRD_PARTY_NOTICES.md`、`LICENSES/`、`CHANGELOG.md`、`VERSION`、`docs/`、`plugins/`、`data/`（不含编译中间产物和 `.git`）。

### 6.3 发行前检查（【约定】）

- 从干净工作区重新构建并运行测试；不得只上传手工改过的二进制；
- 更新 `plugins/<slug>/VERSION` 和 `CHANGELOG.md`；
- 在 [`compatibility.md`](compatibility.md) 新增或更新对应宿主版本、插件版本与证据；
- 重新生成 zip，记录字节数、条目数和 SHA-256；上传后在 GitHub Release 核对资产摘要；
- 发行说明包含：功能、安装、兼容性/限制、许可证与第三方声明、校验值、截图；
- 确认截图中不含直播姬界面中的个人信息、UID、房间号、聊天或场景名称；不确定时仅使用管理器界面截图。

## 7. 许可证与第三方合规

- 本仓库按 **GPL-2.0-only** 发布（根 `LICENSE`）。新增插件在未特别声明时适用同一许可证（【约定】）。
- 引入或改编第三方代码前，**必须**确认其许可证与本仓库分发方式兼容，并在 `THIRD_PARTY_NOTICES.md` 记录：
  上游项目、版本、原始文件、版权声明、许可证以及本项目的修改。
- 现有第三方组件（【实测】）：
  - Off World Live `obs-spout2-plugin` 1.9.0：GPL-2.0-only，`dsh-spout2.cpp` 采集逻辑的来源；
  - OBS Studio 32.0.4 `libobs` 头文件：GPL-2.0-or-later；
  - Spout2 / SpoutLibrary：BSD-2-Clause（Copyright (c) 2016–2023 Lynn Jarvis），发行时保留版权与许可文本。
- 不得把不属于本项目的 OBS/livehime 二进制、私有 SDK 或未授权的 `obs.lib` 放入发行包（【约定】）。
- 日志、场景 JSON、测试夹具和截图中不得包含个人身份信息、账号目录、真实 UID、房间号、私密聊天或未公开的测试环境信息；公开前应脱敏或改用合成夹具（【约定】）。
- 第三方插件（如 OBS 的 `obs-composite-blur`）只用于兼容性测试时，应注明其名称、版本和许可证，不得暗示为其官方分发。

## 8. 测试与发布门槛

### 8.1 必测项目

每个插件在发布前**必须**至少完成以下验证，并在 PR/Release 记录结果（【约定】）：

| 阶段 | 检查项 | 通过标准 |
|---|---|---|
| 构建 | 干净仓库按文档构建 | 生成预期的 x64 模块，无缺失依赖；记录编译器警告 |
| 加载 | 在目标直播姬 `obs.dll` 环境打开模块 | `obs_module_load` 成功，日志出现预期注册信息 |
| 类型 | 枚举 source/filter 类型与默认值 | 类型 ID、kind、显示名、默认设置符合预期 |
| 属性 | 只读默认预览 + 实例属性 | 控件、分组、本地化、按钮正常；动态回调不崩溃 |
| 保存 | 修改属性并保存到测试场景 | 只写入变化字段，保留未知键，生成备份，重启后生效 |
| 源创建 | 对 `[input]` 执行“添加到直播姬” | 源名唯一，UUID/场景项/id_counter 合法，重新打开场景可见 |
| 渲染/运行 | 在真实直播姬中使用插件 | 对功能正常路径和断开/重连路径进行人工验证并记录 |
| 异常 | 缺失发送端/依赖/错误输入、直播姬运行中写场景 | 有明确日志或提示，不崩溃、不静默损坏场景 |
| 迁移 | 安装/覆盖/删除/重新安装 | 备份存在，文件清理干净，重新安装可恢复 |
| 发行 | 校验 zip/哈希，解压到隔离目录重测 | 下载资产 SHA-256 与本地一致，解压后可加载 |

### 8.2 证据与版本矩阵

- 每个已发布版本在 [`compatibility.md`](compatibility.md) 中有一行或多行记录，注明宿主版本、libobs 版本、
  插件版本、验证结论和未验证项；
- 未列出的组合一律视为“未验证”，而不是“应该可用”；
- 每次直播姬更新后，先用最小测试（加载、属性读取、创建源、真实渲染）回归，再决定是否更新兼容性声明；
- 测试至少使用匿名/合成场景与合成发送端名称，避免把个人场景数据提交进仓库。

## 9. 已知限制与未验证范围

以下限制来自当前基线，不是永久结论（【限制】）：

- 只实测 Windows x64 上的直播姬 8.17.1.11402（libobs 32.0.4）；其他版本、Linux/macOS 均未验证。
- 属性面板依赖 OBS 32.0.4 的 `OBSPropertiesView` 源码与 Qt 6.8.3 运行库，只支持管理器已覆盖的属性类型与回调场景；
  依赖 OBS 前端、完整视频管线或真实主窗口的插件属性不保证能渲染或触发。
- 管理器只支持 `[input]`、`[filter]` 的场景实例绑定；不支持转场实例绑定；输出类型不出现在类型列表中；仅 `[input]` 可一键添加。
- 直播姬场景集合 JSON 为非公开格式，不同版本可能变化；管理器写回前必须重新扫描并按实际结构校验。
- 管理器/插件在直播姬运行中写入场景不会热更新，且可能被直播姬覆盖；推荐关闭直播姬后操作。
- `dsh-spout2` 只提供 Spout2 接收源，不提供输出/滤镜；OBS 原版 `win-spout.dll` 不可直接装入直播姬。
- 发布的可执行文件未做代码签名；SmartScreen 可能提示未知发布者。

## 10. 文档维护

- 本指南版本：v0.1（2026-12-19），随仓库根 `VERSION` 一同维护；
- 宿主升级或新增插件后，应同步更新本文件、[`compatibility.md`](compatibility.md) 与 [`plugin-registry.md`](plugin-registry.md)；
- 修改规范时在 `CHANGELOG.md` 记录变更；破坏性约定变更必须增加指南版本号；
- 相关文档：[根 README](../README.md)、[dsh-spout2 使用说明](../plugins/spout2/docs/usage.md)、[第三方声明](../THIRD_PARTY_NOTICES.md)。
