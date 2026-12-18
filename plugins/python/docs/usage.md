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

- 从仓库脚本构建 `dsh-python.dll`、`_obspython.pyd`、`obspython.py`；
- 在 `props_host`（使用直播姬 `obs.dll`）中注册源、创建实例并加载脚本；
- 无 Python 的 `PATH` 下自动探测 `C:\Users\<用户>\AppData\Local\Programs\Python\Python313`
  并初始化 Python 3.13；
- Python 脚本回调 `script_load`、`script_update`、`script_unload`、属性按钮；
- 脚本属性与「Python 脚本加载器」分组一同由属性面板读取；
- 脚本默认值与用户设置的合并、重新加载、卸载、关闭自动加载、空路径、
  不存在的脚本、无效 `python_home`；
- 含中文字符的安装目录与脚本路径（Windows UTF-8 路径）。

更完整的宿主/插件兼容性矩阵见仓库的 `docs/compatibility.md`。

## 2. 发行包与安装文件

发行包 `dsh-python-v1.0.0.zip` 解压后是 `dsh-python/` 目录。安装到直播姬
版本目录（含 `livehime.exe`，例如 `D:\bilibili直播姬\livehime\8.17.1.11402`）：

| 发行包路径 | 目标路径（相对直播姬版本目录） | 说明 |
|---|---|---|
| `plugins\dsh-python.dll` | `plugins\dsh-python.dll` | 插件主模块（OBS 模块） |
| `data\plugins\dsh-python\locale\en-US.ini` | 同左 | 英文界面文本 |
| `data\plugins\dsh-python\locale\zh-CN.ini` | 同左 | 中文界面文本 |
| `data\plugins\dsh-python\python\obspython.py` | 同左 | `import obspython as obs` 的 Python 封装 |
| `data\plugins\dsh-python\python\_obspython.pyd` | 同左 | 由 OBS `obspython.i` 生成的扩展模块 |
| `docs\usage.md`、`examples\hello_script.py` 等 | 不必复制 | 文档与示例脚本，可留在解压目录 |

安装方法：

1. 完全退出直播姬及插件管理器（避免 DLL 被占用）。
2. 把解压目录中的 `plugins` 与 `data` 复制到直播姬版本目录，遇到同名文件覆盖。
3. 或者在插件管理器「插件管理」页点击「安装插件包...」，选择解压后的
   `dsh-python` 文件夹；管理器会备份并复制 `plugins`、`data`。

插件不会在安装时启动 Python 或修改场景；只有场景中出现并加载了
`dsh_python_script` 源时才会初始化 Python 运行时。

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
6. **源销毁**：`obs_script_destroy` 卸载脚本；模块卸载时若 Python 曾成功初始化，
   调用 `obs_scripting_unload` 做 `Py_Finalize`。

`dsh-python.dll` 自身不导入 `python313.dll`（PE 导入表只含 `obs.dll` 与系统/MSVC
运行库）；`_obspython.pyd` 在 Python 运行时加载后才导入，因此不需要把 Python
安装目录加入 `PATH`，也不会把 Python 3.13 运行库复制进发行包。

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

OBS 前端 API（`obs_frontend_*`）在直播姬中不存在，相关调用会失败；这是与完整
OBS Studio 的主要差异。依赖 OBS 前端菜单/工程/推流上下文的脚本需要改为仅使用
libobs 与 `obspython` 的基础接口。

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
- 已安装 bilibili 直播姬（用于从 `obs.dll` 生成 `obs.lib`）；
- Python 3.13 x64（`include\Python.h`、`libs\python313.lib`、`python313.dll`）；
- 仓库自带 `third_party/obs-scripting`、`third_party/w32-pthreads`、
  `third_party/obs/libobs` 与 `plugins/python/generated`。

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build_python.ps1 `
  -LivehimeDir "D:\bilibili直播姬\livehime\8.17.1.11402"
```

可加 `-PythonDir <Python313根目录>` 指定解释器；首次构建后 `build\obs\obs.lib`
已存在时可加 `-SkipDeps`。脚本会用 `cl.exe` 编译 `dsh_python.cpp`、OBS scripting
Python 层、w32-pthreads `pthread.c` 与 `obspython_wrap.c`；插件 DLL 不链接
`python313.lib`，`_obspython.pyd` 才链接它。默认输出：

```text
build\python\dsh-python.dll
build\python\_obspython.pyd
build\python\obspython.py
```

生成发行包：

```powershell
python .\scripts\package_python_release.py --out .\dist\dsh-python-v1.0.0.zip
```

### 重新生成 SWIG 绑定（可选）

仓库已提供预生成文件。只有修改 `obspython.i` 或升级 OBS scripting 时才需要
重新生成。SWIG 4.5.1 不支持 `-py3-stable-abi`，本仓库改用普通 `-python`：

使用 SWIG 4.5.1 对 `third_party\obs-scripting\obspython\obspython.i` 运行
`swig -python`（包含 `third_party\obs\libobs` 与 `third_party\obs-scripting`
头文件目录），并把 `obspython.py` 与编译后的 `_obspython.pyd` 放到
`data\plugins\dsh-python\python\`。生成后需按 `THIRD_PARTY_NOTICES.md` 所述
重新应用 `swigpyrun.h` 的函数指针适配补丁。

## 11. 限制与许可

1. 当前发行版仅支持 Python 3.13 x64 和 libobs 32.0.4 头文件/直播姬 8.17.1.11402；
   其他版本未验证，ABI 变化时需重新构建。
2. 不提供 OBS 前端 API、OBS 主窗口 UI、脚本管理器对话框；脚本以源实例的形式
   存在，每个源一个脚本。
3. 发行包不含 Python 解释器与标准库；不修改系统 Python 环境或 `PATH`。
4. 这是第三方插件，与 bilibili、OBS Project、Python Software Foundation 无隶属关系。
5. 许可证：项目 GPL-2.0-only；OBS Studio 32.0.4 scripting 与 libobs 头文件
   GPL-2.0-or-later；w32-pthreads LGPL-2.1。详见发行包 `LICENSE`、
   `THIRD_PARTY_NOTICES.md` 与 `LICENSES\`。
