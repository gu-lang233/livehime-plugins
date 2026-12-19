# dsh-python — 直播姬 Python 脚本加载器插件

面向 **bilibili 直播姬 8.17.1.11402（libobs 32.0.4，64 位）** 的 OBS 风格
Python 脚本加载器。它把 OBS Studio 32.0.4 的 `obs-scripting` Python 层
（`import obspython as obs`）移植到直播姬，并注册一个 OBS input 源类型：

- source id：`dsh_python_script`
- 中文显示名：`Python 脚本`
- 英文显示名：`Python Script`
- 每个源实例承载一个 `.py` 脚本

属性编辑、添加源和保存场景继续使用另一个项目
[livehime-plugin-manager](https://github.com/gu-lang233/livehime-plugin-manager)；
本插件不提供独立配置窗口。

## 功能

- 使用真实的 OBS 32.0.4 `obspython` 接口：脚本可以 `import obspython as obs`，
  定义 `script_description`、`script_defaults`、`script_properties`、
  `script_load`、`script_update`、`script_unload` 等入口，并可使用
  `obs.timer_add`、线程、`script_log` 等常用能力。
- 带 **OBS 前端绑定与直播姬兼容层**：`obspython` 暴露 56 个 `obs_frontend_*`
  封装与 `OBS_FRONTEND_EVENT_*` 常量；插件为直播姬补齐
  `obs_frontend_get_current_scene()`，并在直播姬 UI 线程派发一次合成的
  `OBS_FRONTEND_EVENT_FINISHED_LOADING`。按 OBS 事件模型自动创建并加入当前场景
  浏览器源的脚本（例如 `obs_netease_card.py`）可以正常运行。
- 脚本属性与加载器属性合并显示在管理器的 OBS 属性面板中：脚本自己的属性在上，
  「Python 脚本加载器」分组在下。
- 源属性包含：`script_path`（脚本文件）、`python_home`（可选 Python 3.13 目录）、
  `auto_load`（启动时自动加载）、「重新加载脚本」「卸载脚本」按钮和状态信息。
- 自动探测 Python：环境变量 `DSH_PYTHON_HOME` → 注册表 Python 3.13 安装路径 →
  常见安装目录；也可在源属性里填写 `python_home`。
- 无需把 Python 加入 `PATH`：`dsh-python.dll` 不直接导入 `python313.dll`，
  运行时初始化 Python 3.13 后再加载自带的 `_obspython.pyd` / `obspython.py`。
- 支持中文安装/脚本路径；用户设置写入场景 JSON，脚本默认值合并到源 settings。
- 不依赖 Qt；源销毁和属性预览退出时不会并发终结 Python，直播姬中可正常卸载脚本并退出。
- 不修改直播姬安装目录中的任何宿主 DLL 或前端代码；兼容逻辑只存在于本插件内。

## 系统要求

- Windows 10/11 x64，bilibili 直播姬 **8.17.1.11402**（libobs 32.0.4）；
- 已安装 **Python 3.13（64 位）**，包含标准库和 `python313.dll`；
  当前发行版只支持 Python 3.13（`_obspython.pyd` 链接 `python313.dll`）；
- 直播姬版本目录自带 `obs-frontend-api.dll`（8.17.1.11402 已自带；发行包不重复分发）；
- 属性编辑需配合直播姬插件管理器。

Python 解释器、标准库、`python313.dll` 以及直播姬的 `obs.dll` /
`obs-frontend-api.dll` **不包含在发行包中**。如果 Python 不在默认位置，安装时勾选
“Add Python to PATH” 不是必须的；只要注册表安装信息完整，或在源的 `python_home` /
环境变量 `DSH_PYTHON_HOME` 中指定安装根目录即可。属性 preview helper 从 `obs.dll`
所在目录加载宿主已有的 `obs-frontend-api.dll`，所以需要把内嵌属性工具放在直播姬
版本目录中使用。

## 发行包内容

解压 `dsh-python-v1.1.0.zip` 后得到 `dsh-python/`：

```text
dsh-python/
  plugins/
    dsh-python.dll
  data/
    plugins/
      dsh-python/
        locale/
          en-US.ini
          zh-CN.ini
        python/
          obspython.py
          _obspython.pyd
  docs/
    usage.md
  examples/
    hello_script.py
  README.md
  LICENSE
  LICENSES/
    LGPL-2.1-w32-pthreads.txt
  THIRD_PARTY_NOTICES.md
  CHANGELOG.md
  VERSION
```

`plugins` 与 `data` 目录直接对应直播姬版本目录（包含 `livehime.exe` 的目录，
例如 `D:\bilibili直播姬\livehime\8.17.1.11402`）。

## 安装

1. 完全退出直播姬以及可能占用 `dsh-python.dll` 的插件管理器。
2. 把发行包里的 `plugins` 和 `data` 两个文件夹复制到直播姬版本目录，提示同名
   文件时覆盖；或者在直播姬插件管理器「插件管理」页点击「安装插件包...」，
   选择解压后的 `dsh-python` 目录。不要删除直播姬自带的 `obs-frontend-api.dll`。
3. 启动直播姬。插件提供 `dsh_python_script` 源类型；安装本身不会创建源。
4. 打开直播姬插件管理器的「属性面板」页，选择 `dsh-python.dll` →
   `Python 脚本 (dsh_python_script) [input]`；点击「添加到直播姬」创建源，
   然后选中场景实例「Python 脚本」，在「脚本文件」中选择 `.py` 文件并
   「应用到场景」。
5. 启动直播姬，脚本才会在直播姬进程中实际运行。

## 使用

- 脚本入口与 OBS 相同，例如：

  ```python
  import obspython as obs

  def script_description():
      return "我的脚本"

  def script_properties():
      props = obs.obs_properties_create()
      obs.obs_properties_add_text(props, "message", "消息", obs.OBS_TEXT_DEFAULT)
      return props

  def script_update(settings):
      message = obs.obs_data_get_string(settings, "message")
      obs.script_log(obs.LOG_INFO, message)
  ```

- 发行包自带 `examples/hello_script.py`，可用来验证脚本加载、属性读取与按钮回调。
- 原 `obs_netease_card.py` 这类脚本会注册 `OBS_FRONTEND_EVENT_FINISHED_LOADING`
  回调并在其中自动把浏览器源加入当前场景。在真实直播姬中，插件把该初始化事件
  派发到 UI 线程，因此 `obs_scene_add` 可以安全执行；关闭直播姬后卡片源与位置
  随场景保存，下次启动脚本发现同名源后会复用它而不会重复创建。
- 在管理器的属性面板中，脚本加载后其自身属性会出现在「Python 脚本加载器」分组
  上方；`重新加载脚本` 用于在预览进程里重新导入脚本，`卸载脚本` 用于停止当前
  预览实例的脚本。修改后点击「应用到场景」才会写入场景 JSON，重启直播姬后真实
  场景中的源才会重新加载。
- 管理器的属性面板是独立的 helper 进程；在那里点击脚本按钮或重载脚本只影响
  预览实例，不会直接控制直播姬进程里的源。**helper/`props_host` 预览进程不会
  合成 `FINISHED_LOADING` 事件**，所以依赖该事件创建源的脚本在预览里只显示属性，
  实际创建源请在真实直播姬中验证。直播姬运行时如需重新加载脚本，请退出直播姬、
  在管理器中调整并保存，然后重新启动。

详细属性、场景 JSON 示例、前端兼容范围、Python 查找规则、限制和排错见
[`docs/usage.md`](docs/usage.md)。

## 兼容性与限制

- 已在直播姬 8.17.1.11402（libobs 32.0.4）+ Python 3.13.5 x64 下验证：
  - 属性宿主与脚本：加载 `dsh-python.dll`、注册 `dsh_python_script`、创建源、
    加载中文路径脚本、显示脚本属性、合并默认值、保留自定义设置、按钮回调、
    重新加载、卸载、无 Python 的 `PATH` 下自动探测并运行；
  - 真实直播姬：主循环内稳定运行未修改的原 `obs_netease_card.py`，
    启动本地卡片服务并连接 CDP，在 UI 线程创建并加入「网易云音乐卡片」，
    正常关闭时执行脚本卸载、恢复窗口过程且无崩溃；重新启动复用已有源；
    场景 JSON 保存后含 20 个源和卡片项（id 112，位置 576, 351）。
- **OBS 前端是有限兼容，不是完整 OBS 前端**：
  - 已支持并经实测的子集：`obs_frontend_get_current_scene()`；
    为 `obs_frontend_add_event_callback` 注册的回调合成一次
    `OBS_FRONTEND_EVENT_FINISHED_LOADING`（直播姬 UI 线程、一次、可被
    `obs_frontend_remove_event_callback` 在派发前取消）。
  - 直播姬的 `obs-frontend-api.dll` **存在但 frontend callbacks 指针为空**。
    SWIG 导出的其余前端函数多数直接调用这个宿主 DLL，会记录
    `Tried to call ... with no callbacks!` 并返回空/失败；插件不补全 OBS 主窗口、
    菜单/dock、工程/profile 切换、完整实时事件、save 回调、推流/录制控制等。
  - 只有合成的 `FINISHED_LOADING` 回调在 UI 线程执行；脚本自己的 `timer_add`、
    tick、工作线程不会自动切到 UI 线程。直播姬的 scene/item signal 处理要求 UI 线程，
    请只在初始化回调里调用 `obs_scene_add` 等增删场景项操作，不要在 timer/tick 或
    工作线程直接添加场景源，否则可能崩溃。
- **obs-websocket 不在直播姬中**：依赖 `obs-websocket` 音量表的脚本（如原网易云卡片
  的实时波形）会连接 `127.0.0.1:4455` 被拒绝；该脚本会记录一条降级警告并改用动画，
  不影响卡片主体。需要该功能的脚本应把对应特性设为可选。
- 当前只支持 **Python 3.13 x64**；其他 Python 版本需要重新生成并编译绑定。
- 定时器、`script_tick`、信号回调、热键回调等由 OBS scripting 层注册。真实直播姬中
  已观察到原脚本的 `obs.timer_add` 周期回调、HTTP/CDP 线程与正常退出；所有
  组合与超长时间运行尚未逐一验证。详见仓库的 `docs/compatibility.md`
  （发行包内不含仓库级文档）。
- 直播姬升级到新版本目录后需要重新安装插件；若宿主 libobs/frontend ABI 变化，
  需用对应版本的 `obs.dll`、`obs-frontend-api.dll` 与头文件重新构建。

## 从源码构建

在仓库根目录：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build_python.ps1
```

如果自动定位失败，可显式指定：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build_python.ps1 `
  -LivehimeDir "D:\bilibili直播姬\livehime\8.17.1.11402" `
  -PythonDir "C:\Users\me\AppData\Local\Programs\Python\Python313"
```

首次构建会调用 `make_obs_lib.ps1`，用 `dumpbin`/`lib.exe` 从直播姬的 `obs.dll`
生成 `build\obs\obs.lib`，并从 `obs-frontend-api.dll` 生成
`build\obs\obs-frontend-api.lib`；之后可加 `-SkipDeps` 复用这两个文件。默认输出：

```text
build\python\dsh-python.dll
build\python\_obspython.pyd
build\python\obspython.py
```

构建需要 VS2022 x64 工具链、本机直播姬 `obs.dll` 与 `obs-frontend-api.dll`，以及
Python 3.13 64 位开发文件（`include\Python.h`、`libs\python313.lib`、
`python313.dll`）。仓库已自带 `third_party/obs-scripting`（含
`obs-scripting-python-frontend.c` 与 `obs-frontend-api.h`）、`third_party/w32-pthreads`
和用 SWIG 4.5.1 `-DENABLE_UI` 预生成的 `plugins/python/generated` 绑定。

`dsh-python.dll` 编译 `dsh_python.cpp`、`dsh_frontend_compat.cpp`、OBS scripting
Python/前端桥源码、w32-pthreads 与 cstrcache，定义 `ENABLE_UI`，链接 `obs.lib`、
`obs-frontend-api.lib`，对 `obs-frontend-api.dll` 使用延迟导入，且不链接
`python313.lib`；`_obspython.pyd` 由 `obspython_wrap.c` 生成并链接
`obs.lib`、`obs-frontend-api.lib` 与 `python313.lib`。

生成发行包（需要 Python 3.9+）：

```powershell
python .\scripts\package_python_release.py --out .\dist\dsh-python-v1.1.0.zip
```

## 许可证

`dsh-python` 按 **GPL-2.0-only** 发布；其中自研的直播姬前端兼容层
（`plugins/python/src/dsh_frontend_compat.cpp`）同样按 GPL-2.0-only 发布。
OBS scripting 源码（含 `obs-scripting-python-frontend.c`）、libobs 头文件与
`obs-frontend-api.h` 来自 OBS Studio 32.0.4（GPL-2.0-or-later）；`w32-pthreads`
来自 OBS 的 pthreads-win32（LGPL-2.1）；`_obspython.pyd` / `obspython.py` 是由
`obspython.i` 通过 SWIG 4.5.1 生成的绑定。详见 `THIRD_PARTY_NOTICES.md`、
`LICENSE` 与 `LICENSES/`。
