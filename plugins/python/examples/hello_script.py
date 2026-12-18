"""dsh-python 的最小示例脚本。

在直播姬插件管理器中把「脚本文件」指向本文件，点击「重新加载脚本」，
脚本的属性会出现在「Python 脚本加载器」分组上方。
"""

import obspython as obs

greeting = "Hello Livehime"
count = 3
enabled = True


def script_description():
    return "DSH Python Loader 示例：问候语、计数与一个按钮"


def script_defaults(settings):
    obs.obs_data_set_default_string(settings, "greeting", greeting)
    obs.obs_data_set_default_int(settings, "count", count)
    obs.obs_data_set_default_bool(settings, "enabled", enabled)


def on_click(props, prop):
    obs.script_log(
        obs.LOG_INFO,
        "[hello_script] %s x%d (enabled=%s)" % (greeting, count, enabled),
    )
    return False


def script_properties():
    props = obs.obs_properties_create()
    obs.obs_properties_add_text(props, "greeting", "问候语", obs.OBS_TEXT_DEFAULT)
    obs.obs_properties_add_int(props, "count", "计数", 0, 100, 1)
    obs.obs_properties_add_bool(props, "enabled", "启用日志")
    obs.obs_properties_add_button(props, "hello_button", "写入日志", on_click)
    return props


def script_load(settings):
    obs.script_log(
        obs.LOG_INFO,
        "[hello_script] loaded with %s (obs %s)"
        % (settings and obs.obs_data_get_string(settings, "greeting"), obs.obs_get_version_string()),
    )


def script_update(settings):
    global greeting, count, enabled
    greeting = obs.obs_data_get_string(settings, "greeting") or "Hello Livehime"
    count = obs.obs_data_get_int(settings, "count")
    enabled = obs.obs_data_get_bool(settings, "enabled")


def script_unload():
    obs.script_log(obs.LOG_INFO, "[hello_script] unloaded")
