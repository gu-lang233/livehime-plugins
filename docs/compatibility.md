# 兼容性矩阵

> 最后更新：2026-12-19  
> 本页只记录**有实测证据**的组合。未列出的宿主版本、插件或能力均视为未验证。

## 测试环境

- 宿主：bilibili 直播姬 **8.17.1.11402**（64 位）
- 宿主 libobs：**32.0.4**（`obs.dll` 导出 1,826 个符号；头文件来自 OBS Studio 32.0.4）
- 系统：Windows 11 23H2（build 22631），x64
- 参考工具：直播姬插件管理器 v1.0.0（Qt 6.8.3 + OBS 32.0.4 `OBSPropertiesView`）

测试环境为维护者本机环境；不同 GPU、驱动、直播姬安装方式或后台进程可能影响结果。

## 插件/组件矩阵

| 插件或组件 | 版本 | 类型 | 验证结论 | 已验证范围与备注 |
|---|---|---|---|---|
| `dsh-spout2`（本仓库） | 1.0.0 | OBS 视频源 `spout_capture`（中文显示名「Spout2 捕获」） | 通过 | 从干净仓库构建并在直播姬中加载；注册源；属性页读取/修改「SpoutSenders」「合成模式」「寻找新来源速率」；写回场景并同步 sidecar；一键添加到测试场景；使用 640×360 合成发送端验证发现、渲染、断开复位与重连。 |
| `dsh-python`（本仓库） | 1.0.0 | OBS input `dsh_python_script`（中文显示名「Python 脚本」） | 通过（属性宿主与加载生命周期） | 从仓库脚本构建 `dsh-python.dll`、`_obspython.pyd`、`obspython.py`；在直播姬 libobs 32.0.4 的 `props_host` 中注册源、创建实例、加载含中文路径的脚本；验证 `import obspython as obs`、`script_description/defaults/properties/load/update/unload`、脚本属性按钮、默认值与自定义设置合并、重新加载、卸载、`auto_load=false`、空路径、缺失脚本、无效 `python_home`；剥离 `PATH` 中的 Python 后仍能自动探测 Python 3.13.5 并运行；PE 确认 `dsh-python.dll` 不直接导入 `python313.dll`。**未验证**：全部定时器/tick/信号/热键回调、真实直播姬主循环中脚本的长时间运行、需要 OBS 前端或渲染上下文的 API。 |
| `obs-composite-blur`（第三方 OBS 插件） | 1.5.2 | OBS 滤镜 `obs_composite_blur` | 通过（仅管理器属性范围） | 在直播姬插件管理器中安装/移除 DLL 与数据目录并生成备份；属性页以只读模式预览 19 个属性；在测试场景中验证了修改 `radius`、`blur_algorithm` 后可保存，未知键保留。**未**验证该滤镜在直播姬中的实际画面渲染。 |
| OBS 原版 `win-spout` | 1.9.0 | OBS 插件（含 `spout_capture` 等类型） | 不通过（不可直接加载） | 在直播姬的 libobs 环境中用属性 host 工具加载失败：依赖 `Qt6Core`/`Qt6Gui`/`Qt6Widgets` 与 `obs-frontend-api`，LoadLibrary 错误 126；且与 `dsh-spout2` 同样注册 `spout_capture`。**不要**把 `win-spout.dll` 直接装进直播姬；应让 OBS 作为发送端，livehime 用 `dsh-spout2` 接收。 |

## 已验证的管理器行为（v1.0.0）

- 管理器从注册表自动找到直播姬版本目录（可手动浏览覆盖）；
- 插件管理页列出 `plugins\` 顶层 DLL，区分第三方模块、官方内置模块和辅助 DLL；
- 安装/卸载 DLL 与数据目录，备份到 `backup\<时间>-install|package|remove`；
- 属性页嵌入 `OBSPropertiesView`，加载直播姬 `obs.dll` 与该版本插件，支持默认属性只读预览、场景实例属性编辑、动态属性回调；
- 保存属性时只写变化字段，备份到 `backup\<时间>-props`，写临时文件后原子替换场景 JSON；
- 对 `[input]` 类型“添加到直播姬”：生成唯一源名、UUID、场景项 ID，更新 `id_counter`，备份到 `backup\<时间>-add-source`；
- 对 `spout_capture` 保存时同步 `%LOCALAPPDATA%\dsh-spout2\settings.ini`（sender / composite_mode / tick_speed_limit）；
- 直播姬运行中修改场景会先确认是否继续（默认否）；插件安装/删除在直播姬运行时直接拒绝。
- `dsh-python` 的脚本加载在属性 helper 进程中实际执行并写日志/调用按钮回调，修改脚本文件后可通过「重新加载脚本」在 helper 中重载；场景持久化仍由管理器保存后重启直播姬生效。

## 未验证 / 不在保证范围

- 其他直播姬版本、其他 libobs 版本的加载、属性读取、场景写入与渲染；
- 转场实例的属性绑定、输出类型枚举与任何输出插件的运行；
- 依赖 OBS 前端、OBS 主窗口、完整视频管线或推流上下文的插件；
- OBS 的 `win-spout` 等输出插件作为**发送端**与直播姬同时运行的端到端自动测试（Spout2 协议层面兼容，实际组合请自行验证）；
- `obs-composite-blur` 在直播姬真实直播/预览画面中的滤镜渲染效果；
- `dsh-python` 脚本在真实直播姬主循环中所有定时器、tick、信号、热键回调、长时间运行稳定性，以及非 Python 3.13 x64 或非 8.17.1.11402 宿主；
- 依赖 OBS 前端（`obs_frontend_*`、OBS 主窗口/菜单/dock）、OBS 工程或推流输出上下文的脚本 API；
- 代码签名与受信任发布者信誉。

## 证据维护

新增验证时，请在本页补充宿主版本、libobs 版本、插件版本、测试环境、结论与未验证项，并注明日期。
报告问题时请提供：直播姬版本、libobs 版本、插件 DLL 的版本/哈希、复现步骤，以及脱敏后的日志；不要上传包含个人信息的场景 JSON。
