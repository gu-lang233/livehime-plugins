# Changelog

## python-v1.1.0 — 2026-12-19

`dsh-python` 直播姬兼容性更新：补齐 OBS 前端绑定的常用子集，修复在真实直播姬中运行脚本、保存场景与退出的问题。

- **OBS 前端绑定**：用 SWIG 4.5.1 以 `-DENABLE_UI` 重新生成 `obspython.py` / `obspython_wrap.c`，导出 56 个 `obs_frontend_*` 封装函数与 `OBS_FRONTEND_EVENT_*` 常量；编入 OBS `obs-scripting-python-frontend.c`，移除原来的无 UI 存根。`dsh-python.dll` 与 `_obspython.pyd` 链接构建时由本机直播姬 `obs-frontend-api.dll` 生成的导入库；主模块对前端 DLL 使用延迟导入，并在 `obs_module_load` 时从 `obs.dll` 同目录预加载，兼容属性宿主/预览进程。
- **前端兼容层**（新增 `plugins/python/src/dsh_frontend_compat.cpp`）：
  - `obs_frontend_get_current_scene()`：优先从 libobs main canvas 的活动场景解析；直播姬就绪前回退读取直播姬自己的 `Preferences`（`h_scene_name` / `v_scene_name`）及场景集合 JSON 的 `current_scene`，返回 libobs 场景的强引用。
  - 直播姬的 `obs-frontend-api.dll` 虽存在，但未设置 frontend callbacks，原生 `add_event_callback` 只是报错空操作。兼容层在脚本注册回调时，借用直播姬主窗口的自定义窗口消息，把合成的 `OBS_FRONTEND_EVENT_FINISHED_LOADING` 派发到直播姬 UI/main 线程；在派发前被移除的回调会被取消。仅对 `livehime.exe` 生效，属性 helper / `props_host` 等预览进程跳过合成事件。
  - 这一步同时解决直播姬的线程约束：`obs_scene_add` 触发的 `item_add` signal 会进入 bililive 前端非线程安全的 UI 代理；从 OBS timer/defer 线程直接添加会访问冲突。通过 UI 线程派发初始化事件，原脚本在 UI 线程创建浏览器源并加入当前场景。
- **退出与生命周期**：属性预览中创建 Python 线程后退出时，源码销毁线程的 `obs_script_destroy` 与模块卸载的 `Py_Finalize` 并发会死锁；插件现在跟踪活动脚本数，模块卸载时若仍有脚本正在销毁则把 Python 终结延后到进程退出，不再并发终结，并在卸载时恢复被接管的窗口过程。
- **实测**：在真实 bilibili 直播姬 8.17.1.11402（Python 3.13.5 x64）中运行原有 `obs_netease_card.py`：脚本启动卡片 HTTP 服务（`http://127.0.0.1:17890/`，HTTP 200）、连接 CDP、创建/更新「网易云音乐卡片」浏览器源并加入 `Scene 2_1`；场景保存后含 20 个源、卡片项 id 112、位置 (576, 351)；再次启动复用已有源不重复创建；正常关闭写出 `Unloaded python script` 且无崩溃。直播姬未内置 `obs-websocket`，该脚本的音量表会记录警告并按其设计退回波形动画，卡片其余功能正常。
- 更新插件/仓库文档与第三方声明；插件版本 `1.1.0`，仓库版本 `1.2.0`。仍只支持 Python 3.13 x64；前端仅保证上述已验证子集，其他事件、save 回调、主窗口菜单/dock 及在 timer/工作线程直接增删场景项不在保证范围。

## Unreleased

- 新增《直播姬插件开发与兼容指南（v0.1）》（`docs/plugin-development.md`）、兼容性矩阵（`docs/compatibility.md`）与插件 ID 登记表（`docs/plugin-registry.md`）；根 README 增加开发文档入口。

## python-v1.0.0 — 2026-12-19

`dsh-python` 首个公开版本。

- 新增 OBS input 源 `dsh_python_script`（中文显示名「Python 脚本」，英文「Python Script」）；每个源实例承载一个 `.py` 脚本。
- 从 OBS Studio 32.0.4 移植 `obs-scripting` Python 层与 SWIG 生成的 `obspython` 绑定，支持 `import obspython as obs`、`script_description`、`script_defaults`、`script_properties`、`script_load`、`script_update`、`script_unload`、`script_tick` 等入口。
- 自带 `obspython.py` 与 `_obspython.pyd`；`dsh-python.dll` 不直接导入 `python313.dll`，无需把 Python 加入 `PATH`。支持 Python 3.13 x64，自动从 `DSH_PYTHON_HOME`、注册表安装路径与常见目录探测，也可在源属性 `python_home` 中指定。
- 属性页在脚本自己的属性下方附加「Python 脚本加载器」分组：`script_path`、`python_home`、`auto_load`、重新加载、卸载与只读状态；脚本默认值合并进场景 settings，用户设置优先。
- 支持脚本属性按钮、重新加载、卸载、中文安装路径与脚本路径；已在直播姬 libobs 32.0.4 + Python 3.13.5 的属性宿主中验证。
- 首个版本不包含 OBS 前端 API（v1.1.0 起提供常用子集）；Python 运行时与标准库不随发行包分发。
- 仓库新增 `scripts/build_python.ps1`、`scripts/package_python_release.py`、`third_party/obs-scripting/`、`third_party/w32-pthreads/`、`plugins/python/generated/`，以及插件 README、使用说明、示例脚本与第三方许可声明。

## spout2-v1.0.0 — 2026-12-19

`dsh-spout2` 首个公开版本。

- 注册 OBS 源 `spout_capture`（中文显示名「Spout2 捕获」），不依赖 Qt，仅实现 source。
- 通过 Spout2 共享纹理接收发送端画面；支持自动选择第一个可用发送端或固定发送端名称。
- 提供「SpoutSenders」「合成模式」「寻找新来源速率」属性，可在直播姬插件管理器的 OBS 属性面板中编辑。
- 支持场景 JSON 的 `settings` 以及可选的 sidecar 配置（`%LOCALAPPDATA%\dsh-spout2\settings.ini` 或 `DSH_SPOUT2_CONFIG`）。
- sidecar 在源创建/更新时读取，并在运行时约每 500 ms 轮询一次；发送端退出后可等待并自动重连。
- 已在 bilibili 直播姬 8.17.1.11402（libobs 32.0.4，64 位）中实测：加载模块、创建源、发现 640×360 发送端、渲染画面与自动重连。
