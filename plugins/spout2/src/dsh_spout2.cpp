/**
 * dsh-spout2: Qt-free Spout2 capture source for Bilibili Livehime.
 *
 * Source code adapted from Off World Live's obs-spout2-plugin 1.9.0
 * (source/win-spout-source.cpp), GPL v2.
 * The original plugin's Qt/frontend output/filter code is intentionally
 * omitted so the module can load inside Livehime's custom frontend.
 */

#include <obs-module.h>
#include "SpoutLibrary.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cstring>
#include <string>

#define SPOUT_SENDER_LIST "spoutsenders"
#define USE_FIRST_AVAILABLE_SENDER "usefirstavailablesender"
#define SPOUT_TICK_SPEED_LIMIT "tickspeedlimit"
#define SPOUT_COMPOSITE_MODE "compositemode"

#define COMPOSITE_MODE_OPAQUE 1
#define COMPOSITE_MODE_ALPHA 2
#define COMPOSITE_MODE_DEFAULT 3
#define COMPOSITE_MODE_PREMULTIPLIED 4

#define LOG_TAG "[dsh-spout2]"
#define SIDECAR_CONFIG_POLL_MS 500

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("dsh-spout2", "en-US")

struct spout_source {
	obs_source_t *source;
	char senderName[256];
	bool useFirstSender;
	gs_texture_t *texture;
	HANDLE dxHandle;
	DWORD dxFormat;
	ULONGLONG lastCheckTick;
	int width;
	int height;
	bool initialized;
	ULONGLONG tick_speed_limit;
	ULONGLONG composite_mode;
	int spout_status;
	int render_status;
	int tick_status;
	ULONGLONG last_config_check;
	SPOUTHANDLE spout_receiver_ptr;
};

#define debug(message, ...) blog(LOG_DEBUG, LOG_TAG " [%s] " message, obs_source_get_name(context->source), ##__VA_ARGS__)
#define info(message, ...) blog(LOG_INFO, LOG_TAG " [%s] " message, obs_source_get_name(context->source), ##__VA_ARGS__)
#define warn(message, ...) blog(LOG_WARNING, LOG_TAG " [%s] " message, obs_source_get_name(context->source), ##__VA_ARGS__)

struct dsh_sidecar_config {
	bool has_sender = false;
	bool use_first = true;
	char sender[256] = {};
	bool has_composite = false;
	ULONGLONG composite = 0;
	bool has_tick = false;
	ULONGLONG tick = 0;
};

static bool dsh_get_config_path(wchar_t *path, size_t path_cap)
{
	DWORD n = GetEnvironmentVariableW(L"DSH_SPOUT2_CONFIG", path, (DWORD)path_cap);
	if (n > 0 && n < path_cap)
		return true;

	wchar_t base[MAX_PATH];
	n = GetEnvironmentVariableW(L"LOCALAPPDATA", base, MAX_PATH);
	if (n == 0 || n >= MAX_PATH)
		return false;

	int written = _snwprintf_s(path, path_cap, _TRUNCATE, L"%ls\\dsh-spout2\\settings.ini", base);
	return written > 0;
}

static bool dsh_read_config_file(std::string &text)
{
	wchar_t path[2048];
	if (!dsh_get_config_path(path, sizeof(path) / sizeof(path[0])))
		return false;

	HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
				  nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE)
		return false;

	char buffer[4096];
	DWORD read = 0;
	BOOL ok = ReadFile(file, buffer, sizeof(buffer), &read, nullptr);
	CloseHandle(file);
	if (!ok || read == 0)
		return false;

	text.assign(buffer, read);
	return true;
}

static std::string dsh_trim(const std::string &value)
{
	size_t first = 0;
	size_t last = value.size();
	while (first < last && (unsigned char)value[first] <= 0x20)
		first++;
	while (last > first && (unsigned char)value[last - 1] <= 0x20)
		last--;
	return value.substr(first, last - first);
}

static bool dsh_parse_config(const std::string &raw, struct dsh_sidecar_config &cfg)
{
	size_t pos = 0;
	if (raw.size() >= 3 && (unsigned char)raw[0] == 0xEF && (unsigned char)raw[1] == 0xBB &&
	    (unsigned char)raw[2] == 0xBF)
		pos = 3;

	bool any = false;
	while (pos < raw.size()) {
		size_t end = raw.find('\n', pos);
		if (end == std::string::npos)
			end = raw.size();
		std::string line = dsh_trim(raw.substr(pos, end - pos));
		pos = end + 1;

		if (line.empty() || line[0] == '#' || line[0] == ';')
			continue;
		size_t eq = line.find('=');
		if (eq == std::string::npos)
			continue;
		std::string key = dsh_trim(line.substr(0, eq));
		std::string value = dsh_trim(line.substr(eq + 1));

		if (_stricmp(key.c_str(), "sender") == 0) {
			cfg.has_sender = true;
			if (value.empty() || _stricmp(value.c_str(), USE_FIRST_AVAILABLE_SENDER) == 0) {
				cfg.use_first = true;
				cfg.sender[0] = 0;
			} else {
				cfg.use_first = false;
				strncpy_s(cfg.sender, sizeof(cfg.sender), value.c_str(), _TRUNCATE);
			}
			any = true;
		} else if (_stricmp(key.c_str(), "composite_mode") == 0) {
			char *endptr = nullptr;
			long mode = strtol(value.c_str(), &endptr, 10);
			if (endptr != value.c_str() && mode >= COMPOSITE_MODE_OPAQUE &&
			    mode <= COMPOSITE_MODE_PREMULTIPLIED) {
				cfg.has_composite = true;
				cfg.composite = (ULONGLONG)mode;
				any = true;
			}
		} else if (_stricmp(key.c_str(), "tick_speed_limit") == 0) {
			char *endptr = nullptr;
			long tick = strtol(value.c_str(), &endptr, 10);
			if (endptr != value.c_str() && tick > 0 && tick <= 60000) {
				cfg.has_tick = true;
				cfg.tick = (ULONGLONG)tick;
				any = true;
			}
		}
	}
	return any;
}

static bool dsh_apply_config(struct spout_source *context, const struct dsh_sidecar_config &cfg)
{
	bool changed = false;

	if (cfg.has_sender) {
		if (context->useFirstSender != cfg.use_first ||
		    (!cfg.use_first && strcmp(context->senderName, cfg.sender) != 0)) {
			context->useFirstSender = cfg.use_first;
			memset(context->senderName, 0, sizeof(context->senderName));
			if (!cfg.use_first)
				strncpy_s(context->senderName, sizeof(context->senderName), cfg.sender,
					  _TRUNCATE);
			changed = true;
		}
	}
	if (cfg.has_composite && context->composite_mode != cfg.composite) {
		context->composite_mode = cfg.composite;
		changed = true;
	}
	if (cfg.has_tick && context->tick_speed_limit != cfg.tick) {
		context->tick_speed_limit = cfg.tick;
		changed = true;
	}
	return changed;
}

static bool dsh_load_sidecar_config(struct spout_source *context)
{
	std::string raw;
	if (!dsh_read_config_file(raw))
		return false;

	struct dsh_sidecar_config cfg;
	if (!dsh_parse_config(raw, cfg))
		return false;
	if (!dsh_apply_config(context, cfg))
		return false;

	context->spout_status = 1;
	context->render_status = 1;
	context->tick_status = 1;
	info("sidecar config applied: sender=%s compositemode=%llu tickspeedlimit=%llu",
	     context->useFirstSender ? USE_FIRST_AVAILABLE_SENDER : context->senderName,
	     (unsigned long long)context->composite_mode, (unsigned long long)context->tick_speed_limit);
	return true;
}

static bool win_spout_source_store_sender_info(struct spout_source *context)
{
	unsigned int width = 0, height = 0;

	if (!context->spout_receiver_ptr)
		return false;

	if (!context->spout_receiver_ptr->GetSenderInfo(context->senderName, width, height, context->dxHandle,
							context->dxFormat)) {
		return false;
	}

	context->width = (int)width;
	context->height = (int)height;
	return true;
}

static void win_spout_source_init(void *data, bool forced = false)
{
	struct spout_source *context = (struct spout_source *)data;
	if (context->initialized) {
		context->spout_status = 0;
		return;
	}

	ULONG64 tickDelta = GetTickCount64() - context->lastCheckTick;

	if (tickDelta < context->tick_speed_limit && !forced) {
		return;
	}
	context->lastCheckTick = GetTickCount64();

	if (context->spout_receiver_ptr == NULL) {
		if (context->spout_status != -1) {
			warn("Spout pointer didn't exist");
			context->spout_status = -1;
		}
		return;
	}

	int totalSenders = context->spout_receiver_ptr->GetSenderCount();

	if (totalSenders == 0) {
		if (context->spout_status != -2) {
			info("No active Spout cameras");
			context->spout_status = -2;
		}
		return;
	}

	if (context->useFirstSender) {
		if (context->spout_receiver_ptr->GetSender(0, context->senderName)) {
			if (!context->spout_receiver_ptr->SetActiveSender(context->senderName)) {
				if (context->spout_status != -4) {
					info("can't set active sender as %s", context->senderName);
					context->spout_status = -4;
				}
				return;
			}
		} else {
			if (context->spout_status != -3) {
				info("sender without name?");
				context->spout_status = -3;
			}
			return;
		}
	} else {
		int index;
		char senderName[256];
		bool exists = false;
		for (index = 0; index < totalSenders; index++) {
			senderName[0] = 0;
			context->spout_receiver_ptr->GetSender(index, senderName);
			if (strcmp(senderName, context->senderName) == 0) {
				exists = true;
				break;
			}
		}
		if (!exists) {
			if (context->spout_status != -5) {
				info("Sender Name %s not found", context->senderName);
				context->spout_status = -5;
			}
			return;
		} else {
			context->spout_status = 0;
		}
	}

	info("Getting info for sender %s", context->senderName);
	if (!win_spout_source_store_sender_info(context)) {
		warn("Named %s sender not found", context->senderName);
	} else {
		info("Sender %s is of dimensions %d x %d", context->senderName, context->width, context->height);
		obs_enter_graphics();
		gs_texture_destroy(context->texture);
		context->texture = gs_texture_open_shared((uint32_t)(uintptr_t)context->dxHandle);
		obs_leave_graphics();
		if (!context->texture) {
			warn("gs_texture_open_shared failed for sender %s", context->senderName);
			return;
		}
		context->initialized = true;
	}
}

static void win_spout_source_deinit(void *data)
{
	struct spout_source *context = (struct spout_source *)data;
	context->initialized = false;
	if (context->texture) {
		obs_enter_graphics();
		gs_texture_destroy(context->texture);
		obs_leave_graphics();
		context->texture = NULL;
	}
}

static void win_spout_source_update(void *data, obs_data_t *settings)
{
	struct spout_source *context = (struct spout_source *)data;
	bool was_initialized = context->initialized;

	if (was_initialized)
		win_spout_source_deinit(data);

	const char *selectedSender = obs_data_get_string(settings, SPOUT_SENDER_LIST);

	if (!selectedSender || strcmp(selectedSender, USE_FIRST_AVAILABLE_SENDER) == 0) {
		context->useFirstSender = true;
		context->senderName[0] = 0;
	} else {
		context->useFirstSender = false;
		memset(context->senderName, 0, 256);
		strncpy(context->senderName, selectedSender, 255);
	}

	long long selectedSpeed = obs_data_get_int(settings, SPOUT_TICK_SPEED_LIMIT);
	context->tick_speed_limit = selectedSpeed > 0 ? (ULONGLONG)selectedSpeed : 100;

	long long compositeMode = obs_data_get_int(settings, SPOUT_COMPOSITE_MODE);
	context->composite_mode = (ULONGLONG)compositeMode;

	dsh_load_sidecar_config(context);

	if (was_initialized) {
		win_spout_source_init(data, true);
	}
}

static const char *win_spout_source_get_name(void *unused)
{
	UNUSED_PARAMETER(unused);
	return obs_module_text("sourcename");
}

static void *win_spout_source_create(obs_data_t *settings, obs_source_t *source)
{
	struct spout_source *context = (struct spout_source *)bzalloc(sizeof(struct spout_source));
	info("initialising spout source");
	context->spout_receiver_ptr = GetSpout();
	context->source = source;
	context->useFirstSender = true;
	context->initialized = false;
	context->tick_speed_limit = 100;
	context->composite_mode = COMPOSITE_MODE_DEFAULT;
	context->spout_status = 1;
	context->render_status = 1;
	context->tick_status = 1;
	context->texture = NULL;
	context->dxHandle = NULL;
	context->width = context->height = 100;

	if (context->spout_receiver_ptr == NULL) {
		blog(LOG_ERROR, LOG_TAG " GetSpout() returned NULL");
	} else {
		blog(LOG_INFO, LOG_TAG " GetSpout() ok");
	}

	win_spout_source_update(context, settings);
	return context;
}

static void win_spout_source_destroy(void *data)
{
	struct spout_source *context = (struct spout_source *)data;

	win_spout_source_deinit(data);

	if (context->spout_receiver_ptr != NULL) {
		context->spout_receiver_ptr->Release();
		context->spout_receiver_ptr = nullptr;
	}

	bfree(context);
}

static void win_spout_source_defaults(obs_data_t *settings)
{
	obs_data_set_default_string(settings, SPOUT_SENDER_LIST, USE_FIRST_AVAILABLE_SENDER);
	obs_data_set_default_int(settings, SPOUT_TICK_SPEED_LIMIT, 100);
	obs_data_set_default_int(settings, SPOUT_COMPOSITE_MODE, COMPOSITE_MODE_DEFAULT);
}

static void win_spout_source_show(void *data)
{
	win_spout_source_init(data, true);
}

static void win_spout_source_hide(void *data)
{
	win_spout_source_deinit(data);
}

static uint32_t win_spout_source_getwidth(void *data)
{
	struct spout_source *context = (struct spout_source *)data;
	return context->width;
}

static uint32_t win_spout_source_getheight(void *data)
{
	struct spout_source *context = (struct spout_source *)data;
	return context->height;
}

static void win_spout_source_render(void *data, gs_effect_t *effect)
{
	struct spout_source *context = (struct spout_source *)data;

	ULONGLONG now = GetTickCount64();
	if (now - context->last_config_check >= SIDECAR_CONFIG_POLL_MS) {
		context->last_config_check = now;
		bool was_initialized = context->initialized;
		if (dsh_load_sidecar_config(context) && was_initialized) {
			win_spout_source_deinit(data);
			win_spout_source_init(data, true);
			return;
		}
	}

	if (!context->initialized) {
		if (context->render_status != -1) {
			debug("uninit'd");
			context->render_status = -1;
		}
		return;
	}

	if (!context->texture) {
		if (context->render_status != -2) {
			debug("no texture");
			context->render_status = -2;
		}
		return;
	}

	if (context->render_status != 0) {
		info("rendering texture");
		context->render_status = 0;
	}

	switch (context->composite_mode) {
	case COMPOSITE_MODE_OPAQUE:
		effect = obs_get_base_effect(OBS_EFFECT_OPAQUE);
		break;
	case COMPOSITE_MODE_ALPHA:
		effect = obs_get_base_effect(OBS_EFFECT_PREMULTIPLIED_ALPHA);
		break;
	case COMPOSITE_MODE_PREMULTIPLIED:
		effect = obs_get_base_effect(OBS_EFFECT_DEFAULT);
		gs_blend_state_push();
		gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
		break;
	case COMPOSITE_MODE_DEFAULT:
		effect = obs_get_base_effect(OBS_EFFECT_DEFAULT);
		break;
	default:
		effect = obs_get_base_effect(OBS_EFFECT_OPAQUE);
		break;
	}

	while (gs_effect_loop(effect, "Draw")) {
		obs_source_draw(context->texture, 0, 0, 0, 0, false);
	}

	if (context->composite_mode == COMPOSITE_MODE_PREMULTIPLIED) {
		gs_blend_state_pop();
	}
}

static bool win_spout_sender_has_changed(struct spout_source *context)
{
	DWORD oldFormat = context->dxFormat;
	int oldWidth = context->width;
	int oldHeight = context->height;

	if (!context->spout_receiver_ptr) {
		return true;
	}
	if (!win_spout_source_store_sender_info(context)) {
		return true;
	}
	if (context->width != oldWidth || context->height != oldHeight || oldFormat != context->dxFormat) {
		return true;
	}
	return false;
}

static void win_spout_source_tick(void *data, float seconds)
{
	UNUSED_PARAMETER(seconds);

	struct spout_source *context = (struct spout_source *)data;

	if (!context->initialized) {
		if (context->tick_status != -2) {
			context->tick_status = -2;
		}
		win_spout_source_init(data);
		return;
	}

	if (win_spout_sender_has_changed(context)) {
		if (context->tick_status != -1) {
			info("Sender %s has changed / gone away. Resetting", context->senderName);
			context->tick_status = -1;
		}
		context->initialized = false;
		win_spout_source_deinit(data);
		win_spout_source_init(data);
		return;
	}
	if (context->tick_status != 0) {
		context->tick_status = 0;
	}
}

static void fill_senders(SPOUTHANDLE spoutptr, obs_property_t *list)
{
	obs_property_list_clear(list);
	obs_property_list_add_string(list, obs_module_text("usefirstavailablesender"), USE_FIRST_AVAILABLE_SENDER);

	if (!spoutptr)
		return;

	int totalSenders = spoutptr->GetSenderCount();
	if (totalSenders == 0)
		return;

	for (int index = 0; index < totalSenders; index++) {
		char senderName[256];
		senderName[0] = 0;
		spoutptr->GetSender(index, senderName);
		if (senderName[0])
			obs_property_list_add_string(list, senderName, senderName);
	}
}

static obs_properties_t *win_spout_properties(void *data)
{
	struct spout_source *context = (struct spout_source *)data;

	obs_properties_t *props = obs_properties_create();

	obs_property_t *sender_list = obs_properties_add_list(props, SPOUT_SENDER_LIST,
							      obs_module_text("SpoutSenders"),
							      OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_STRING);
	if (context)
		fill_senders(context->spout_receiver_ptr, sender_list);

	obs_property_t *composite_mode_list = obs_properties_add_list(
		props, SPOUT_COMPOSITE_MODE, obs_module_text("compositemode"), OBS_COMBO_TYPE_LIST,
		OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(composite_mode_list, obs_module_text("compositemodeopaque"),
				  COMPOSITE_MODE_OPAQUE);
	obs_property_list_add_int(composite_mode_list, obs_module_text("compositemodealpha"),
				  COMPOSITE_MODE_ALPHA);
	obs_property_list_add_int(composite_mode_list, obs_module_text("compositemodedefault"),
				  COMPOSITE_MODE_DEFAULT);
	obs_property_list_add_int(composite_mode_list, obs_module_text("compositemodepremultiplied"),
				  COMPOSITE_MODE_PREMULTIPLIED);

	obs_property_t *tick_speed_limit_list = obs_properties_add_list(
		props, SPOUT_TICK_SPEED_LIMIT, obs_module_text("tickspeedlimit"), OBS_COMBO_TYPE_LIST,
		OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(tick_speed_limit_list, obs_module_text("tickspeedcrazy"), 1);
	obs_property_list_add_int(tick_speed_limit_list, obs_module_text("tickspeedfast"), 100);
	obs_property_list_add_int(tick_speed_limit_list, obs_module_text("tickspeednormal"), 500);
	obs_property_list_add_int(tick_speed_limit_list, obs_module_text("tickspeedslow"), 1000);

	return props;
}

static struct obs_source_info create_spout_source_info()
{
	struct obs_source_info info = {};
	info.id = "spout_capture";
	info.type = OBS_SOURCE_TYPE_INPUT;
	info.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW;
	info.get_name = win_spout_source_get_name;
	info.create = win_spout_source_create;
	info.destroy = win_spout_source_destroy;
	info.update = win_spout_source_update;
	info.get_defaults = win_spout_source_defaults;
	info.show = win_spout_source_show;
	info.hide = win_spout_source_hide;
	info.get_width = win_spout_source_getwidth;
	info.get_height = win_spout_source_getheight;
	info.video_render = win_spout_source_render;
	info.video_tick = win_spout_source_tick;
	info.get_properties = win_spout_properties;
	return info;
}

static struct obs_source_info spout_source_info;

bool obs_module_load(void)
{
	spout_source_info = create_spout_source_info();
	obs_register_source(&spout_source_info);
	blog(LOG_INFO, LOG_TAG " loaded: registered source spout_capture");
	return true;
}

void obs_module_unload()
{
	blog(LOG_INFO, LOG_TAG " unloaded");
}

const char *obs_module_name()
{
	return "dsh-spout2";
}

const char *obs_module_description()
{
	return "Spout2 capture source for Bilibili Livehime (Qt-free)";
}
