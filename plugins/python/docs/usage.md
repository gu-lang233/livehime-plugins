# dsh-python 使用说明

## 1. 概述

`dsh-python` 是面向 **bilibili 直播姬** 的 OBS 风格 Python 脚本加载器插件。
它把 OBS Studio 32.0.4 的 Python 脚本层（`shared/obs-scripting`）与
`obspython` 绑定带入直播姬，并注册一个 OBS input 源：

- source id：`dsh_python_script`
- 中文显示名：`Python 脚本`
- 英文显示名：`Python Script`
- 类型：`OBS_SOURCE_TYPE_INPUT`
- 每个源实例对应一个 `.py` 脚本

脚本在源创建时（`auto_load=true` 且 `script_path` 非空）由插件启动 Python
3.13 运行时并导入执行；属性通过直播姬插件管理器的 OBS 属性面板编辑。

### 已验证范围（2026-12-19）

测试环境：bilibili 直播姬 8.17.1.11402（libobs 32.0.4，64 位）、
Python 3.13.5 x64、直播姬插件管理器 v1.0.0。

**属性宿主与基础脚本（v1.0.0 起，v1.1.0 回归）：**

- 从仓库脚本构建 `dsh-python.dll`、`_obspython.pyd`、`obspython.py`；
- 在 `props_host`（使用直播姬 `obs.dll` 与宿主的 `obs-frontend-api.dll`）中注册源、
  创建实例、写出属性树并加载脚本；
- 无 Python 的 `PATH` 下自动探测 `C:\Users\<用户>\AppData\Local\Programs\Python\Python313`
  并初始化 Python 3.13；
- Python 脚本回调 `script_load`、`script_update`、`script_unload`、属性按钮；
- 脚本属性与「Python 脚本加载器」分组一同由属性面板读取；
- 脚本默认值与用户设置的合并、重新加载、卸载、关闭自动加载、空路径、
  不存在的脚本、无效 `python_home`；
- 含中文字符的安装目录与脚本路径（Windows UTF-8 路径）；
- 创建 `threading.Thread`/HTTP 服务的脚本在 helper 预览中能停止并退出，不再挂起。

**真实直播姬进程（v1.1.0 新增，bilibili 直播姬 8.17.1.11402）：**

- 用未修改的 `obs_netease_card.py` 实测：Python 运行时初始化；脚本启动
  `http://127.0.0.1:17890/`（HTTP 200）并连接 `127.0.0.1:9222` CDP；
- `obs_frontend_get_current_scene()` 返回直播姬当前场景 `Scene 2_1`；
- 脚本注册的 `OBS_FRONTEND_EVENT_FINISHED_LOADING` 回调由插件在**直播姬 UI 线程**
  派发一次，脚本创建 `browser_source`「网易云音乐卡片」并加入 `Scene 2_1`，
  obs-browser 正常加载 `url=http://127.0.0.1:17890/`；
- 脚本的 `obs.timer_add(..., 1500)` 周期回调与 Python 后台线程正常运行；
- 关闭直播姬时脚本卸载（`Unloaded python script: obs_netease_card.py`），窗口过程恢复，
  无崩溃、无挂起；
- 场景集合保存后含新卡片源（768×377）与 `Scene 2_1` 中 id 112 的项，位置 (576, 351)；
  再次启动复用已有源、不重复创建，再次关闭后场景仍保持 20 个源、无重复/悬空引用。

直播姬未内置 `obs-websocket`：网易云卡片脚本连接 4455 端口失败会记录
`obs-websocket 音量表不可用 ... 波形先用动画`，这是脚本自带降级，卡片主体仍正常。
其他脚本、其他 OBS 前端事件与超长时间运行未逐一验证。

更完整的宿主/插件兼容性矩阵见仓库的 `docs/compatibility.md`。

## 2. 发行包与安装文件

发行包 `dsh-python-v1.1.0.zip` 解压后是 `dsh-python/` 目录。安装到直播姬
版本目录（含 `livehime.exe`，例如 `D:\bilibili直播姬\livehime\8.17.1.11402`）：

| 发行包路径 | 目标路径（相对直播姬版本目录） | 说明 |
|---|---|---|
| `plugins\dsh-python.dll` | `plugins\dsh-python.dll` | 插件主模块（OBS 模块）；对宿主 `obs-frontend-api.dll` 延迟导入 |
| `data\plugins\dsh-python\locale\en-US.ini` | 同左 | 英文界面文本 |
| `data\plugins\dsh-python\locale\zh-CN.ini` | 同左 | 中文界面文本 |
| `data\plugins\dsh-python\python\obspython.py` | 同左 | `import obspython as obs` 的 Python 封装 |
| `data\plugins\dsh-python\python\_obspython.pyd` | 同左 | 由 OBS `obspython.i`（`ENABLE_UI`）生成并链接宿主 `obs-frontend-api.dll` 的扩展模块 |
| `docs\usage.md`、`examples\hello_script.py` 等 | 不必复制 | 文档与示例脚本，可留在解压目录 |

安装方法：

1. 完全退出直播姬及插件管理器（避免 DLL 被占用）。
2. 把解压目录中的 `plugins` 与 `data` 复制到直播姬版本目录，遇到同名文件覆盖。
3. 或者在插件管理器「插件管理」页点击「安装插件包...」，选择解压后的
   `dsh-python` 文件夹；管理器会备份并复制 `plugins`、`data`。

插件不会在安装时启动 Python 或修改场景；只有场景中出现并加载了
`dsh_python_script` 源时才会初始化 Python 运行时。

直播姬 8.17.1.11402 版本目录自带 `obs-frontend-api.dll`，请保留它。发行包不分发
该宿主 DLL；`dsh-python.dll` 在正常直播姬进程中加载时该 DLL 已存在，在
`props_host` / 内嵌属性 helper 等最小宿主中则由插件从 `obs.dll` 同目录显式预加载。

## 3. 前置条件：Python 3.13 x64

发行包**不包含** Python 解释器、标准库或 `python313.dll`。请先安装 64 位
Python 3.13（例如 python.org 的 Windows installer x86-64）。验证：

```powershell
python --version
python -c "import sys, struct; print(sys.version); print(struct.calcsize('P') * 8)"
```

应显示 `3.13.x` 与 `64`。如果安装器把 Python 注册到了当前用户或系统，插件
会自动找到。查找顺序（`python_home` 留空时）：

1. 环境变量 `DSH_PYTHON_HOME`（Python 安装根目录）；
2. 注册表 `HKCU\Software\Python\PythonCore\3.13\InstallPath`（含 32/64 位子键与
   `ExecutablePath` 的父目录）；
3. 注册表 `HKLM\Software\Python\PythonCore\3.13\InstallPath` 等；
4. `%LOCALAPPDATA%\Programs\Python\Python313`；
5. `%ProgramFiles%\Python313`；
6. `C:\Python313`。

候选目录必须同时包含 `python313.dll`（根目录）与 `Lib\os.py`。也可以直接在源
属性「Python 3.13 目录（留空自动检测）」填写安装根目录（例如
`C:\Users\me\AppData\Local\Programs\Python\Python313`）。

注意：

- 仅支持 **Python 3.13 x64**；`_obspython.pyd` 链接 `python313.dll`，其他小版本
  需要重新生成绑定并编译。
- `python_home` 只在当前直播姬进程尚未初始化 Python 时生效。第一次成功加载
  脚本后，运行时目录固定在该进程；之后再修改其他源或本源的 `python_home`，
  需要重启直播姬后才会使用新目录（面板会显示提示）。
- 如果已经尝试初始化但失败（例如绑定文件损坏或 Python 环境不完整），插件会在
  当前进程内停止重试并在状态里显示错误；修正环境后重启直播姬。

## 4. 添加源与编辑属性

插件没有独立配置窗口。使用直播姬插件管理器：

1. 退出直播姬，打开 `livehime_plugin_manager.exe`，切到「属性面板」。
2. 插件模块选 `dsh-python.dll`；属性类型选
   `Python 脚本 (dsh_python_script) [input]`。
3. 若场景中还没有该类型实例，可点击「添加到直播姬」。管理器会创建名为
   「Python 脚本」的源并加入当前场景，同时备份场景文件。
4. 在「场景实例」下拉选择该源。属性页由内嵌的 `OBSPropertiesView` 显示，
   结构为：脚本自己的属性（成功加载后）→「Python 脚本加载器」分组。
5. 在「脚本文件」选择 `.py` 文件；可先在
   「Python 3.13 目录（留空自动检测）」留空，让插件自动探测。
6. 点击「应用到场景」。管理器把变化字段写回当前场景 JSON 并重启 helper；
   新 helper 以保存后的设置重建源，加载脚本并显示脚本属性。
7. 重启直播姬，使新源/脚本在直播姬进程中真正加载。

**关于预览进程与直播姬进程：** 嵌入属性页的 `livehime_obs_props.exe` 是独立
helper 进程，它在自己的私有源里加载脚本。点击脚本按钮、`重新加载脚本` 或
`卸载脚本` 只作用于这个 helper 的脚本实例，方便检查脚本与刷新属性；它不会
向正在运行的直播姬或场景 JSON 写入改动。场景 JSON 只在点击「应用到场景」时
由管理器保存；直播姬中实际加载脚本发生在启动读取场景时。因此修改脚本文件后
要使其在直播中生效，请退出直播姬、在管理器里保存（或直接重启直播姬）再启动。

**关于 `FINISHED_LOADING` 自动建源：** helper 与 `props_host` 的进程名不是
`livehime.exe`，没有直播姬 UI 线程，插件会跳过合成的前端初始化事件（日志
`preview host: skipping synthetic FINISHED_LOADING event`）。所以原
`obs_netease_card.py` 这类“收到 `FINISHED_LOADING` 才创建浏览器源”的脚本在预览
属性页里可以加载并显示属性，但不会在 helper 的私有进程里创建卡片源；实际建源、
入场景、位置调整与持久化要在真实直播姬中验证。真实直播姬里的行为见第 5.4 节。

如果脚本加载失败，状态栏会显示错误；常见原因见第 8 节。

## 5. 属性说明

### 5.1 加载器属性（分组 `dsh_python_loader`，标题「Python 脚本加载器」）

| 属性键 | 类型 | 默认值 | 说明 |
|---|---|---|---|
| `script_path` | OBS_PATH_FILE（过滤 `Python script (*.py)`） | 空 | 要加载的 `.py` 文件路径；支持中文路径 |
| `python_home` | OBS_PATH_DIRECTORY | 空 | 可选 Python 3.13 x64 根目录；留空自动探测 |
| `auto_load` | bool | `true` | 源创建/切换脚本路径后是否自动加载脚本 |
| `dsh_python_reload` | button | — | 重新加载脚本；脚本已加载时调用 `obs_script_reload`，否则尝试加载 |
| `dsh_python_unload` | button | — | 卸载当前脚本；不会清除场景中保存的设置 |
| `dsh_python_status` | OBS_TEXT_INFO | — | 只读状态；错误时以 error 样式显示 |

状态示例：

- `已加载：<脚本描述>`
- `未加载：请选择 .py 脚本`
- `未加载（自动加载已关闭）`
- `脚本文件不存在：<路径>`
- `已重新加载：<脚本描述>`
- `已卸载脚本（场景中的脚本设置仍会保留）`
- `未找到 Python 3.13 x64。请安装 Python 3.13 64 位，或在 python_home 中填写其安装目录`
- `指定的 Python 3.13 目录无效（需包含 python313.dll 与 Lib\os.py）：<路径>`
- `缺少 Python 绑定文件（需要 obspython.py 与 _obspython.pyd）：<目录>`
- `Python 3.13 x64 初始化失败（请确认已安装 64 位 Python 3.13）...`

### 5.2 脚本属性

脚本的 `script_properties()` 返回的 OBS 属性会排在加载器分组之前，例如示例
脚本的 `greeting`（文本）、`count`（整数）、`enabled`（布尔）和
`hello_button`（按钮）。OBS 属性按钮回调签名与 OBS 一致：

```python
def on_click(props, prop):
    obs.script_log(obs.LOG_INFO, "clicked")
    return False
```

### 5.3 脚本入口

脚本模块可定义以下 OBS 兼容入口（均由 `obs-scripting` 调用）：

- `script_description()`：返回描述字符串；
- `script_defaults(settings)`：调用 `obs.obs_data_set_default_*` 设置默认值；
- `script_properties()`：返回 `obs.obs_properties_create()` 创建的属性；
- `script_load(settings)`：加载时调用；
- `script_update(settings)`：设置变化、初次加载同步默认值后调用；
- `script_unload()`：卸载/销毁时调用；
- `script_tick(seconds)`：若定义则注册到 OBS scripting 的 tick 链表。

脚本会获得 `obs` 模块、`__script_dir__`、`__script_data__` 以及
`script_path()`（由 OBS `load_python_script` 注入）。`import obspython as obs`
由插件自带 `data\plugins\dsh-python\python\obspython.py` 与 `_obspython.pyd`
提供，无需把该目录加入系统 `PYTHONPATH`；插件在导入 `obspython` 前把该目录
追加到 `sys.path`。

初次加载时 OBS `obs_script_create` 本身会调用一次 `script_update`，插件随后
合并脚本默认值并再次调用 `obs_script_update`，因此日志中可能看到两次
`script_update`。脚本应把 `script_update` 当作幂等的设置应用回调。

### 5.4 OBS 前端 API 兼容范围（v1.1.0）

直播姬版本目录自带 `obs-frontend-api.dll`，但它没有调用
`obs_frontend_set_callbacks_internal` 设置 OBS 的 frontend callbacks。因此
原生 `obs_frontend_get_current_scene()` 会记录 `... with no callbacks!` 并返回空，
原生 `obs_frontend_add_event_callback()` 是空操作。v1.1.0 在插件内提供以下兼容：

| 接口 | 插件行为 | 状态 |
|---|---|---|
| `obs.obs_frontend_get_current_scene()` | 先查 libobs main canvas 的频道/活动场景；直播姬就绪前 fallback 读取 `%LOCALAPPDATA%\bililive\User Data\<id>\Preferences` 的 `livehime.livemodel.h_scene_name`/`v_scene_name`，再按修改时间查各 profile 的 `Scene Collection\*.json` 中 `current_scene`，用 `obs_get_source_by_name` 返回场景强引用 | 真实直播姬实测返回 `Scene 2_1` |
| `obs.obs_frontend_add_event_callback(cb, data)` | 仅当宿主进程为 `livehime.exe`：把合成的 `OBS_FRONTEND_EVENT_FINISHED_LOADING`（事件枚举值来自 OBS 32.0.4）投递到直播姬 UI 线程调用一次 `cb(event, data)`。其他事件不送出。helper/`props_host` 预览直接跳过 | 实测原脚本在 UI 线程回调中创建并加入 `browser_source` |
| `obs.obs_frontend_remove_event_callback(cb, data)` | 若对应合成事件尚未派发，则标记取消并移除，不再调用 Python 回调 | 已实现；真实直播姬测试退出路径覆盖 |
| 其余 `obs_frontend_*`（SWIG 生成的 56 个封装中的其他函数） | 由 `_obspython.pyd` 直接调用宿主的 `obs-frontend-api.dll`；宿主 callbacks 为空时通常记录错误并返回空/失败 | 不在兼容保证范围 |

实现要点与约束：

- UI 线程派发使用插件自建的窗口消息桥：在直播姬进程里枚举当前进程首个可见且有
  标题的顶层窗口，子类化其窗口过程，以注册的自定义消息把任务排到该 UI 线程执行；
  模块卸载时恢复原窗口过程。livehime 没有安装 OBS 的 `OBS_TASK_UI` 处理器，
  所以不能使用 `obs_queue_task(OBS_TASK_UI, ...)`。
- 为什么必须走 UI 线程：直播姬依赖 libobs 的 `item_add` 等 signal 同步维护其私有
  UI 代理数据结构。脚本若在 OBS timer 或工作线程直接调用 `obs_scene_add`，会访问
  冲突并崩溃（实测 `bililive.dll` 红黑树插入处 `c0000005`）。插件只保证合成的
  `FINISHED_LOADING` 回调在 UI 线程；**脚本自己的 `timer_add`、tick、线程回调仍在
  原线程运行**，不要在那些回调里直接增加/删除场景项。首次建源应放在
  `FINISHED_LOADING` 回调里；后续周期逻辑只需更新已存在源的属性/位置。
- 直播姬不会发送真正的“工程加载完成”事件；插件在脚本注册回调后异步合成一次
  `FINISHED_LOADING`。因此注册时场景可能已加载完毕，但脚本按 OBS 事件写法仍然可用。
- 回调在派发前被 `remove_event_callback` 取消时会安全跳过；若未能找到可用的
  livehime UI 窗口，则不派发初始化事件并记录
  `no livehime UI window available; FINISHED_LOADING not dispatched`。
- 只保证 `obs_netease_card.py` 使用的上述两三个接口及本页列出的范围。依赖 OBS
  主窗口菜单/dock、完整实时事件流（场景切换、录制开始等）、save 回调、profile/场景
  集合切换或推流/录制前端控制的脚本不在保证范围。
- 真实直播姬没有 `obs-websocket` 插件；连接 `127.0.0.1:4455` 的实时音量表功能会失败。
  原网易云卡片脚本会警告并退回动画波形，不影响 HTTP 卡片页面与浏览器源。

## 6. 配置与场景 JSON

### 6.1 场景 settings

源在场景 JSON 中的 `settings` 同时保存加载器字段与脚本自己的字段：

```json
{
  "script_path": "D:\\StreamScripts\\hello_script.py",
  "python_home": "",
  "auto_load": true,
  "greeting": "Hello Livehime",
  "count": 3,
  "enabled": true
}
```

- Windows 路径在 JSON 中使用双反斜杠或正斜杠。
- `script_defaults` 的默认值在脚本加载成功后合并进源 settings；用户已保存的值
  优先，不会被默认值覆盖。因此第一次加载后，即使某些脚本属性此前不在 JSON 中，
  面板也会显示默认值，并在下次「应用到场景」时一并保存。
- 未知键会原样保留；脚本可以自由使用自己的属性键，建议加脚本专属前缀避免
  与 `script_path`、`python_home`、`auto_load` 冲突。

### 6.2 环境变量

| 变量 | 作用 |
|---|---|
| `DSH_PYTHON_HOME` | 自动探测 Python 3.13 时的首选根目录；也可用属性 `python_home` 覆盖 |

`PATH` 不要求包含 Python；但脚本内部如果自行启动子进程或导入第三方包，仍按其
自身规则处理。pip 安装的第三方包由该 Python 3.13 的 `site-packages` 提供。

## 7. 生命周期与行为细节

1. **模块加载**（`obs_module_load`）：注册 input 源 `dsh_python_script`，此时
   不启动 Python 进程、不执行任何脚本。
2. **源创建**（`dsh_py_create`）：读取 `script_path`、`python_home`、`auto_load`。
   `auto_load && script_path` 非空时立即加载；否则状态为未加载。
3. **脚本加载**（`obs_script_create`）：检查文件存在性和扩展名；初始化
   Python 运行时（首次）；导入脚本模块；调用 `script_defaults` →
   `script_description` → 注册 `script_tick`（若存在）→ `script_load`；
   然后合并默认值并再次 `script_update`。脚本属性缓存于脚本对象中。
4. **源更新**（`dsh_py_update`）：
   - `script_path` 变化：卸载旧脚本；若 `auto_load` 为 true 且路径非空，按新
     路径加载；否则显示未加载状态。
   - 路径未变且已加载：调用 `obs_script_update(script, settings)` 应用脚本
     属性变化；不重新导入模块。
   - `auto_load` 从 true 改为 false 不会主动卸载已加载脚本；要立即卸载请点击
     「卸载脚本」，或重启直播姬使源以 `auto_load=false` 创建。
5. **按钮**：`重新加载脚本` 对已加载脚本调用 `obs_script_reload`（unload →
   load → 合并默认值/update）；未加载但有路径时尝试加载。`卸载脚本` 销毁当前
   脚本对象，保留路径和设置。
6. **源销毁**：`obs_script_destroy` 卸载脚本，插件递减活动脚本计数。`obs_frontend`
   的 UI 事件桥只负责把初始化回调送到直播姬 UI 线程；脚本自己的 timer/tick/线程
   仍由 OBS scripting 在各自线程调用。
7. **模块卸载**：先调用 `dsh_frontend_shutdown()` 恢复被接管的直播姬窗口过程。
   若所有脚本已销毁（活动计数为 0）且 Python 曾成功初始化，调用
   `obs_scripting_unload` 做 `Py_Finalize`；若源析构线程仍在执行 `script_unload`
   （活动计数大于 0），则把 Python 终结延后到进程退出并记录
   `N script(s) still unloading; deferring Python finalization to process exit`，
   避免和析构线程并发终结 Python 导致死锁。真实直播姬正常关闭时仍会执行脚本的
   `script_unload` 与 OBS scripting 的卸载日志。

`dsh-python.dll` 自身不导入 `python313.dll`（PE 导入表含 `obs.dll`、
`obs-frontend-api.dll`（延迟导入）与系统/MSVC 运行库）；`_obspython.pyd` 在 Python
运行时加载后才导入 `python313.dll`，因此不需要把 Python 安装目录加入 `PATH`，
也不会把 Python 3.13 运行库复制进发行包。

## 8. 排错

先看直播姬日志中的 `[dsh-python]`、`[Python: <脚本名>]` 与 OBS scripting
相关行，再看管理器属性页底部的状态信息。

| 现象 | 排查 |
|---|---|
| 状态「未找到 Python 3.13 x64」 | 安装 64 位 Python 3.13；或把安装根目录填入 `python_home`/设置 `DSH_PYTHON_HOME` 后重启直播姬 |
| 状态「指定的 Python 3.13 目录无效」 | 目录必须是含 `python313.dll` 与 `Lib\os.py` 的 Python 3.13 x64 根目录（不是 `python.exe` 本身或 `Scripts` 子目录） |
| 状态「缺少 Python 绑定文件」 | 确认 `data\plugins\dsh-python\python\` 下同时存在 `obspython.py` 与 `_obspython.pyd`；重新复制完整发行包 |
| 状态「脚本文件不存在」 | 检查 `script_path` 是否指向当前机器上真实存在的 `.py` 文件；JSON 中反斜杠写为 `\\` |
| 状态「加载失败：脚本导入或执行出错」 | 查看 `[Python: ...]` 错误；脚本顶层语法错误、`import` 失败或 `script_load/script_update` 抛异常都会导致加载失败 |
| 修改 `python_home` 没生效 | 每个直播姬进程只初始化一次 Python；重启直播姬后生效 |
| 脚本属性按钮无反应 | 管理器预览进程中的按钮只写 helper 的日志/状态；确认脚本的 `obs_properties_add_button` 回调返回值并查看 `[Python: ...]` 日志 |
| 脚本里的第三方包找不到 | 插件使用探测到的 Python 3.13 环境；用该解释器的 `python -m pip install <包>` 安装到它的 `site-packages` |
| 管理器显示 `DSHPythonScript` 等原始文本 | 没加载到 locale 文件；确认 `data\plugins\dsh-python\locale\*.ini` 已复制，且管理器使用正确的直播姬版本目录 |
| 日志 `preview host: skipping synthetic FINISHED_LOADING event`；预览里没有自动出现卡片源 | 这是属性 helper/`props_host` 的预期行为；在真实直播姬中启动已保存的场景验证建源 |
| 日志 `Tried to call obs_frontend_xxx with no callbacks!` | 宿主 `obs-frontend-api.dll` 的 callbacks 为空；只有第 5.4 节列出的子集由插件兼容，其余前端接口未实现 |
| 日志 `obs-websocket 音量表不可用 ... 波形先用动画` | 直播姬不带 obs-websocket；这是原网易云卡片脚本的降级警告，卡面仍工作。需要实时波形可自行提供兼容的 4455 服务或在脚本里关闭 `spectrum` |
| 添加卡片源后直播姬崩溃，或卡片反复“已创建”又立刻销毁 | 确认使用 v1.1.0 且脚本在 `OBS_FRONTEND_EVENT_FINISHED_LOADING` 回调（由插件切到 UI 线程）中建源；不要在 timer/tick/工作线程直接 `obs_scene_add`。旧 v1.0.0 没有前端绑定/兼容层 |
| `LoadLibrary ... dsh-python.dll ... 找不到指定的模块` / `obs_open_module` 失败 | 宿主目录缺少 `obs-frontend-api.dll` 或构建产物不匹配；确认直播姬 8.17.1.11402 文件完整，并且打包的是 v1.1.0 的 DLL 与 `_obspython.pyd`。属性 helper 应从直播姬版本目录运行，使其能用该处 `obs.dll` |
| 关闭预览或脚本时卡住/退出码 `0xC0000005` | 使用 v1.1.0；旧的 Python finalize 并发缺陷已通过活动脚本计数和延后终结修复。若脚本自己的线程阻止退出，检查其 `script_unload` 是否 join |

与完整 OBS Studio 的主要差异：直播姬没有设置 OBS 前端 callbacks，也不会发出真实
的前端事件。插件只补第 5.4 节的常用子集；其他 `obs_frontend_*` 或依赖 OBS 主窗口、
工程管理、录制/推流前端控制的脚本需要改为仅使用 libobs 与 `obspython` 基础接口，
或由脚本自行把非必要功能设为可选。

## 9. 卸载

1. 完全退出直播姬和插件管理器。
2. 删除直播姬版本目录下：
   - `plugins\dsh-python.dll`
   - `data\plugins\dsh-python\`（包括 locale 与 python 绑定）
3. 如果场景中还有 `dsh_python_script` 源，缺少插件时直播姬可能提示源无法加载：
   请在退出直播姬时用管理器删除该源，或恢复添加前的场景备份。管理器「插件管理」
   页的「删除所选」会把上述 DLL 与数据目录移到 `backup\`，同样不会自动删除场景源。
4. 可选：本插件不写 `%LOCALAPPDATA%` 配置或 sidecar；卸载后可自行删除不再需要
   的脚本文件。

## 10. 从源码构建

环境要求：

- Windows 10/11 x64；Visual Studio 2022 MSVC x64 工具链（`vcvars64.bat`）；
- 已安装 bilibili 直播姬 8.17.1.11402（用于从 `obs.dll` 生成 `obs.lib`、从
  `obs-frontend-api.dll` 生成 `obs-frontend-api.lib`）；
- Python 3.13 x64（`include\Python.h`、`libs\python313.lib`、`python313.dll`）；
- 仓库自带 `third_party/obs-scripting`、`third_party/w32-pthreads`、
  `third_party/obs/libobs` 与 `plugins/python/generated`。

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build_python.ps1 `
  -LivehimeDir "D:\bilibili直播姬\livehime\8.17.1.11402"
```

可加 `-PythonDir <Python313根目录>` 指定解释器；首次构建后 `build\obs\obs.lib`
与 `build\obs\obs-frontend-api.lib` 已存在时可加 `-SkipDeps`。脚本会用 `cl.exe`
编译 `dsh_python.cpp`、`dsh_frontend_compat.cpp`、OBS scripting Python 层与
`obs-scripting-python-frontend.c`、w32-pthreads `pthread.c`、`cstrcache.cpp` 与
`obspython_wrap.c`；编译带 `ENABLE_UI`。`dsh-python.dll` 与 `_obspython.pyd` 都链接
`obs.lib` 与 `obs-frontend-api.lib`，主 DLL 额外用 `/DELAYLOAD:obs-frontend-api.dll`
并延迟加载前端；插件 DLL 不链接 `python313.lib`，`_obspython.pyd` 才链接它。默认输出：

```text
build\python\dsh-python.dll
build\python\_obspython.pyd
build\python\obspython.py
```

生成发行包：

```powershell
python .\scripts\package_python_release.py --out .\dist\dsh-python-v1.1.0.zip
```

### 重新生成 SWIG 绑定（可选）

仓库已提供预生成文件。只有修改 `obspython.i` 或升级 OBS scripting 时才需要
重新生成。SWIG 4.5.1 不支持旧的 `-py3-stable-abi` 方案，本仓库改用普通 `-python`
并加 `-DENABLE_UI`（与 `scripts/build_python.ps1` 的 `/DENABLE_UI` 对应）：

```powershell
swig -python -DENABLE_UI `
  -I third_party\obs\libobs -I third_party\obs-scripting `
  -I plugins\python\generated -I plugins\python\include `
  -outdir <输出目录> -o <输出目录>\obspython_wrap.c `
  third_party\obs-scripting\obspython\obspython.i
```

生成的 `obspython.py` 应包含 `def obs_frontend_get_current_scene(...)`、
`obs_frontend_add_event_callback` 与 `OBS_FRONTEND_EVENT_*` 常量；生成的
`obspython_wrap.c` 约 2.7 MB。把 `obspython.py`、`obspython_wrap.c` 覆盖到
`plugins\python\generated\`，并重新应用 `swigpyrun.h` 的函数指针适配补丁。
构建产出的 `obspython.py` 与 `_obspython.pyd` 放到
`data\plugins\dsh-python\python\`。若路径含中文导致 SWIG 问题，可先 `subst` 一个
ASCII 盘符并设置 `SWIG_LIB` 指向所用 SWIG 的库目录；`-I` 参数需与路径连写。

## 11. 限制与许可

1. 当前发行版仅支持 Python 3.13 x64 和 libobs 32.0.4 头文件/直播姬 8.17.1.11402；
   其他版本未验证，ABI 变化时需重新构建。
2. OBS 前端只提供第 5.4 节的有限兼容：`obs_frontend_get_current_scene()` 与
   合成的 `FINISHED_LOADING` 初始化事件（UI 线程派发，可取消）。不提供 OBS 主窗口、
   菜单/dock、脚本管理器对话框、完整实时事件/save 回调或 profile/推流控制；
   脚本以源实例的形式存在，每个源一个脚本。
3. 直播姬的 scene/item 更新要求 UI 线程；只在 `FINISHED_LOADING` 回调里创建场景项，
   不要在 timer/tick/工作线程直接调用 `obs_scene_add`。此约束不是 OBS 原版的通用
   保证，而是本插件的已验证用法边界。
4. `obs-websocket` 不属于直播姬或本插件；依赖它的脚本功能需要降级或另行实现。
5. 发行包不含 Python 解释器、标准库或宿主 `obs-frontend-api.dll`；不修改系统
   Python 环境或 `PATH`，也不修改直播姬宿主 DLL。
6. 这是第三方插件，与 bilibili、OBS Project、Python Software Foundation 无隶属关系。
7. 许可证：项目与自研兼容层 GPL-2.0-only；OBS Studio 32.0.4 scripting、libobs 与
   `obs-frontend-api.h` GPL-2.0-or-later；w32-pthreads LGPL-2.1。详见发行包
   `LICENSE`、`THIRD_PARTY_NOTICES.md` 与 `LICENSES\`。
