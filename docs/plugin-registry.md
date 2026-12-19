# 插件 ID 与模块名登记表

> 最后更新：2026-12-19

本表记录本仓库发布的插件模块与 OBS 源/滤镜类型 ID，避免类型冲突，并为管理器、文档和兼容性测试提供稳定名称。

## 登记规则

1. 每个插件先在这里登记，再提交首个发行版本（【约定】）。
2. 新插件的模块名使用 `dsh-<slug>`，DLL 为 `<module>.dll`，数据目录为 `data\plugins\<module>\`。
3. 新插件的 OBS source/filter 类型 ID 应当使用 `dsh_` 前缀，例如 `dsh_<slug>_source`；同一插件注册多个类型时，在表中逐条列出。
4. 不得注册其他已登记插件的类型 ID。若为兼容 OBS 生态必须使用通用名（例如 `spout_capture`），须在表内注明冲突和共生限制。
5. 重命名模块名、DLL 名或类型 ID 属于破坏性变更，必须提升版本并提供迁移说明。

## 本仓库插件

| 插件 | 模块 / DLL | 数据目录 | OBS 类型 ID | 类型 | 状态 | 备注 |
|---|---|---|---|---|---|---|
| `dsh-spout2` | `dsh-spout2` / `dsh-spout2.dll` | `data\plugins\dsh-spout2\` | `spout_capture` | input（视频源） | 已发布 1.0.0 | 中文显示名「Spout2 捕获」、英文「Spout2 Capture」；`spout_capture` 为兼容 Spout2 生态的已登记例外；与 OBS 原版 `win-spout.dll` 冲突，不可同时加载 |
| `dsh-python` | `dsh-python` / `dsh-python.dll` | `data\plugins\dsh-python\` | `dsh_python_script` | input（脚本源） | 已发布 1.1.0 | 中文显示名「Python 脚本」、英文「Python Script」；每个源实例承载一个 `.py` 脚本；运行时需要用户安装 Python 3.13 x64 与宿主自带的 `obs-frontend-api.dll`；v1.1.0 起内置 OBS scripting 前端包装与直播姬常用前端兼容层（当前场景、UI 线程合成的 `FINISHED_LOADING`） |

辅助运行库（不是 OBS 模块，不注册类型）：

| 依赖 | 分发位置 | 说明 |
|---|---|---|
| `SpoutLibrary.dll` | `plugins\SpoutLibrary.dll`（与 `dsh-spout2.dll` 同目录） | Spout2 运行库，BSD-2-Clause；不导出 `obs_module_load` |
| `obspython.py`、`_obspython.pyd` | `data\plugins\dsh-python\python\` | `dsh-python` 的 Python 绑定与 SWIG 扩展（`ENABLE_UI`），随插件加载；不是 OBS 模块，不导出 `obs_module_load`；v1.1.0 的 pyd 链接宿主 `obs-frontend-api.dll` |
| Python 3.13 x64（外部） | 用户系统安装；不在发行包内 | 解释器与标准库；`dsh-python` 通过 `python313.dll` 加载，不由直播姬提供 |
| `obs-frontend-api.dll`（宿主自带，外部） | 直播姬版本目录；不在 `dsh-python` 发行包内 | 直播姬 8.17.1.11402 自带的前端 API DLL；其 callbacks 为空，`dsh-python` 对其实用子集做兼容，其余仅透传调用 |

## 外部/测试组件（仅记录，不属于本仓库发布）

| 组件 | 来源 | OBS 类型 ID | 类型 | 备注 |
|---|---|---|---|---|
| `obs-composite-blur` 1.5.2 | 第三方 OBS 插件 | `obs_composite_blur` | filter | 管理器兼容性测试使用；不作为本仓库发行内容 |
| OBS `win-spout` 1.9.0 | Off World Live / OBS 生态 | 含 `spout_capture` 等（不逐一登记） | input/output/filter | 依赖 Qt 与 OBS 前端，不可直接装入 livehime；与 `dsh-spout2` 的 `spout_capture` 冲突 |

## 变更记录

- 2026-12-19：初始登记 `dsh-spout2` 1.0.0（`spout_capture`），记录测试用外部组件。
- 2026-12-19：登记 `dsh-python` 1.0.0（`dsh_python_script`）及其数据目录内的 Python 绑定文件。
- 2026-12-19：`dsh-python` 1.1.0：启用 OBS frontend 绑定（`ENABLE_UI`），登记宿主 `obs-frontend-api.dll` 依赖与直播姬前端有限兼容层；类型 ID、模块名、数据目录不变。
