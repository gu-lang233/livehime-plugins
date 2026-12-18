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
  `script_load`、`script_update`、`script_unload` 等入口。
- 脚本属性与加载器属性合并显示在管理器的 OBS 属性面板中：脚本自己的属性在上，
  「Python 脚本加载器」分组在下。
- 源属性包含：`script_path`（脚本文件）、`python_home`（可选 Python 3.13 目录）、
  `auto_load`（启动时自动加载）、「重新加载脚本」「卸载脚本」按钮和状态信息。
- 自动探测 Python：环境变量 `DSH_PYTHON_HOME` → 注册表 Python 3.13 安装路径 →
  常见安装目录；也可在源属性里填写 `python_home`。
- 无需把 Python 加入 `PATH`：`dsh-python.dll` 不直接导入 `python313.dll`，
  运行时初始化 Python 3.13 后再加载自带的 `_obspython.pyd` / `obspython.py`。
- 支持中文安装/脚本路径；用户设置写入场景 JSON，脚本默认值合并到源 settings。
- 不依赖 Qt；不修改 OBS 前端，也不向场景自动添加源。

## 系统要求

- Windows 10/11 x64，bilibili 直播姬 **8.17.1.11402**（libobs 32.0.4）；
- 已安装 **Python 3.13（64 位）**，包含标准库和 `python313.dll`；
  当前发行版只支持 Python 3.13（`_obspython.pyd` 链接 `python313.dll`）；
- 属性编辑需配合直播姬插件管理器。

Python 解释器、标准库和 `python313.dll` **不包含在发行包中**。如果 Python 不在
默认位置，安装时勾选 “Add Python to PATH” 不是必须的；只要注册表安装信息完整，
或在源的 `python_home` / 环境变量 `DSH_PYTHON_HOME` 中指定安装根目录即可。

## 发行包内容

解压 `dsh-python-v1.0.0.zip` 后得到 `dsh-python/`：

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
   选择解压后的 `dsh-python` 目录。
3. 启动直播姬。插件提供 `dsh_python_script` 源类型，但不会自动添加源。
4. 打开直播姬插件管理器的「属性面板」页，选择 `dsh-python.dll` →
   `Python 脚本 (dsh_python_script) [input]`；点击「添加到直播姬」创建源，
   然后选中场景实例「Python 脚本」，在「脚本文件」中选择 `.py` 文件并
   「应用到场景」。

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
- 在管理器的属性面板中，脚本加载后其自身属性会出现在
  「Python 脚本加载器」分组上方；`重新加载脚本` 用于在预览进程里重新导入脚本，
  `卸载脚本` 用于停止当前预览实例的脚本。修改后点击「应用到场景」才会写入
  场景 JSON，重启直播姬后真实场景中的源才会重新加载。
- 管理器的属性面板是独立的 helper 进程；在那里点击脚本按钮或重载脚本只影响
  预览实例，不会直接控制直播姬进程里的源。直播姬运行时如需重新加载脚本，
  请退出直播姬、在管理器中调整并保存，然后重新启动。

详细属性、场景 JSON 示例、Python 查找规则、限制和排错见
[`docs/usage.md`](docs/usage.md)。

## 兼容性与限制

- 已在直播姬 libobs 32.0.4 + Python 3.13.5 x64 下验证：加载 `dsh-python.dll`、
  注册 `dsh_python_script`、在属性宿主中创建源、加载脚本、显示脚本属性、
  合并默认值、保留自定义设置、按钮回调、重新加载、卸载、中文脚本路径，
  以及在 `PATH` 不含 Python 时自动探测并运行。
- **不支持 OBS 前端 API**：`obs_frontend_*`、OBS 主窗口菜单/dock、前端回调等
  在直播姬中不可用（插件的 `stub_frontend.c` 不注入任何前端函数）。
- 当前只支持 **Python 3.13 x64**；其他 Python 版本需要重新生成并编译绑定。
- 需要依赖 OBS 完整前端、推流输出上下文或图形渲染上下文的脚本 API 可能不可用；
  详见仓库的 `docs/compatibility.md`（发行包内不含仓库级文档）。
- 定时器、tick 回调、信号回调、热键回调等依赖宿主 libobs 主循环/事件循环的
  功能由 OBS scripting 层注册；基础加载/属性/按钮已实测，直播姬中的全部
  定时器与信号场景尚未逐一验证。
- 直播姬升级到新版本目录后需要重新安装插件；若宿主 libobs ABI 变化，
  需用对应版本的 libobs 头文件重新构建。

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

首次构建会调用 `make_obs_lib.ps1` 生成 `build\obs\obs.lib`，之后可加 `-SkipDeps`
复用。默认输出：

```text
build\python\dsh-python.dll
build\python\_obspython.pyd
build\python\obspython.py
```

构建需要 VS2022 x64 工具链、本机直播姬 `obs.dll`（生成 `obs.lib`）以及
Python 3.13 64 位开发文件（`include\Python.h`、`libs\python313.lib`、
`python313.dll`）。仓库已自带 `third_party/obs-scripting`、`third_party/w32-pthreads`
和预生成的 `plugins/python/generated` SWIG 绑定。

生成发行包（需要 Python 3.9+）：

```powershell
python .\scripts\package_python_release.py --out .\dist\dsh-python-v1.0.0.zip
```

## 许可证

`dsh-python` 按 **GPL-2.0-only** 发布。OBS scripting 源码与 libobs 头文件来自
OBS Studio 32.0.4（GPL-2.0-or-later）；`w32-pthreads` 来自 OBS 的
pthreads-win32（LGPL-2.1）；`_obspython.pyd` / `obspython.py` 是由
`obspython.i` 通过 SWIG 4.5.1 生成的绑定。详见 `THIRD_PARTY_NOTICES.md`、
`LICENSE` 与 `LICENSES/`。
