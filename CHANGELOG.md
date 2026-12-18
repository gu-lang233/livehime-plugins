# Changelog

## Unreleased

- 新增《直播姬插件开发与兼容指南（v0.1）》（`docs/plugin-development.md`）、兼容性矩阵（`docs/compatibility.md`）与插件 ID 登记表（`docs/plugin-registry.md`）；根 README 增加开发文档入口。

## python-v1.0.0 — 2026-12-19

`dsh-python` 首个公开版本。

- 新增 OBS input 源 `dsh_python_script`（中文显示名「Python 脚本」，英文「Python Script」）；每个源实例承载一个 `.py` 脚本。
- 从 OBS Studio 32.0.4 移植 `obs-scripting` Python 层与 SWIG 生成的 `obspython` 绑定，支持 `import obspython as obs`、`script_description`、`script_defaults`、`script_properties`、`script_load`、`script_update`、`script_unload`、`script_tick` 等入口。
- 自带 `obspython.py` 与 `_obspython.pyd`；`dsh-python.dll` 不直接导入 `python313.dll`，无需把 Python 加入 `PATH`。支持 Python 3.13 x64，自动从 `DSH_PYTHON_HOME`、注册表安装路径与常见目录探测，也可在源属性 `python_home` 中指定。
- 属性页在脚本自己的属性下方附加「Python 脚本加载器」分组：`script_path`、`python_home`、`auto_load`、重新加载、卸载与只读状态；脚本默认值合并进场景 settings，用户设置优先。
- 支持脚本属性按钮、重新加载、卸载、中文安装路径与脚本路径；已在直播姬 libobs 32.0.4 + Python 3.13.5 的属性宿主中验证。
- 不提供 OBS 前端 API；Python 运行时与标准库不随发行包分发。
- 仓库新增 `scripts/build_python.ps1`、`scripts/package_python_release.py`、`third_party/obs-scripting/`、`third_party/w32-pthreads/`、`plugins/python/generated/`，以及插件 README、使用说明、示例脚本与第三方许可声明。

## spout2-v1.0.0 — 2026-12-19

`dsh-spout2` 首个公开版本。

- 注册 OBS 源 `spout_capture`（中文显示名「Spout2 捕获」），不依赖 Qt，仅实现 source。
- 通过 Spout2 共享纹理接收发送端画面；支持自动选择第一个可用发送端或固定发送端名称。
- 提供「SpoutSenders」「合成模式」「寻找新来源速率」属性，可在直播姬插件管理器的 OBS 属性面板中编辑。
- 支持场景 JSON 的 `settings` 以及可选的 sidecar 配置（`%LOCALAPPDATA%\dsh-spout2\settings.ini` 或 `DSH_SPOUT2_CONFIG`）。
- sidecar 在源创建/更新时读取，并在运行时约每 500 ms 轮询一次；发送端退出后可等待并自动重连。
- 已在 bilibili 直播姬 8.17.1.11402（libobs 32.0.4，64 位）中实测：加载模块、创建源、发现 640×360 发送端、渲染画面与自动重连。
