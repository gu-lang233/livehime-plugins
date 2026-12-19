/*
 * dsh-python: OBS-style Python 3.13 script loader source for Bilibili Livehime.
 *
 * The script host is built on OBS Studio 32.0.4's obs-scripting layer
 * (third_party/obs-scripting) and the generated obspython bindings in
 * plugins/python/generated. This file is licensed under GPL-2.0-only, see the
 * repository LICENSE and THIRD_PARTY_NOTICES.md.
 */

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>

#include <obs-module.h>
#include <obs-scripting.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <cwctype>
#include <mutex>
#include <string>
#include <vector>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("dsh-python", "en-US")

#define LOG_PREFIX "[dsh-python] "
#define SETTING_SCRIPT_PATH "script_path"
#define SETTING_PYTHON_HOME "python_home"
#define SETTING_AUTO_LOAD "auto_load"
#define PROP_RELOAD "dsh_python_reload"
#define PROP_UNLOAD "dsh_python_unload"
#define PROP_STATUS "dsh_python_status"
#define GROUP_LOADER "dsh_python_loader"

static std::wstring g_python_module_dir;
static std::wstring g_loaded_python_home;
static bool g_python_ready = false;
static bool g_scripting_loaded = false;
static bool g_python_init_failed = false;
static std::atomic<int> g_active_scripts{0};
static HMODULE g_frontend_api_module = nullptr;
static std::mutex g_python_mutex;
static std::string g_last_script_error;

static std::string WideToUtf8(const std::wstring &text);

extern "C" const char *dsh_python_module_dir_utf8(void)
{
	static std::string dir;
	dir = WideToUtf8(g_python_module_dir);
	return dir.c_str();
}

static void dsh_script_log_callback(void *, obs_script_t *, int level, const char *msg)
{
	if (msg && level <= LOG_WARNING)
		g_last_script_error = msg;
}

static std::wstring Utf8ToWide(const std::string &text)
{
	if (text.empty())
		return std::wstring();

	int needed = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
					 (int)text.size(), nullptr, 0);
	UINT codepage = CP_UTF8;
	DWORD flags = MB_ERR_INVALID_CHARS;
	if (needed <= 0) {
		codepage = CP_ACP;
		flags = 0;
		needed = MultiByteToWideChar(codepage, flags, text.data(), (int)text.size(), nullptr, 0);
	}
	if (needed <= 0)
		return std::wstring();

	std::wstring out((size_t)needed, L'\0');
	MultiByteToWideChar(codepage, flags, text.data(), (int)text.size(), out.data(), needed);
	return out;
}

static std::string WideToUtf8(const std::wstring &text)
{
	if (text.empty())
		return std::string();
	int needed = WideCharToMultiByte(CP_UTF8, 0, text.data(), (int)text.size(), nullptr, 0, nullptr, nullptr);
	if (needed <= 0)
		return std::string();
	std::string out((size_t)needed, '\0');
	WideCharToMultiByte(CP_UTF8, 0, text.data(), (int)text.size(), out.data(), needed, nullptr, nullptr);
	return out;
}

static std::wstring TrimWide(const std::wstring &text)
{
	size_t begin = 0;
	size_t end = text.size();
	while (begin < end && iswspace(text[begin]))
		++begin;
	while (end > begin && iswspace(text[end - 1]))
		--end;
	return text.substr(begin, end - begin);
}

static std::wstring NormalizeDir(const std::string &utf8)
{
	std::wstring value = TrimWide(Utf8ToWide(utf8));
	if (value.size() >= 2 && value.front() == L'"' && value.back() == L'"')
		value = TrimWide(value.substr(1, value.size() - 2));
	if (value.empty())
		return std::wstring();

	wchar_t full[32768];
	DWORD count = GetFullPathNameW(value.c_str(), (DWORD)(sizeof(full) / sizeof(full[0])), full, nullptr);
	std::wstring out = count ? std::wstring(full, count) : value;
	while (out.size() > 3 && (out.back() == L'\\' || out.back() == L'/'))
		out.pop_back();
	return out;
}

static bool FileExistsW(const std::wstring &path)
{
	DWORD attrs = GetFileAttributesW(path.c_str());
	return attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY);
}

static bool DirExistsW(const std::wstring &path)
{
	DWORD attrs = GetFileAttributesW(path.c_str());
	return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY);
}

static std::wstring GetEnvW(const wchar_t *name)
{
	DWORD needed = GetEnvironmentVariableW(name, nullptr, 0);
	if (needed == 0)
		return std::wstring();
	std::wstring out(needed, L'\0');
	DWORD got = GetEnvironmentVariableW(name, out.data(), needed);
	if (got == 0)
		return std::wstring();
	out.resize(got);
	return out;
}

static bool IsValidPythonHome(const std::wstring &home)
{
	if (home.empty() || !DirExistsW(home))
		return false;
	return FileExistsW(home + L"\\python313.dll") && FileExistsW(home + L"\\Lib\\os.py");
}

static bool ReadRegistryString(HKEY root, const wchar_t *subkey, const wchar_t *value_name,
			       std::wstring &out)
{
	HKEY key = nullptr;
	if (RegOpenKeyExW(root, subkey, 0, KEY_READ | KEY_WOW64_64KEY, &key) != ERROR_SUCCESS)
		return false;

	wchar_t buffer[32768];
	DWORD bytes = sizeof(buffer);
	DWORD type = 0;
	LONG result = RegQueryValueExW(key, value_name, nullptr, &type, (LPBYTE)buffer, &bytes);
	RegCloseKey(key);
	if (result != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ) || bytes < sizeof(wchar_t))
		return false;

	size_t chars = bytes / sizeof(wchar_t);
	if (chars > 0 && buffer[chars - 1] == L'\0')
		--chars;
	out.assign(buffer, chars);
	return !out.empty();
}

static std::wstring DirNameOf(const std::wstring &path)
{
	size_t pos = path.find_last_of(L"\\/");
	if (pos == std::wstring::npos)
		return std::wstring();
	return path.substr(0, pos);
}

static std::wstring CandidateFromRegistry(HKEY root, const wchar_t *key)
{
	std::wstring value;
	if (ReadRegistryString(root, key, nullptr, value))
		return value;
	if (ReadRegistryString(root, key, L"ExecutablePath", value)) {
		std::wstring trimmed = TrimWide(value);
		if (trimmed.size() >= 2 && trimmed.front() == L'"' && trimmed.back() == L'"')
			trimmed = trimmed.substr(1, trimmed.size() - 2);
		return DirNameOf(trimmed);
	}
	return std::wstring();
}

static std::wstring DetectPythonHome()
{
	std::vector<std::wstring> candidates;

	std::wstring env = TrimWide(GetEnvW(L"DSH_PYTHON_HOME"));
	if (!env.empty())
		candidates.push_back(env);

	const wchar_t *subkeys[] = {
		L"Software\\Python\\PythonCore\\3.13\\InstallPath",
		L"Software\\Python\\PythonCore\\3.13-64\\InstallPath",
	};
	for (const wchar_t *subkey : subkeys) {
		std::wstring value = CandidateFromRegistry(HKEY_CURRENT_USER, subkey);
		if (!value.empty())
			candidates.push_back(value);
	}
	for (const wchar_t *subkey : subkeys) {
		std::wstring value = CandidateFromRegistry(HKEY_LOCAL_MACHINE, subkey);
		if (!value.empty())
			candidates.push_back(value);
	}

	std::wstring local_app_data = GetEnvW(L"LOCALAPPDATA");
	if (!local_app_data.empty())
		candidates.push_back(local_app_data + L"\\Programs\\Python\\Python313");
	std::wstring program_files = GetEnvW(L"ProgramFiles");
	if (!program_files.empty())
		candidates.push_back(program_files + L"\\Python313");
	candidates.push_back(L"C:\\Python313");

	for (const std::wstring &candidate : candidates) {
		std::wstring home = NormalizeDir(WideToUtf8(candidate));
		if (IsValidPythonHome(home))
			return home;
	}
	return std::wstring();
}

static HMODULE GetThisModule()
{
	HMODULE module = nullptr;
	GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			   reinterpret_cast<LPCWSTR>(&GetThisModule), &module);
	return module;
}

static std::wstring DerivePythonModuleDir()
{
	HMODULE module = GetThisModule();
	wchar_t path[32768];
	DWORD count = module ? GetModuleFileNameW(module, path, (DWORD)(sizeof(path) / sizeof(path[0]))) : 0;
	if (count == 0)
		return std::wstring();
	std::wstring dll_path(path, count);
	std::wstring plugins_dir = DirNameOf(dll_path);
	std::wstring app_dir = DirNameOf(plugins_dir);
	if (app_dir.empty())
		return std::wstring();
	return app_dir + L"\\data\\plugins\\dsh-python\\python";
}

static bool EnsurePython(const std::wstring &preferred_home, std::string &error)
{
	std::lock_guard<std::mutex> lock(g_python_mutex);

	if (g_python_ready) {
		if (!preferred_home.empty() && _wcsicmp(preferred_home.c_str(), g_loaded_python_home.c_str()) != 0) {
			blog(LOG_WARNING,
			     LOG_PREFIX " python_home differs from the Python already initialized (%s); restart Livehime to use the new directory",
			     WideToUtf8(g_loaded_python_home).c_str());
		}
		return true;
	}

	if (g_python_init_failed) {
		error = "Python 初始化曾失败；请修正 Python 环境或 python_home 后重启直播姬";
		return false;
	}

	if (!g_scripting_loaded) {
		if (!obs_scripting_load()) {
			error = "OBS 脚本子系统初始化失败";
			g_python_init_failed = true;
			return false;
		}
		g_scripting_loaded = true;
		obs_scripting_set_log_callback(dsh_script_log_callback, nullptr);
	}

	std::wstring home;
	if (!preferred_home.empty()) {
		home = preferred_home;
		if (!IsValidPythonHome(home)) {
			error = "指定的 Python 3.13 目录无效（需包含 python313.dll 与 Lib\\os.py）：" + WideToUtf8(home);
			return false;
		}
	} else {
		home = DetectPythonHome();
		if (home.empty()) {
			error = "未找到 Python 3.13 x64。请安装 Python 3.13 64 位，或在 python_home 中填写其安装目录";
			return false;
		}
	}

	const std::wstring py_module = g_python_module_dir + L"\\obspython.py";
	const std::wstring py_binary = g_python_module_dir + L"\\_obspython.pyd";
	if (!FileExistsW(py_module) || !FileExistsW(py_binary)) {
		error = "缺少 Python 绑定文件（需要 obspython.py 与 _obspython.pyd）：" + WideToUtf8(g_python_module_dir);
		return false;
	}

	g_last_script_error.clear();
	std::string home_utf8 = WideToUtf8(home);
	if (!obs_scripting_load_python(home_utf8.c_str())) {
		error = "Python 3.13 x64 初始化失败（请确认已安装 64 位 Python 3.13）";
		if (!g_last_script_error.empty())
			error += "：" + g_last_script_error;
		g_python_init_failed = true;
		return false;
	}

	g_python_ready = true;
	g_loaded_python_home = home;
	blog(LOG_INFO, LOG_PREFIX " Python 3.13 runtime initialized from %s", home_utf8.c_str());
	return true;
}

struct DshPythonSource {
	obs_source_t *source = nullptr;
	obs_data_t *settings = nullptr;
	obs_script_t *script = nullptr;
	std::wstring script_path;
	std::wstring python_home;
	bool auto_load = true;
	std::string status = "未加载：请选择 .py 脚本";
	obs_text_info_type status_level = OBS_TEXT_INFO_NORMAL;
};

static void SetStatus(DshPythonSource *s, const std::string &text, obs_text_info_type level)
{
	s->status = text;
	s->status_level = level;
}

static std::string LastErrorSuffix()
{
	if (g_last_script_error.empty())
		return std::string();
	std::string message = g_last_script_error;
	while (!message.empty() && (message.back() == '\n' || message.back() == '\r'))
		message.pop_back();
	if (message.size() > 800)
		message = message.substr(0, 800) + "...";
	return "：" + message;
}

static void UnloadScript(DshPythonSource *s)
{
	if (s->script) {
		obs_script_destroy(s->script);
		s->script = nullptr;
		g_active_scripts.fetch_sub(1, std::memory_order_acq_rel);
	}
}

static void SyncScriptDefaults(DshPythonSource *s)
{
	if (!s->script || !s->settings)
		return;

	obs_data_t *script_settings = obs_script_get_settings(s->script);
	if (!script_settings)
		return;

	const char *json = obs_data_get_json_with_defaults(script_settings);
	obs_data_t *merged = json ? obs_data_create_from_json(json) : nullptr;
	obs_data_release(script_settings);
	if (!merged)
		return;

	/* User-supplied values always win over the script's defaults. */
	obs_data_apply(merged, s->settings);
	obs_data_release(s->settings);
	s->settings = merged;

	if (s->source) {
		obs_data_t *source_settings = obs_source_get_settings(s->source);
		if (source_settings) {
			obs_data_apply(source_settings, s->settings);
			obs_data_release(source_settings);
		}
	}
	obs_script_update(s->script, s->settings);
}

static std::string DescribeScript(obs_script_t *script)
{
	const char *desc = script ? obs_script_get_description(script) : nullptr;
	if (desc && *desc)
		return desc;
	const char *file = script ? obs_script_get_file(script) : nullptr;
	return (file && *file) ? file : "Python 脚本";
}

static bool LoadScript(DshPythonSource *s, bool reload)
{
	if (s->script_path.empty()) {
		UnloadScript(s);
		SetStatus(s, "未选择脚本文件", OBS_TEXT_INFO_NORMAL);
		return false;
	}
	if (!FileExistsW(s->script_path)) {
		UnloadScript(s);
		SetStatus(s, "脚本文件不存在：" + WideToUtf8(s->script_path), OBS_TEXT_INFO_ERROR);
		return false;
	}

	std::string error;
	if (!EnsurePython(s->python_home, error)) {
		UnloadScript(s);
		SetStatus(s, error, OBS_TEXT_INFO_ERROR);
		blog(LOG_ERROR, LOG_PREFIX " %s", error.c_str());
		return false;
	}

	g_last_script_error.clear();

	if (reload && s->script) {
		bool ok = obs_script_reload(s->script);
		if (!ok) {
			SetStatus(s, "重新加载失败" + LastErrorSuffix(), OBS_TEXT_INFO_ERROR);
			return false;
		}
		SyncScriptDefaults(s);
		SetStatus(s, "已重新加载：" + DescribeScript(s->script), OBS_TEXT_INFO_NORMAL);
		return true;
	}

	UnloadScript(s);
	std::string path_utf8 = WideToUtf8(s->script_path);
	obs_script_t *script = obs_script_create(path_utf8.c_str(), s->settings);
	if (!script) {
		SetStatus(s, "加载失败：无法创建脚本对象（仅支持 .py 文件）" + LastErrorSuffix(), OBS_TEXT_INFO_ERROR);
		return false;
	}
	if (!obs_script_loaded(script)) {
		SetStatus(s, "加载失败：脚本导入或执行出错" + LastErrorSuffix(), OBS_TEXT_INFO_ERROR);
		obs_script_destroy(script);
		return false;
	}

	s->script = script;
	g_active_scripts.fetch_add(1, std::memory_order_acq_rel);
	SyncScriptDefaults(s);
	if (!obs_script_loaded(s->script)) {
		SetStatus(s, "加载失败：脚本在更新设置时出错" + LastErrorSuffix(), OBS_TEXT_INFO_ERROR);
		UnloadScript(s);
		return false;
	}
	SetStatus(s, "已加载：" + DescribeScript(s->script), OBS_TEXT_INFO_NORMAL);
	blog(LOG_INFO, LOG_PREFIX " loaded script: %s", path_utf8.c_str());
	return true;
}

static const char *dsh_py_get_name(void *)
{
	return obs_module_text("DSHPythonScript");
}

static void dsh_py_get_defaults(obs_data_t *settings)
{
	obs_data_set_default_string(settings, SETTING_SCRIPT_PATH, "");
	obs_data_set_default_string(settings, SETTING_PYTHON_HOME, "");
	obs_data_set_default_bool(settings, SETTING_AUTO_LOAD, true);
}

static void *dsh_py_create(obs_data_t *settings, obs_source_t *source)
{
	DshPythonSource *s = new DshPythonSource();
	s->source = source;
	s->settings = obs_data_create();
	if (settings)
		obs_data_apply(s->settings, settings);
	s->script_path = NormalizeDir(obs_data_get_string(s->settings, SETTING_SCRIPT_PATH));
	s->python_home = NormalizeDir(obs_data_get_string(s->settings, SETTING_PYTHON_HOME));
	s->auto_load = obs_data_get_bool(s->settings, SETTING_AUTO_LOAD);

	if (s->auto_load && !s->script_path.empty())
		LoadScript(s, false);
	else if (s->script_path.empty())
		SetStatus(s, "未加载：请选择 .py 脚本", OBS_TEXT_INFO_NORMAL);
	else
		SetStatus(s, "未加载（自动加载已关闭）", OBS_TEXT_INFO_NORMAL);
	return s;
}

static void dsh_py_destroy(void *data)
{
	DshPythonSource *s = static_cast<DshPythonSource *>(data);
	if (!s)
		return;
	UnloadScript(s);
	if (s->settings)
		obs_data_release(s->settings);
	delete s;
}

static void dsh_py_update(void *data, obs_data_t *settings)
{
	DshPythonSource *s = static_cast<DshPythonSource *>(data);
	if (!s || !settings)
		return;

	std::wstring new_path = NormalizeDir(obs_data_get_string(settings, SETTING_SCRIPT_PATH));
	std::wstring new_home = NormalizeDir(obs_data_get_string(settings, SETTING_PYTHON_HOME));
	bool new_auto = obs_data_get_bool(settings, SETTING_AUTO_LOAD);
	bool path_changed = _wcsicmp(new_path.c_str(), s->script_path.c_str()) != 0;
	bool home_changed = _wcsicmp(new_home.c_str(), s->python_home.c_str()) != 0;

	obs_data_clear(s->settings);
	obs_data_apply(s->settings, settings);
	s->script_path = new_path;
	s->python_home = new_home;
	s->auto_load = new_auto;

	if (path_changed) {
		UnloadScript(s);
		if (new_auto && !new_path.empty())
			LoadScript(s, false);
		else if (new_path.empty())
			SetStatus(s, "未加载：请选择 .py 脚本", OBS_TEXT_INFO_NORMAL);
		else
			SetStatus(s, "未加载（自动加载已关闭）", OBS_TEXT_INFO_NORMAL);
		return;
	}

	if (home_changed && g_python_ready) {
		blog(LOG_WARNING, LOG_PREFIX " python_home change takes effect after Livehime is restarted");
		SetStatus(s, "已更新设置；python_home 的修改将在重启直播姬后生效", OBS_TEXT_INFO_NORMAL);
	}

	if (s->script) {
		obs_script_update(s->script, s->settings);
		if (!obs_script_loaded(s->script))
			SetStatus(s, "脚本未处于加载状态", OBS_TEXT_INFO_ERROR);
		else if (!(home_changed && g_python_ready))
			SetStatus(s, "已应用设置：" + DescribeScript(s->script), OBS_TEXT_INFO_NORMAL);
	} else if (new_auto && !new_path.empty()) {
		LoadScript(s, false);
	} else if (new_path.empty()) {
		SetStatus(s, "未加载：请选择 .py 脚本", OBS_TEXT_INFO_NORMAL);
	} else if (!new_auto) {
		SetStatus(s, "未加载（自动加载已关闭）", OBS_TEXT_INFO_NORMAL);
	}
}

static bool dsh_py_reload_clicked(obs_properties_t *, obs_property_t *, void *data)
{
	DshPythonSource *s = static_cast<DshPythonSource *>(data);
	if (!s)
		return false;
	if (s->script) {
		LoadScript(s, true);
	} else if (!s->script_path.empty()) {
		LoadScript(s, false);
	} else {
		SetStatus(s, "未选择脚本文件", OBS_TEXT_INFO_NORMAL);
	}
	return true;
}

static bool dsh_py_unload_clicked(obs_properties_t *, obs_property_t *, void *data)
{
	DshPythonSource *s = static_cast<DshPythonSource *>(data);
	if (!s)
		return false;
	if (s->script) {
		UnloadScript(s);
		SetStatus(s, "已卸载脚本（场景中的脚本设置仍会保留）", OBS_TEXT_INFO_NORMAL);
	} else {
		SetStatus(s, "脚本未加载", OBS_TEXT_INFO_NORMAL);
	}
	return true;
}

static obs_properties_t *dsh_py_properties(void *data)
{
	DshPythonSource *s = static_cast<DshPythonSource *>(data);
	obs_properties_t *script_props = nullptr;
	if (s && s->script)
		script_props = obs_script_get_properties(s->script);
	obs_properties_t *props = script_props ? script_props : obs_properties_create();
	obs_properties_t *loader = obs_properties_create();

	obs_properties_add_path(loader, SETTING_SCRIPT_PATH, obs_module_text("DSHPythonScriptPath"),
				OBS_PATH_FILE, "Python script (*.py)", nullptr);
	obs_properties_add_path(loader, SETTING_PYTHON_HOME, obs_module_text("DSHPythonHome"),
				OBS_PATH_DIRECTORY, nullptr, nullptr);
	obs_properties_add_bool(loader, SETTING_AUTO_LOAD, obs_module_text("DSHPythonAutoLoad"));
	obs_properties_add_button2(loader, PROP_RELOAD, obs_module_text("DSHPythonReload"),
				   dsh_py_reload_clicked, s);
	obs_properties_add_button2(loader, PROP_UNLOAD, obs_module_text("DSHPythonUnload"),
				   dsh_py_unload_clicked, s);

	obs_property_t *info = obs_properties_add_text(
		loader, PROP_STATUS, s ? s->status.c_str() : "未初始化", OBS_TEXT_INFO);
	obs_property_text_set_info_type(info, s ? s->status_level : OBS_TEXT_INFO_ERROR);
	obs_properties_add_group(props, GROUP_LOADER, obs_module_text("DSHPythonGroup"),
				 OBS_GROUP_NORMAL, loader);
	return props;
}

/*
 * _obspython.pyd links against livehime's obs-frontend-api.dll to expose the
 * frontend bindings. livehime does not initialize that DLL's callbacks
 * pointer; dsh_frontend_compat.cpp supplies a small, verified subset for
 * scripts. livehime.exe already has the DLL loaded; minimal hosts such as
 * props_host and the manager's embedded property preview only load obs.dll.
 * Preload the frontend DLL from the directory that supplied obs.dll before
 * Python imports _obspython.
 */
static void EnsureFrontendApiLoaded(void)
{
	if (GetModuleHandleW(L"obs-frontend-api.dll"))
		return;

	HMODULE obs = GetModuleHandleW(L"obs.dll");
	if (!obs)
		return;

	wchar_t path[1024];
	DWORD length = GetModuleFileNameW(obs, path, static_cast<DWORD>(_countof(path)));
	if (length == 0 || length >= _countof(path))
		return;

	std::wstring full(path, length);
	const size_t slash = full.find_last_of(L"\\/");
	if (slash == std::wstring::npos)
		return;
	full.resize(slash + 1);
	full += L"obs-frontend-api.dll";

	g_frontend_api_module = LoadLibraryExW(full.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
	if (g_frontend_api_module) {
		blog(LOG_DEBUG, LOG_PREFIX " loaded OBS frontend API from %s", WideToUtf8(full).c_str());
	} else {
		blog(LOG_WARNING, LOG_PREFIX " could not load OBS frontend API from %s (error %lu); frontend-dependent scripts will not work",
		     WideToUtf8(full).c_str(), GetLastError());
	}
}

static struct obs_source_info dsh_python_source_info = {};

extern "C" void dsh_frontend_shutdown();

bool obs_module_load(void)
{
	g_python_module_dir = DerivePythonModuleDir();
	obs_scripting_set_log_callback(dsh_script_log_callback, nullptr);
	EnsureFrontendApiLoaded();

	dsh_python_source_info.id = "dsh_python_script";
	dsh_python_source_info.type = OBS_SOURCE_TYPE_INPUT;
	dsh_python_source_info.output_flags = 0;
	dsh_python_source_info.get_name = dsh_py_get_name;
	dsh_python_source_info.create = dsh_py_create;
	dsh_python_source_info.destroy = dsh_py_destroy;
	dsh_python_source_info.update = dsh_py_update;
	dsh_python_source_info.get_defaults = dsh_py_get_defaults;
	dsh_python_source_info.get_properties = dsh_py_properties;
	obs_register_source(&dsh_python_source_info);
	blog(LOG_INFO, LOG_PREFIX " loaded: registered source dsh_python_script (Python 3.13)");
	return true;
}

void obs_module_unload(void)
{
	/*
	 * Sources normally release their scripts before module unload. In a
	 * minimal libobs host without video/audio, obs_shutdown() does not wait
	 * for the source-destruction queue before unloading modules, so a
	 * source may still be tearing down its script on the destruction task
	 * thread. Finalizing Python concurrently with that unload deadlocks.
	 * Leave the runtime for process exit in that case; the remaining
	 * source's obs_script_destroy() still runs script_unload() normally.
	 */
	const int active_scripts = g_active_scripts.load(std::memory_order_acquire);
	dsh_frontend_shutdown();
	if (g_scripting_loaded && g_python_ready && active_scripts == 0) {
		obs_scripting_unload();
	} else if (active_scripts > 0) {
		blog(LOG_INFO, LOG_PREFIX " %d script(s) still unloading; deferring Python finalization to process exit",
		     active_scripts);
	}
	g_scripting_loaded = false;
	g_python_ready = false;
	g_python_init_failed = false;
	blog(LOG_INFO, LOG_PREFIX " unloaded");
}
