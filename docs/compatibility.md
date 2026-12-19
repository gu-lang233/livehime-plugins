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
| `dsh-python`（本仓库） | 1.1.0 | OBS input `dsh_python_script`（中文显示名「Python 脚本」） | 通过（属性宿主 + 真实直播姬 + 原 OBS 脚本） | 从仓库脚本构建 `dsh-python.dll`（193,536 B，SHA-256 `88AA2CEB…56892A2`）、`_obspython.pyd`（1,778,688 B）、`obspython.py`（525,619 B）；PE 确认主 DLL 仅延迟导入 `obs-frontend-api.dll`、不直接导入 `python313.dll`，pyd 导入 `obs.dll`/`obs-frontend-api.dll`/`python313.dll`。`props_host`：`--list`、示例脚本属性/按钮、原 `obs_netease_card.py` 预览加载并退出；剥离 `PATH` 的 Python 后自动探测 Python 3.13.5。真实直播姬 8.17.1.11402：完整运行未修改的 `obs_netease_card.py`，`obs_frontend_get_current_scene()` 解析到 `Scene 2_1`，合成的 `OBS_FRONTEND_EVENT_FINISHED_LOADING` 在 UI 线程（tid 22216）派发，创建 `网易云音乐卡片` browser_source 入场景并显示；HTTP `127.0.0.1:17890/` 返回 200；CDP 连接成功；timer 周期回调正常；优雅关闭执行 `script_unload` 无崩溃；场景持久化 20 个源、`Scene 2_1` 8 个 item（卡片 id 112，pos 576,351）；二次启动复用已有源不重复，再退出无异常。**未验证**：其他前端事件/save 回调/菜单/dock/推流控制、从 timer/工作线程直接增删场景项、所有 `script_tick`/信号/热键组合、小时级稳定性、非 8.17.1.11402 或非 3.13 x64。 |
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
- `dsh-python` 的脚本加载在属性 helper 进程中实际执行并写日志/调用按钮回调，修改脚本文件后可通过「重新加载脚本」在 helper 中重载；场景持久化仍由管理器保存后重启直播姬生效。v1.1.0 起 helper（进程名不是 `livehime.exe`）按设计跳过合成的 `FINISHED_LOADING`，因此依赖该前端事件自动建源的脚本只会在真实直播姬中创建源；helper 仍可显示脚本属性/按钮，且创建过 Python 线程的脚本退出不再挂起。

## dsh-python v1.1.0 真实直播姬实测（2026-12-19）

- 测试对象：`C:\Users\29613\Desktop\直播姬插件\livehime-plugin-manager\插件\netease-obs-card\obs_netease_card.py`（未修改；OBS Studio 中可正常运行的原脚本）。
- 原因定位：除新源 `script_path` 尚为空外，直播姬的 `obs-frontend-api.dll` 未设置 frontend callbacks，原生 `obs_frontend_add_event_callback` 为空操作、`obs_frontend_get_current_scene()` 返回空；另外直播姬的 `item_add` signal 会访问非线程安全的 bililive UI 代理，从 OBS timer/defer 线程直接 `obs_scene_add` 会访问冲突（dump 确认 AV `c0000005` 在 bililive 红黑树插入处），而直播姬没有 OBS `OBS_TASK_UI` handler；预览 helper 中脚本析构与模块卸载并发 `Py_Finalize` 还会死锁。
- 修复：启用 SWIG `ENABLE_UI` 绑定并编入 OBS 前端包装器；自研兼容层解析当前场景，借用直播姬窗口消息在 UI 线程异步合成一次 `FINISHED_LOADING`；仅在 `livehime.exe` 中合成，helper/`props_host` 跳过；用活动脚本计数避免并发终结并延后到进程退出；卸载时恢复窗口过程。
- 观测：16:12:08.138（UI 线程）`source '网易云音乐卡片' (browser_source) created` → `scene 'Scene 2_1' add item : '网易云音乐卡片'` → `[网易云卡片] 已创建浏览器源「网易云音乐卡片」→ http://127.0.0.1:17890/`；稳定运行 >50s；`CloseMainWindow()` 后进程全部退出，`[obs-scripting]: Unloaded python script: obs_netease_card.py`，无 `Application crashed`。
- 持久化：`%LOCALAPPDATA%\bililive\User Data\308129295\Scene Collection\support_group_collection.json` 29,712 B，20 个 sources，名称/UUID 无重复，`Scene 2_1` `settings.items` 8 项、`id_counter=112`，卡片项 `id=112,name=网易云音乐卡片,pos={576.0,351.0},scale={1,1},bounds={0,0},visible=true`，`source_uuid` 指向新卡片源 `9323c41b-060a-40cf-a0ff-bc0f7a4b86df`；无 dangling。`Python 脚本` 源保存了真实 `script_path` 与脚本默认值字段；用户原有 `浏览器` 源保留。二次启动与最终构建（193,536 B）再启动均保持稳定，不重复创建卡片。
- 降级项：直播姬不含 `obs-websocket`，原脚本日志 `obs-websocket 音量表不可用（[WinError 10061] ...），波形先用动画`；这是脚本内置的可选降级，不属于本插件故障。

## 未验证 / 不在保证范围

- 其他直播姬版本、其他 libobs 版本的加载、属性读取、场景写入与渲染；
- 转场实例的属性绑定、输出类型枚举与任何输出插件的运行；
- 依赖 OBS 前端、OBS 主窗口、完整视频管线或推流上下文的插件；
- OBS 的 `win-spout` 等输出插件作为**发送端**与直播姬同时运行的端到端自动测试（Spout2 协议层面兼容，实际组合请自行验证）；
- `obs-composite-blur` 在直播姬真实直播/预览画面中的滤镜渲染效果；
- `dsh-python` 中除 `obs_frontend_get_current_scene()` 与合成的 `FINISHED_LOADING` 之外的 OBS 前端行为：其他实时事件、save 回调、菜单/dock/主窗口、profile/场景集合切换、推流与录制前端控制；
- 在直播姬的 timer/tick/工作线程直接增删场景项（`obs_scene_add` 等只能在 UI 线程的初始化回调中安全调用）；所有 `script_tick`/信号/热键组合与小时级长时间运行；
- 非 Python 3.13 x64 或非直播姬 8.17.1.11402 宿主；以及 `obs-websocket` 实时音频表（直播姬默认不提供，脚本需降级或自行连接兼容服务）；
- 代码签名与受信任发布者信誉。

## 证据维护

新增验证时，请在本页补充宿主版本、libobs 版本、插件版本、测试环境、结论与未验证项，并注明日期。
报告问题时请提供：直播姬版本、libobs 版本、插件 DLL 的版本/哈希、复现步骤，以及脱敏后的日志；不要上传包含个人信息的场景 JSON。
