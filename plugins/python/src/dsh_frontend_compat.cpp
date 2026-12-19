// Compatibility helpers for OBS frontend APIs that livehime never wires up.
//
// livehime ships obs-frontend-api.dll, but its callbacks pointer stays null:
// obs_frontend_get_current_scene() logs an error and returns nullptr, and
// obs_frontend_add_event_callback() is a no-op.  The OBS Python frontend
// bindings rely on both.  This file provides a small fallback used only by the
// vendored obs-scripting-python-frontend.c inside dsh-python.dll.

#include <windows.h>

#include <obs.h>
#include <obs-frontend-api.h>

#include <algorithm>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

bool ReadUtf8File(const fs::path &path, std::string &out)
{
	FILE *file = nullptr;
	if (_wfopen_s(&file, path.c_str(), L"rb") != 0 || !file)
		return false;

	std::string data;
	char buffer[8192];
	for (;;) {
		const size_t got = fread(buffer, 1, sizeof(buffer), file);
		if (got)
			data.append(buffer, got);
		if (got != sizeof(buffer))
			break;
	}
	fclose(file);

	if (data.size() >= 3 && static_cast<unsigned char>(data[0]) == 0xEF &&
	    static_cast<unsigned char>(data[1]) == 0xBB &&
	    static_cast<unsigned char>(data[2]) == 0xBF)
		data.erase(0, 3);

	out = std::move(data);
	return true;
}

obs_source_t *StrongSceneByName(const std::string &name)
{
	if (name.empty())
		return nullptr;

	obs_source_t *source = obs_get_source_by_name(name.c_str());
	if (!source)
		return nullptr;

	if (obs_source_get_type(source) != OBS_SOURCE_TYPE_SCENE) {
		obs_source_release(source);
		return nullptr;
	}
	return source;
}

struct SceneSearch {
	obs_source_t *found = nullptr;
};

bool FindActiveScene(void *param, obs_source_t *scene)
{
	auto *search = static_cast<SceneSearch *>(param);
	if (obs_source_active(scene) || obs_source_showing(scene)) {
		search->found = obs_source_get_ref(scene);
		return false;
	}
	return true;
}

// Standard OBS identifies the current scene through the main canvas.  Older
// livehime builds do not put a scene there until output starts, so treat this
// as the first choice and fall back to livehime's own persisted state.
obs_source_t *SceneFromCanvas()
{
	obs_canvas_t *canvas = obs_get_main_canvas();
	if (!canvas)
		return nullptr;

	obs_source_t *result = nullptr;
	for (uint32_t channel = 0; channel < 64 && !result; ++channel) {
		obs_source_t *source = obs_canvas_get_channel(canvas, channel);
		if (!source)
			continue;
		if (obs_source_get_type(source) == OBS_SOURCE_TYPE_SCENE)
			result = obs_source_get_ref(source);
		obs_source_release(source);
	}

	if (!result) {
		SceneSearch search;
		obs_canvas_enum_scenes(canvas, FindActiveScene, &search);
		result = search.found;
	}

	obs_canvas_release(canvas);
	return result;
}

std::wstring LocalAppDataDir()
{
	wchar_t buffer[32768];
	const DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", buffer, 32768);
	if (!length || length >= 32768)
		return {};
	return std::wstring(buffer, length);
}

std::vector<fs::path> ProfileDirectories()
{
	std::vector<fs::path> result;
	const std::wstring local = LocalAppDataDir();
	if (local.empty())
		return result;

	std::error_code ec;
	const fs::path root = fs::path(local) / L"bililive" / L"User Data";
	for (fs::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
		std::error_code dir_ec;
		if (it->is_directory(dir_ec) && !dir_ec)
			result.push_back(it->path());
	}
	std::sort(result.begin(), result.end());
	return result;
}

// livehime keeps the scene selected in its UI here.  The scene collection JSON
// is written on exit and serves as a second, independent source of truth.
std::string SceneNameFromPreferences(const fs::path &file, const char *field)
{
	std::string text;
	if (!ReadUtf8File(file, text))
		return {};

	obs_data_t *root = obs_data_create_from_json(text.c_str());
	if (!root)
		return {};

	std::string result;
	obs_data_t *livehime = obs_data_get_obj(root, "livehime");
	obs_data_t *livemodel = livehime ? obs_data_get_obj(livehime, "livemodel") : nullptr;
	if (livemodel) {
		const char *value = obs_data_get_string(livemodel, field);
		if (value)
			result = value;
	}
	if (livemodel)
		obs_data_release(livemodel);
	if (livehime)
		obs_data_release(livehime);
	obs_data_release(root);
	return result;
}

std::string SceneNameFromCollection(const fs::path &file)
{
	std::string text;
	if (!ReadUtf8File(file, text))
		return {};

	obs_data_t *root = obs_data_create_from_json(text.c_str());
	if (!root)
		return {};

	std::string result;
	const char *value = obs_data_get_string(root, "current_scene");
	if (value)
		result = value;
	obs_data_release(root);
	return result;
}

obs_source_t *SceneFromLivehimeState(std::string &matched_name)
{
	std::vector<fs::path> profiles = ProfileDirectories();

	for (const fs::path &profile : profiles) {
		const fs::path prefs = profile / L"Preferences";
		for (const char *field : {"h_scene_name", "v_scene_name"}) {
			const std::string name = SceneNameFromPreferences(prefs, field);
			if (obs_source_t *source = StrongSceneByName(name)) {
				matched_name = name;
				return source;
			}
		}
	}

	struct CollectionFile {
		fs::path path;
		fs::file_time_type modified;
	};
	std::vector<CollectionFile> collections;
	for (const fs::path &profile : profiles) {
		std::error_code ec;
		const fs::path dir = profile / L"Scene Collection";
		for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
			std::error_code file_ec;
			if (!it->is_regular_file(file_ec) || file_ec)
				continue;
			if (it->path().extension() != L".json")
				continue;
			std::error_code time_ec;
			const auto modified = it->last_write_time(time_ec);
			if (!time_ec)
				collections.push_back({it->path(), modified});
		}
	}
	std::sort(collections.begin(), collections.end(), [](const CollectionFile &a, const CollectionFile &b) {
		return a.modified > b.modified;
	});
	for (const CollectionFile &collection : collections) {
		const std::string name = SceneNameFromCollection(collection.path);
		if (obs_source_t *source = StrongSceneByName(name)) {
			matched_name = name;
			return source;
		}
	}
	return nullptr;
}

} // namespace

extern "C" obs_source_t *dsh_frontend_get_current_scene(void)
{
	if (obs_source_t *source = SceneFromCanvas())
		return source;

	std::string name;
	if (obs_source_t *source = SceneFromLivehimeState(name)) {
		blog(LOG_DEBUG, "[dsh-python] frontend current scene resolved to '%s'", name.c_str());
		return source;
	}
	return nullptr;
}

struct UiTask {
	void (*function)(void *);
	void *param;
};

namespace {

std::mutex g_ui_tasks_mutex;
std::deque<UiTask> g_ui_tasks;
UINT g_ui_message = 0;
HWND g_ui_window = nullptr;
WNDPROC g_ui_old_proc = nullptr;
bool g_ui_attempted = false;

LRESULT CALLBACK UiWindowProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
	if (message == g_ui_message && g_ui_message != 0) {
		std::deque<UiTask> tasks;
		{
			std::lock_guard<std::mutex> lock(g_ui_tasks_mutex);
			tasks.swap(g_ui_tasks);
		}
		for (const UiTask &task : tasks)
			task.function(task.param);
		return 0;
	}
	return CallWindowProcW(g_ui_old_proc, hwnd, message, wparam, lparam);
}

BOOL CALLBACK FindWindowForProcess(HWND hwnd, LPARAM lparam)
{
	DWORD pid = 0;
	GetWindowThreadProcessId(hwnd, &pid);
	if (pid != GetCurrentProcessId() || !IsWindowVisible(hwnd))
		return TRUE;

	wchar_t title[256];
	if (GetWindowTextW(hwnd, title, static_cast<int>(_countof(title))) <= 0)
		return TRUE;

	HWND *best = reinterpret_cast<HWND *>(lparam);
	if (!*best) {
		*best = hwnd;
		return FALSE;
	}
	return TRUE;
}

bool EnsureUiBridge()
{
	std::lock_guard<std::mutex> lock(g_ui_tasks_mutex);
	if (g_ui_window && IsWindow(g_ui_window))
		return true;
	if (g_ui_attempted)
		return false;
	g_ui_attempted = true;

	g_ui_message = RegisterWindowMessageW(L"DSHPythonUiDispatch");
	if (!g_ui_message)
		return false;

	HWND hwnd = nullptr;
	EnumWindows(FindWindowForProcess, reinterpret_cast<LPARAM>(&hwnd));
	if (!hwnd)
		return false;

	SetLastError(0);
	const LONG_PTR previous = SetWindowLongPtrW(hwnd, GWLP_WNDPROC,
						  reinterpret_cast<LONG_PTR>(UiWindowProc));
	if (!previous && GetLastError() != 0)
		return false;
	g_ui_old_proc = reinterpret_cast<WNDPROC>(previous);
	g_ui_window = hwnd;

	wchar_t title[128];
	GetWindowTextW(hwnd, title, static_cast<int>(_countof(title)));
	blog(LOG_INFO, "[dsh-python] UI bridge attached to window '%ls'", title);
	return true;
}

bool SubmitUiTask(UiTask task)
{
	if (!EnsureUiBridge())
		return false;
	{
		std::lock_guard<std::mutex> lock(g_ui_tasks_mutex);
		g_ui_tasks.push_back(task);
	}
	if (!PostMessageW(g_ui_window, g_ui_message, 0, 0)) {
		std::lock_guard<std::mutex> lock(g_ui_tasks_mutex);
		if (!g_ui_tasks.empty() && g_ui_tasks.back().function == task.function &&
		    g_ui_tasks.back().param == task.param)
			g_ui_tasks.pop_back();
		return false;
	}
	return true;
}

} // namespace

struct PendingFrontendEvent {
	obs_frontend_event_cb callback;
	void *private_data;
	bool cancelled;
};

namespace {

std::mutex g_pending_events_mutex;
std::vector<PendingFrontendEvent *> g_pending_events;

bool IsLivehimeProcess()
{
	wchar_t path[MAX_PATH] = {};
	const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
	if (!length || length >= MAX_PATH)
		return false;
	const wchar_t *name = wcsrchr(path, L'\\');
	return _wcsicmp(name ? name + 1 : path, L"livehime.exe") == 0;
}

} // namespace

// Runs on the borrowed livehime UI thread.
static void DispatchFinishedLoading(void *param)
{
	PendingFrontendEvent *pending = static_cast<PendingFrontendEvent *>(param);
	bool cancelled = true;
	{
		std::lock_guard<std::mutex> lock(g_pending_events_mutex);
		auto it = std::find(g_pending_events.begin(), g_pending_events.end(), pending);
		if (it != g_pending_events.end()) {
			cancelled = pending->cancelled;
			g_pending_events.erase(it);
		}
	}
	if (!cancelled && pending->callback)
		pending->callback(OBS_FRONTEND_EVENT_FINISHED_LOADING, pending->private_data);
	delete pending;
}

extern "C" void dsh_frontend_add_event_callback(obs_frontend_event_cb callback, void *private_data)
{
	if (!callback)
		return;

	// The property editor and headless test host are preview processes.  They
	// have no livehime UI thread, so do not synthesize frontend events there.
	if (!IsLivehimeProcess()) {
		blog(LOG_INFO,
		     "[dsh-python] preview host: skipping synthetic FINISHED_LOADING event");
		return;
	}

	// livehime never emits frontend events.  Scripts expect FINISHED_LOADING
	// to create their initial sources, and livehime's scene/item signal
	// handlers must run on its UI thread.  livehime does not install an OBS
	// UI task handler, so borrow a livehime window message for the dispatch.
	PendingFrontendEvent *pending = new PendingFrontendEvent{callback, private_data, false};
	{
		std::lock_guard<std::mutex> lock(g_pending_events_mutex);
		g_pending_events.push_back(pending);
	}
	if (!SubmitUiTask({DispatchFinishedLoading, pending})) {
		{
			std::lock_guard<std::mutex> lock(g_pending_events_mutex);
			auto it = std::find(g_pending_events.begin(), g_pending_events.end(), pending);
			if (it != g_pending_events.end())
				g_pending_events.erase(it);
		}
		delete pending;
		blog(LOG_WARNING, "[dsh-python] no livehime UI window available; FINISHED_LOADING not dispatched");
	}
}

extern "C" void dsh_frontend_remove_event_callback(obs_frontend_event_cb callback, void *private_data)
{
	std::lock_guard<std::mutex> lock(g_pending_events_mutex);
	for (PendingFrontendEvent *pending : g_pending_events) {
		if (pending->callback == callback && pending->private_data == private_data)
			pending->cancelled = true;
	}
}

extern "C" void dsh_frontend_shutdown()
{
	std::lock_guard<std::mutex> lock(g_ui_tasks_mutex);
	if (g_ui_window && IsWindow(g_ui_window) && g_ui_old_proc) {
		SetLastError(0);
		const LONG_PTR previous = SetWindowLongPtrW(g_ui_window, GWLP_WNDPROC,
							  reinterpret_cast<LONG_PTR>(g_ui_old_proc));
		if (previous || GetLastError() == 0)
			g_ui_old_proc = nullptr;
	}
	g_ui_window = nullptr;
}
