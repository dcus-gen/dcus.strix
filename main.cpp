#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <iostream>
#include <fstream>
#include <thread>
#include <string>
#include <random>
#include <ctime>
#include <winhttp.h>
#include <sstream>
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <cmath>
#include <mutex>
#include <streambuf>
#include <filesystem>
#include <functional>
#include <utility>

#include <shellapi.h>

#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "shell32.lib")

#include "resource.h"

#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "imgui/imgui_impl_dx11.h"
#include "imgui/imgui_impl_win32.h"

#include "inc/dependencies/json.hpp"

#include "inc/snowflake/Snowflake.hpp"

#include "inc/Renderer.hpp"
#include "inc/rbx.hpp"
#include "inc/utils.hpp"

#include "inc/offsets.hpp"

using json = nlohmann::json;

#define SNOW_LIMIT 90

std::vector<RBX::Instance> playersList;
std::vector<std::string> aimbotLockPartsR6{ "Head", "Torso", "Left Arm", "Right Arm", "Left Leg", "Right Leg" };
std::vector<std::string> aimbotLockPartsR15{ "Head", "UpperTorso", "LeftUpperArm", "RightUpperArm", "LeftUpperLeg", "RightUpperLeg" };
std::vector<std::string> tracerTypes{ "Mouse", "Corner", "Top", "Bottom" };
std::vector<std::string> espTypes{ "Square", "Skeleton", "Corners" };

std::vector<Snowflake::Snowflake> snow;
ImColor featureBGColor = ImColor(12, 12, 12, 255);
ImColor glowColor = ImColor(1.00f, 0.35f, 0.55f, 0.90f);

static inline ImU32 ACol(int a = 255)
{
	return ImGui::ColorConvertFloat4ToU32(ImVec4(glowColor.Value.x, glowColor.Value.y, glowColor.Value.z, a / 255.0f));
}
static inline ImU32 AColShift(float lightenOrDarken, int a = 255)
{
	float r = ImClamp(glowColor.Value.x + lightenOrDarken, 0.0f, 1.0f);
	float g = ImClamp(glowColor.Value.y + lightenOrDarken, 0.0f, 1.0f);
	float b = ImClamp(glowColor.Value.z + lightenOrDarken, 0.0f, 1.0f);
	return ImGui::ColorConvertFloat4ToU32(ImVec4(r, g, b, a / 255.0f));
}
static inline ImU32 AColMix(float t, ImU32 other, int a = 255)
{
	ImVec4 o = ImGui::ColorConvertU32ToFloat4(other);
	float r = ImLerp(glowColor.Value.x, o.x, t);
	float g = ImLerp(glowColor.Value.y, o.y, t);
	float b = ImLerp(glowColor.Value.z, o.z, t);
	return ImGui::ColorConvertFloat4ToU32(ImVec4(r, g, b, a / 255.0f));
}

// Animation & Key Helper
std::map<ImGuiID, float> animations;
static inline float Anim(ImGuiID id, bool active, float speed = 10.0f) {
	auto it = animations.find(id);
	if (it == animations.end()) animations[id] = 0.0f;
	float target = active ? 1.0f : 0.0f;
	animations[id] = ImLerp(animations[id], target, ImGui::GetIO().DeltaTime * speed);
	return animations[id];
}

static std::string GetKeyName(int k) {
	if (k == 0) return "NONE";
	if (k == 1) return "MB1";
	if (k == 2) return "MB2";
	if (k == 4) return "MB3";
	if (k >= 112 && k <= 123) return "F" + std::to_string(k - 111);
	if (k == 160 || k == 161) return "SHIFT";
	if (k == 162 || k == 163) return "CTRL";
	if (k == 164 || k == 165) return "ALT";
	if (k == 32) return "SPACE";
	if (k >= 65 && k <= 90) return std::string(1, (char)k);
	return "K" + std::to_string(k);
}

namespace Settings
{
	bool imguiVisible{ true };
	bool mainMenuVisible{ true };
	bool explorerWinVisible{ false };
	bool keybindListVisible{ false };
	int toggleGuiKey{ 115 };
	std::string currentTab{ "Aiming" };

	ImVec4 themeAccent{ 1.00f, 0.35f, 0.55f, 0.90f };
	ImVec4 themeBgTop{ 0.06f, 0.06f, 0.07f, 0.988f };
	ImVec4 themeBgBot{ 0.03f, 0.03f, 0.035f, 0.988f };
	ImVec4 themeText { 0.90f, 0.90f, 0.92f, 1.0f };
	ImVec4 themeSubText{ 0.50f, 0.50f, 0.55f, 1.0f };

	bool aimbotEnabled{ false };
	bool aimbotFOVEnabled{ false };
	bool aimbotPredictionEnabled{ false };
	bool aimbotStickyAim{ false };
	float aimbotFOVRadius{ 100.0f };
	float aimbotStrenght{ 0.2f };
	float aimbotPredictionX{ 10.0f };
	float aimbotPredictionY{ 10.0f };
	std::string aimbotLockPart{ "Torso" };
	int aimbotKey{ 2 };
	ImVec4 aimbotFovColor{ 0.713f, 0.635f, 1.0f, 1.0f };
	bool aimbotFOVFilled{ false };
	bool aimbotFOVGradient{ false };
	bool aimbotFOVGradientRotate{ false };
	bool aimbotFOVAutoRotate{ false };
	float aimbotFOVSpeed{ 1.0f };
	float aimbotFOVRotation{ 0.0f };
	std::string aimbotMode{ "Hold" };
	bool aimbotToggled{ false };

	bool silentAimEnabled{ false };
	float silentAimFOVRadius{ 500.0f };
	std::string silentAimLockPart{ "Torso" };

	bool triggerbotEnabled{ false };
	bool triggerbotIndicateClicking{ false };
	float triggerbotDetectionRadius{ 20.0f };
	std::string triggerbotTriggerPart{ "Torso" };
	int triggerbotKey{ 0 };

	bool espEnabled{ false };
	bool espFilled{ false };
	bool espGradient{ true };           // semi-transparent gradient fill
	bool espGradientRotate{ true };     // rotate gradient
	float espGradientSpeed{ 2.0f };     // rotation speed
	bool espAutoRotate{ true };        // automatically rotate
	float espRotation{ 0.0f };          // current rotation state
	bool espShowDistance{ false };
	bool espShowName{ false };
	bool espShowHealth{ false };
	bool espIgnoreDeadPlrs{ true };
	int espDistance{ 0 };
	std::string espType{ "Square" };
	ImVec4 espColor{ 0.713f, 0.635f, 1.0f, 1.0f };

	// ESP element offsets, configured by dragging in ESP Preview.
	// Stored as relative offset from the default anchor for each element.
	ImVec2 espNameOffset    { 0.0f, 0.0f }; // default: above box top, centered
	ImVec2 espDistOffset    { 0.0f, 0.0f }; // default: below box bottom, centered
	ImVec2 espHealthOffset  { 0.0f, 0.0f }; // default: left of box, vertical bar
	bool tracersEnabled{ false };
	std::string tracerType{ "Mouse" };
	ImVec4 tracerColor{ 1.0f, 1.0f, 1.0f, 1.0f };

	char configFileName[30]{};
	char themeFileName[30]{};
	bool streamproofEnabled{ false };
	bool rbxWindowNeedsToBeSelected{ true };
	int mainLoopDelay{ 1 };

	bool noclipEnabled{ false };
	bool flyEnabled{ false };
	int flyKey{ 0 };
	bool flyKeyToggled{ false };
	bool orbitEnabled{ false };
	int walkSpeedSet{};
	int jumpPowerSet{};
	char othersRobloxPlr[30]{};
	RBX::Vector3 othersTeleportPos{};

	int gamblingSlotsNumber1{ 0 };
	int gamblingSlotsNumber2{ 0 };
	int gamblingSlotsNumber3{ 0 };

	bool espPreviewOpened{ false };

	// Whitelist
	std::vector<std::string> whitelistPlayers;
	std::string selectedWhitelistPlayer;
	bool whitelistIgnoreAimbot{ false };
	bool whitelistIgnoreTriggerbot{ false };
	bool whitelistIgnoreESP{ false };

	// Licence
	bool licenceValidated{ false };
	char licenceKeyInput[64]{};

	// UI Extras
	std::string activeListPosition{ "Top Center" };
	float animationSpeed{ 10.0f };
	std::string overlayEffect{ "None" };

	// Game Mode
	std::string gameMode{ "Universal" };
}

inline void SaveDcusSettings()
{
	try {
		nlohmann::json j;
		j["toggleGuiKey"] = Settings::toggleGuiKey;
		auto v4 = [](const ImVec4& c) { return nlohmann::json{ c.x, c.y, c.z, c.w }; };
		j["accent"]   = v4(Settings::themeAccent);
		j["bgTop"]    = v4(Settings::themeBgTop);
		j["bgBot"]    = v4(Settings::themeBgBot);
		j["text"]     = v4(Settings::themeText);
		j["subText"]  = v4(Settings::themeSubText);
		j["gameMode"] = Settings::gameMode;
		std::ofstream o("DcusSettings.json");
		if (o.is_open()) { o << j.dump(2); o.close(); }
	} catch (...) {}
}
inline void LoadDcusSettings()
{
	try {
		std::ifstream i("DcusSettings.json");
		if (!i.is_open()) return;
		nlohmann::json j; i >> j; i.close();
		if (j.contains("toggleGuiKey")) Settings::toggleGuiKey = j["toggleGuiKey"].get<int>();
		auto load4 = [&](const char* k, ImVec4& dst) {
			if (j.contains(k) && j[k].is_array() && j[k].size() == 4) {
				dst.x = j[k][0]; dst.y = j[k][1]; dst.z = j[k][2]; dst.w = j[k][3];
			}
		};
		load4("accent",  Settings::themeAccent);
		load4("bgTop",   Settings::themeBgTop);
		load4("bgBot",   Settings::themeBgBot);
		load4("text",    Settings::themeText);
		load4("subText", Settings::themeSubText);
		if (j.contains("gameMode") && j["gameMode"].is_string()) Settings::gameMode = j["gameMode"].get<std::string>();
		glowColor = ImColor(Settings::themeAccent.x, Settings::themeAccent.y, Settings::themeAccent.z, Settings::themeAccent.w);
	} catch (...) {}
}

inline nlohmann::json V4(const ImVec4& c) { return nlohmann::json{ c.x, c.y, c.z, c.w }; }
inline nlohmann::json V2(const ImVec2& c) { return nlohmann::json{ c.x, c.y }; }
inline bool Read4(const nlohmann::json& j, const char* k, ImVec4& v) {
	if (!j.contains(k) || !j[k].is_array() || j[k].size() < 4) return false;
	v.x = j[k][0]; v.y = j[k][1]; v.z = j[k][2]; v.w = j[k][3]; return true;
}
inline bool Read2(const nlohmann::json& j, const char* k, ImVec2& v) {
	if (!j.contains(k) || !j[k].is_array() || j[k].size() < 2) return false;
	v.x = j[k][0]; v.y = j[k][1]; return true;
}

inline bool SaveFullConfig(const std::string& name)
{
	try {
		nlohmann::json j;

		auto& aim = j["aimbot"];
		aim["enabled"]            = Settings::aimbotEnabled;
		aim["fovEnabled"]         = Settings::aimbotFOVEnabled;
		aim["predictionEnabled"]  = Settings::aimbotPredictionEnabled;
		aim["stickyAim"]          = Settings::aimbotStickyAim;
		aim["FOVradius"]          = Settings::aimbotFOVRadius;
		aim["strenght"]           = Settings::aimbotStrenght;
		aim["predictionX"]        = Settings::aimbotPredictionX;
		aim["predictionY"]        = Settings::aimbotPredictionY;
		aim["lockPart"]           = Settings::aimbotLockPart;
		aim["key"]                = Settings::aimbotKey;
		aim["fovColor"]           = V4(Settings::aimbotFovColor);
		aim["fovFilled"]          = Settings::aimbotFOVFilled;
		aim["fovGradient"]        = Settings::aimbotFOVGradient;
		aim["fovGradientRotate"]  = Settings::aimbotFOVGradientRotate;
		aim["fovAutoRotate"]      = Settings::aimbotFOVAutoRotate;
		aim["fovSpeed"]           = Settings::aimbotFOVSpeed;

		auto& sil = j["silentAim"];
		sil["enabled"]   = Settings::silentAimEnabled;
		sil["FOVradius"] = Settings::silentAimFOVRadius;
		sil["lockPart"]  = Settings::silentAimLockPart;

		auto& trig = j["triggerbot"];
		trig["enabled"]         = Settings::triggerbotEnabled;
		trig["indicateClick"]   = Settings::triggerbotIndicateClicking;
		trig["detectionRadius"] = Settings::triggerbotDetectionRadius;
		trig["triggerPart"]     = Settings::triggerbotTriggerPart;
		trig["key"]             = Settings::triggerbotKey;

		auto& esp = j["esp"];
		esp["enabled"]        = Settings::espEnabled;
		esp["filled"]         = Settings::espFilled;
		esp["gradient"]       = Settings::espGradient;
		esp["gradientRotate"] = Settings::espGradientRotate;
		esp["gradientSpeed"]  = Settings::espGradientSpeed;
		esp["autoRotate"]     = Settings::espAutoRotate;
		esp["showDistance"]   = Settings::espShowDistance;
		esp["showName"]       = Settings::espShowName;
		esp["showHealth"]     = Settings::espShowHealth;
		esp["ignoreDead"]     = Settings::espIgnoreDeadPlrs;
		esp["distance"]       = Settings::espDistance;
		esp["type"]           = Settings::espType;
		esp["color"]          = V4(Settings::espColor);
		esp["nameOffset"]     = V2(Settings::espNameOffset);
		esp["distOffset"]     = V2(Settings::espDistOffset);
		esp["healthOffset"]   = V2(Settings::espHealthOffset);

		auto& tr = j["tracers"];
		tr["enabled"] = Settings::tracersEnabled;
		tr["type"]    = Settings::tracerType;
		tr["color"]   = V4(Settings::tracerColor);

		auto& wl = j["whitelist"];
		wl["ignoreAimbot"]     = Settings::whitelistIgnoreAimbot;
		wl["ignoreTriggerbot"] = Settings::whitelistIgnoreTriggerbot;
		wl["ignoreESP"]        = Settings::whitelistIgnoreESP;
		wl["players"]          = Settings::whitelistPlayers;

		auto& misc = j["misc"];
		misc["streamproof"]             = Settings::streamproofEnabled;
		misc["rbxWindowNeedsSelected"]  = Settings::rbxWindowNeedsToBeSelected;
		misc["mainLoopDelay"]           = Settings::mainLoopDelay;
		misc["noclip"]                  = Settings::noclipEnabled;
		misc["fly"]                     = Settings::flyEnabled;
		misc["flyKey"]                  = Settings::flyKey;
		misc["flyKeyToggled"]           = Settings::flyKeyToggled;
		misc["walkSpeedSet"]            = Settings::walkSpeedSet;
		misc["jumpPowerSet"]            = Settings::jumpPowerSet;

		std::ofstream o(name + ".json");
		if (!o.is_open()) return false;
		o << j.dump(4);
		o.close();
		return true;
	} catch (...) { return false; }
}

inline bool LoadFullConfig(const std::string& name)
{
	try {
		std::ifstream i(name + ".json");
		if (!i.is_open()) return false;
		nlohmann::json j; i >> j; i.close();

		if (j.contains("aimbot")) {
			const auto& a = j["aimbot"];
			Settings::aimbotEnabled            = a.value("enabled",           Settings::aimbotEnabled);
			Settings::aimbotFOVEnabled         = a.value("fovEnabled",        Settings::aimbotFOVEnabled);
			Settings::aimbotPredictionEnabled  = a.value("predictionEnabled", Settings::aimbotPredictionEnabled);
			Settings::aimbotStickyAim          = a.value("stickyAim",         Settings::aimbotStickyAim);
			Settings::aimbotFOVRadius          = a.value("FOVradius",         Settings::aimbotFOVRadius);
			Settings::aimbotStrenght           = a.value("strenght",          Settings::aimbotStrenght);
			Settings::aimbotPredictionX        = a.value("predictionX",       Settings::aimbotPredictionX);
			Settings::aimbotPredictionY        = a.value("predictionY",       Settings::aimbotPredictionY);
			Settings::aimbotLockPart           = a.value("lockPart",          Settings::aimbotLockPart);
			Settings::aimbotKey                = a.value("key",               Settings::aimbotKey);
			Read4(a, "fovColor", Settings::aimbotFovColor);
			Settings::aimbotFOVFilled          = a.value("fovFilled",         Settings::aimbotFOVFilled);
			Settings::aimbotFOVGradient        = a.value("fovGradient",       Settings::aimbotFOVGradient);
			Settings::aimbotFOVGradientRotate  = a.value("fovGradientRotate", Settings::aimbotFOVGradientRotate);
			Settings::aimbotFOVAutoRotate      = a.value("fovAutoRotate",     Settings::aimbotFOVAutoRotate);
			Settings::aimbotFOVSpeed           = a.value("fovSpeed",          Settings::aimbotFOVSpeed);
		}

		if (j.contains("silentAim")) {
			const auto& s = j["silentAim"];
			Settings::silentAimEnabled   = s.value("enabled",   Settings::silentAimEnabled);
			Settings::silentAimFOVRadius = s.value("FOVradius", Settings::silentAimFOVRadius);
			Settings::silentAimLockPart  = s.value("lockPart",  Settings::silentAimLockPart);
		}

		if (j.contains("triggerbot")) {
			const auto& t = j["triggerbot"];
			Settings::triggerbotEnabled          = t.value("enabled",         Settings::triggerbotEnabled);
			Settings::triggerbotIndicateClicking = t.value("indicateClick",   Settings::triggerbotIndicateClicking);
			Settings::triggerbotDetectionRadius  = t.value("detectionRadius", Settings::triggerbotDetectionRadius);
			Settings::triggerbotTriggerPart      = t.value("triggerPart",     Settings::triggerbotTriggerPart);
			Settings::triggerbotKey              = t.value("key",             Settings::triggerbotKey);
		}

		if (j.contains("esp")) {
			const auto& e = j["esp"];
			Settings::espEnabled        = e.value("enabled",        Settings::espEnabled);
			Settings::espFilled         = e.value("filled",         Settings::espFilled);
			Settings::espGradient       = e.value("gradient",       Settings::espGradient);
			Settings::espGradientRotate = e.value("gradientRotate", Settings::espGradientRotate);
			Settings::espGradientSpeed  = e.value("gradientSpeed",  Settings::espGradientSpeed);
			Settings::espAutoRotate     = e.value("autoRotate",     Settings::espAutoRotate);
			Settings::espShowDistance   = e.value("showDistance",   Settings::espShowDistance);
			Settings::espShowName       = e.value("showName",       Settings::espShowName);
			Settings::espShowHealth     = e.value("showHealth",     Settings::espShowHealth);
			Settings::espIgnoreDeadPlrs = e.value("ignoreDead",     Settings::espIgnoreDeadPlrs);
			Settings::espDistance       = e.value("distance",       Settings::espDistance);
			Settings::espType           = e.value("type",           Settings::espType);
			Read4(e, "color",        Settings::espColor);
			Read2(e, "nameOffset",   Settings::espNameOffset);
			Read2(e, "distOffset",   Settings::espDistOffset);
			Read2(e, "healthOffset", Settings::espHealthOffset);
		}

		if (j.contains("tracers")) {
			const auto& t = j["tracers"];
			Settings::tracersEnabled = t.value("enabled", Settings::tracersEnabled);
			Settings::tracerType     = t.value("type",    Settings::tracerType);
			Read4(t, "color", Settings::tracerColor);
		}

		if (j.contains("whitelist")) {
			const auto& w = j["whitelist"];
			Settings::whitelistIgnoreAimbot     = w.value("ignoreAimbot",     Settings::whitelistIgnoreAimbot);
			Settings::whitelistIgnoreTriggerbot = w.value("ignoreTriggerbot", Settings::whitelistIgnoreTriggerbot);
			Settings::whitelistIgnoreESP        = w.value("ignoreESP",        Settings::whitelistIgnoreESP);
			if (w.contains("players") && w["players"].is_array())
				Settings::whitelistPlayers = w["players"].get<std::vector<std::string>>();
		}

		if (j.contains("misc")) {
			const auto& m = j["misc"];
			Settings::streamproofEnabled         = m.value("streamproof",            Settings::streamproofEnabled);
			Settings::rbxWindowNeedsToBeSelected = m.value("rbxWindowNeedsSelected", Settings::rbxWindowNeedsToBeSelected);
			Settings::mainLoopDelay              = m.value("mainLoopDelay",          Settings::mainLoopDelay);
			Settings::noclipEnabled              = m.value("noclip",                 Settings::noclipEnabled);
			Settings::flyEnabled                 = m.value("fly",                    Settings::flyEnabled);
			Settings::flyKey                     = m.value("flyKey",                 Settings::flyKey);
			Settings::flyKeyToggled              = m.value("flyKeyToggled",          Settings::flyKeyToggled);
			Settings::walkSpeedSet               = m.value("walkSpeedSet",           Settings::walkSpeedSet);
			Settings::jumpPowerSet               = m.value("jumpPowerSet",           Settings::jumpPowerSet);
		}

		return true;
	} catch (...) { return false; }
}

float loadingTimer = 0.0f;
bool isLoadingScreen = true;

// Licence overlay
bool licenceEntryVisible = true;
bool licenceFadeOut = false;
float licenceFadeTimer = 0.0f;
float licenceTextAnim = 0.0f;

// Game selector
bool gameSelectorVisible = true;
float gameSelectorAnim = 0.0f;

bool IsPlayerWhitelisted(const std::string& name)
{
	for (const auto& w : Settings::whitelistPlayers)
	{
		if (w == name) return true;
	}
	return false;
}

std::string HttpGet(const std::wstring& url, const std::wstring& path)
{
	std::string result;
	HINTERNET hSession = WinHttpOpen(L"DcusExternal/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
	if (!hSession) return result;

	HINTERNET hConnect = WinHttpConnect(hSession, url.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0);
	if (!hConnect) { WinHttpCloseHandle(hSession); return result; }

	HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", path.c_str(), NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
	if (!hRequest) { WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession); return result; }

	BOOL bResults = WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
	if (bResults) bResults = WinHttpReceiveResponse(hRequest, NULL);

	if (bResults)
	{
		DWORD dwSize = 0;
		do
		{
			DWORD dwDownloaded = 0;
			WinHttpQueryDataAvailable(hRequest, &dwSize);
			if (dwSize == 0) break;
			char* outBuffer = new char[dwSize + 1];
			ZeroMemory(outBuffer, dwSize + 1);
			WinHttpReadData(hRequest, (LPVOID)outBuffer, dwSize, &dwDownloaded);
			result.append(outBuffer, dwDownloaded);
			delete[] outBuffer;
		} while (dwSize > 0);
	}

	WinHttpCloseHandle(hRequest);
	WinHttpCloseHandle(hConnect);
	WinHttpCloseHandle(hSession);
	return result;
}

bool ValidateLicence(const std::string& key)
{
	if (key.empty()) return false;

	// Check local file first
	std::ifstream licFile("Licence.txt");
	if (licFile.is_open())
	{
		std::string line;
		while (std::getline(licFile, line))
		{
			if (line.find(key) != std::string::npos)
			{
				licFile.close();
				return true;
			}
		}
		licFile.close();
	}

	// Check remote
	std::string remoteData = HttpGet(L"dcus.pro", L"/Dcus/Key.licence");
	std::istringstream iss(remoteData);
	std::string line;
	while (std::getline(iss, line))
	{
		if (line.find(key) != std::string::npos)
			return true;
	}
	return false;
}

bool CheckLicenceOnStartup()
{
	// Check file existence and first line
	std::ifstream licFile("Licence.txt");
	if (licFile.is_open())
	{
		std::string line;
		if (std::getline(licFile, line))
		{
			licFile.close();
			if (ValidateLicence(line))
			{
				strncpy_s(Settings::licenceKeyInput, sizeof(Settings::licenceKeyInput), line.c_str(), _TRUNCATE);
				return true;
			}
		}
		licFile.close();
	}
	return false;
}

namespace BootLog
{
	std::mutex g_mtx;
	std::vector<std::string> g_lines;
	std::string g_pending;
	std::streambuf* g_prevCout = nullptr;
	std::streambuf* g_prevWcout = nullptr;

	class Sink : public std::streambuf
	{
	protected:
		int overflow(int c) override
		{
			if (c == EOF) return !EOF;
			char ch = (char)c;
			std::lock_guard<std::mutex> lg(g_mtx);
			if (g_prevCout) g_prevCout->sputc(ch);
			if (ch == '\n') { g_lines.push_back(g_pending); g_pending.clear(); }
			else if (ch != '\r') { g_pending.push_back(ch); }
			if (g_lines.size() > 400) g_lines.erase(g_lines.begin(), g_lines.begin() + 100);
			return c;
		}
		std::streamsize xsputn(const char* s, std::streamsize n) override
		{
			if (g_prevCout) g_prevCout->sputn(s, n);
			for (std::streamsize i = 0; i < n; ++i) overflow((unsigned char)s[i]);
			return n;
		}
	};

	Sink g_sink;

	void install()
	{
		g_prevCout = std::cout.rdbuf(&g_sink);
	}

	std::vector<std::string> snapshot()
	{
		std::lock_guard<std::mutex> lg(g_mtx);
		return g_lines;
	}
}


int main()
{
	AllocConsole();
	FILE* dummy;
	freopen_s(&dummy, "CONOUT$", "w", stdout);
	freopen_s(&dummy, "CONIN$", "r", stdin);
	freopen_s(&dummy, "CONOUT$", "w", stderr);

	std::cout << R"(
     _
  __| | ___ _   _ ___   _ __  _ __ ___
 / _` |/ __| | | / __| | '_ \| '__/ _ \
| (_| | (__| |_| \__ \_| |_) | | | (_) |
 \__,_|\___|\__,_|___(_) .__/|_|  \___/
                       |_|
)" << std::endl;
	std::cout << "[LOADING] Dcus Strix initializing..." << std::endl;

	BootLog::install();
	LoadDcusSettings();

	Renderer renderer;
	renderer.Init();

	std::cout << "[BOOT] Dcus External Engine starting..." << std::endl;
	std::cout << "[BOOT] build: v0.7 (x64)" << std::endl;
	for (int i = 0; i < 6; ++i) { Sleep(25); }

	std::cout << "[BOOT] Fetching offsets from rbxoffsets.xyz ..." << std::endl;
	Offsets::fetchOffsets();
	std::cout << "[OK]   Offset table ready" << std::endl;

	int attachTicks = 0;
	std::cout << "[BOOT] Waiting for RobloxPlayerBeta.exe ..." << std::endl;
	while (!RBX::Memory::attach())
	{
		Sleep(150);
		++attachTicks;
	}
	std::cout << "[OK]   Attached to Roblox process." << std::endl;

	void* baseAddr = RBX::Memory::getRobloxBaseAddr();
	void* dataModelAddr = RBX::getDataModel();
	RBX::Instance dataModelTmp{ dataModelAddr };
	RBX::Instance workspaceTmp{ dataModelTmp.findFirstChild("Workspace") };

	if (workspaceTmp.address == nullptr)
	{
		std::cout << "[BOOT] Waiting for game to load (Workspace not found)..." << std::endl;
		int wsTicks = 0;
		while (workspaceTmp.address == nullptr)
		{
			dataModelAddr = RBX::getDataModel();
			dataModelTmp = RBX::Instance{ dataModelAddr };
			workspaceTmp = dataModelTmp.findFirstChild("Workspace");
			if ((wsTicks % 20) == 0)
				std::cout << "[DEBUG] Polling DataModel=0x" << std::hex << dataModelAddr
				          << " Workspace=0x" << workspaceTmp.address << std::dec << std::endl;
			Sleep(150);
			++wsTicks;
		}
		std::cout << "[OK]   Game loaded." << std::endl;
	}

	for (int i = 0; i < 10; ++i) { Sleep(16); }

	json settingsJ;

	if (!std::filesystem::exists("settings.json"))
	{
		std::ofstream oF("settings.json");

		json s;
		s["theme"] = "default";
		s["gameMode"] = "Universal";

		oF << s.dump(4);

		oF.close();
	}

	if (!std::filesystem::exists("themes/"))
	{
		std::filesystem::create_directory("themes");
	}

	std::ifstream settingsIF("settings.json");
	std::string settingsContents((std::istreambuf_iterator<char>(settingsIF)), std::istreambuf_iterator<char>());

	settingsJ = json::parse(settingsContents);

	if (settingsJ.contains("gameMode") && settingsJ["gameMode"].is_string())
		Settings::gameMode = settingsJ["gameMode"].get<std::string>();

	bool debugMode = false;
	if (settingsJ.contains("debug") && settingsJ["debug"].is_boolean())
		debugMode = settingsJ["debug"].get<bool>();
	if (debugMode)
	{
		std::cout << "[DEBUG] settings.json debug=true detected." << std::endl;
		std::cout << "[DEBUG] Workspace Address:   0x" << std::hex << workspaceTmp.address << std::dec << std::endl;
		std::cout << "[DEBUG] DataModel Address:   0x" << std::hex << dataModelAddr << std::dec << std::endl;
		std::cout << "[DEBUG] Roblox Base Address: 0x" << std::hex << baseAddr << std::dec << std::endl;
	}

	int monitorWidth{ GetSystemMetrics(SM_CXSCREEN) };
	int monitorHeight{ GetSystemMetrics(SM_CYSCREEN) };

	// orbit vars
	int radius{ 8 };
	int eclipse{ 1 };

	double rotspeed{ 3.14159265358979323846 * 2 / 1 };
	eclipse = eclipse * radius;

	double rot{ 0 };
	// -------------

	// snow removed for cleaner UI

	ID3D11ShaderResourceView* avatarImg{ nullptr };
	int avatarImgW, avatarImgH;

	avatarImg = renderer.LoadTextureFromResource(IDR_ESP_PREVIEW_IMG, avatarImgW, avatarImgH);

	ID3D11ShaderResourceView* logoImg{ nullptr };
	int logoImgW, logoImgH;

	logoImg = renderer.LoadTextureFromResource(IDR_DCUS_LOGO, logoImgW, logoImgH);

	ID3D11ShaderResourceView* menuIconImg{ nullptr };
	int menuIconImgW, menuIconImgH;

	menuIconImg = renderer.LoadTextureFromResource(IDR_MENU_ICON, menuIconImgW, menuIconImgH);

	ID3D11ShaderResourceView* explorerIconImg{ nullptr };
	int explorerIconImgW, explorerIconImgH;

	explorerIconImg = renderer.LoadTextureFromResource(IDR_EXPLORER_ICON, explorerIconImgW, explorerIconImgH);

	ID3D11ShaderResourceView* aimingIconImg{ nullptr };
	int aimingIconImgW, aimingIconImgH;

	aimingIconImg = renderer.LoadTextureFromResource(IDR_BULLSEYE_ICON, aimingIconImgW, aimingIconImgH);

	ID3D11ShaderResourceView* visualsIconImg{ nullptr };
	int visualsIconImgW, visualsIconImgH;

	visualsIconImg = renderer.LoadTextureFromResource(IDR_ESP_PERSON_ICON, visualsIconImgW, visualsIconImgH);

	ID3D11ShaderResourceView* settingsIconImg{ nullptr };
	int settingsIconImgW, settingsIconImgH;

	settingsIconImg = renderer.LoadTextureFromResource(IDR_GEAR_ICON, settingsIconImgW, settingsIconImgH);

	ID3D11ShaderResourceView* miscIconImg{ nullptr };
	int miscIconImgW, miscIconImgH;

	miscIconImg = renderer.LoadTextureFromResource(IDR_DICE_ICON, miscIconImgW, miscIconImgH);

	ID3D11ShaderResourceView* keybindListIconImg{ nullptr };
	int keybindListIconImgW, keybindListIconImgH;

	keybindListIconImg = renderer.LoadTextureFromResource(IDR_PAINT_BOARD_ICON, keybindListIconImgW, keybindListIconImgH);

	ID3D11ShaderResourceView* gamblingIconImg{ nullptr };
	int gamblingIconImgW, gamblingIconImgH;

	gamblingIconImg = renderer.LoadTextureFromResource(IDR_CARDS_ICON, gamblingIconImgW, gamblingIconImgH);

	int dcusLogoImgW{ 0 }, dcusLogoImgH{ 0 };
	ID3D11ShaderResourceView* dcusLogoImg{ renderer.LoadTextureFromResource(IDR_DCUS_LOGO, dcusLogoImgW, dcusLogoImgH) };

	RBX::VisualEngine visualEngine{ RBX::Memory::read<void*>((void*)((uintptr_t)RBX::Memory::getRobloxBaseAddr() + Offsets::VisualEnginePointer)) };

	RBX::Instance dataModel{ dataModelAddr };
	RBX::Instance workspace{ dataModel.findFirstChild("Workspace") };
	RBX::Instance players{ dataModel.findFirstChild("Players") };

	RBX::Instance localPlayer{ RBX::Memory::read<void*>((void*)((uintptr_t)players.address + Offsets::LocalPlayer)) };
	RBX::Instance localPlayerModelInstance{ localPlayer.getModelInstance() };
	RBX::Instance humanoid{ localPlayerModelInstance.findFirstChild("Humanoid") };
	RBX::Instance hrp{ localPlayerModelInstance.findFirstChild("HumanoidRootPart") };

	RBX::Instance camera{ RBX::Memory::read<void*>((void*)((uintptr_t)workspace.address + Offsets::Camera)) };

	RBX::Instance lockedPlr{ nullptr };
	bool locked{ false };
	bool keybindPrevDown{ false };

	if (settingsJ["theme"] != "default")
	{
		loadTheme(featureBGColor, glowColor, settingsJ["theme"].get<std::string>());
	}
	else
	{
		ImGuiStyle& style{ ImGui::GetStyle() };

		// Minimalist opaque dark theme (per spec)
		ImVec4 bgDark = ImVec4(0.027f, 0.027f, 0.027f, 1.00f);   // #070707
		ImVec4 bgPanel = ImVec4(0.066f, 0.066f, 0.066f, 1.00f);  // #111111
		ImVec4 bgFrame = ImVec4(0.105f, 0.105f, 0.105f, 1.00f);  // #1b1b1b
		ImVec4 bgFrameHover = ImVec4(0.14f, 0.14f, 0.14f, 1.00f);
		ImVec4 bgFrameActive = ImVec4(0.18f, 0.18f, 0.18f, 1.00f);
		ImVec4 accent = ImVec4(1.00f, 0.35f, 0.55f, 1.00f);       // #ff598c
		ImVec4 accentHover = ImVec4(1.00f, 0.45f, 0.65f, 1.00f);
		ImVec4 accentActive = ImVec4(1.00f, 0.55f, 0.75f, 1.00f);
		ImVec4 textMain = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);    // #ffffff
		ImVec4 textDim = ImVec4(0.447f, 0.447f, 0.447f, 1.00f);  // #727272

		style.Colors[ImGuiCol_Text] = textMain;
		style.Colors[ImGuiCol_TextDisabled] = textDim;
		style.Colors[ImGuiCol_WindowBg] = bgDark;
		style.Colors[ImGuiCol_ChildBg] = bgPanel;
		style.Colors[ImGuiCol_PopupBg] = bgPanel;
		style.Colors[ImGuiCol_Border] = ImVec4(0.18f, 0.18f, 0.22f, 1.00f);
		style.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		style.Colors[ImGuiCol_FrameBg] = bgFrame;
		style.Colors[ImGuiCol_FrameBgHovered] = bgFrameHover;
		style.Colors[ImGuiCol_FrameBgActive] = bgFrameActive;
		style.Colors[ImGuiCol_TitleBg] = bgDark;
		style.Colors[ImGuiCol_TitleBgActive] = bgDark;
		style.Colors[ImGuiCol_TitleBgCollapsed] = bgDark;
		style.Colors[ImGuiCol_MenuBarBg] = bgPanel;
		style.Colors[ImGuiCol_ScrollbarBg] = bgPanel;
		style.Colors[ImGuiCol_ScrollbarGrab] = bgFrameHover;
		style.Colors[ImGuiCol_ScrollbarGrabHovered] = bgFrameActive;
		style.Colors[ImGuiCol_ScrollbarGrabActive] = accent;
		style.Colors[ImGuiCol_CheckMark] = accent;
		style.Colors[ImGuiCol_SliderGrab] = accent;
		style.Colors[ImGuiCol_SliderGrabActive] = accentActive;
		style.Colors[ImGuiCol_Button] = bgFrame;
		style.Colors[ImGuiCol_ButtonHovered] = bgFrameHover;
		style.Colors[ImGuiCol_ButtonActive] = accent;
		style.Colors[ImGuiCol_Header] = bgFrameHover;
		style.Colors[ImGuiCol_HeaderHovered] = bgFrameActive;
		style.Colors[ImGuiCol_HeaderActive] = accent;
		style.Colors[ImGuiCol_Separator] = ImVec4(0.18f, 0.18f, 0.22f, 1.00f);
		style.Colors[ImGuiCol_SeparatorHovered] = accent;
		style.Colors[ImGuiCol_SeparatorActive] = accentActive;
		style.Colors[ImGuiCol_ResizeGrip] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		style.Colors[ImGuiCol_ResizeGripHovered] = accent;
		style.Colors[ImGuiCol_ResizeGripActive] = accentActive;
		style.Colors[ImGuiCol_Tab] = bgPanel;
		style.Colors[ImGuiCol_TabHovered] = bgFrameActive;
		style.Colors[ImGuiCol_TabActive] = accent;
		style.Colors[ImGuiCol_TabUnfocused] = bgPanel;
		style.Colors[ImGuiCol_TabUnfocusedActive] = bgFrame;
		style.Colors[ImGuiCol_PlotLines] = accent;
		style.Colors[ImGuiCol_PlotLinesHovered] = accentActive;
		style.Colors[ImGuiCol_PlotHistogram] = accent;
		style.Colors[ImGuiCol_PlotHistogramHovered] = accentActive;
		style.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.55f, 0.35f, 0.90f, 0.35f);
		style.Colors[ImGuiCol_DragDropTarget] = accent;
		style.Colors[ImGuiCol_NavHighlight] = accent;
		style.Colors[ImGuiCol_NavWindowingHighlight] = accent;

		style.WindowPadding = ImVec2(16.0f, 16.0f);
		style.FramePadding = ImVec2(10.0f, 6.0f);
		style.ItemSpacing = ImVec2(10.0f, 8.0f);
		style.ItemInnerSpacing = ImVec2(8.0f, 6.0f);
		style.WindowRounding = 14.0f;
		style.ChildRounding = 14.0f;
		style.FrameRounding = 14.0f;
		style.GrabRounding = 14.0f;
		style.TabRounding = 14.0f;
		style.ScrollbarRounding = 14.0f;
		style.PopupRounding = 14.0f;
		style.GrabMinSize = 12.0f;
		style.WindowBorderSize = 1.0f;
		style.ChildBorderSize = 0.0f;
		style.FrameBorderSize = 0.0f;
		style.PopupBorderSize = 1.0f;
		style.WindowTitleAlign = ImVec2(0.5f, 0.5f);

		featureBGColor = ImColor(17, 17, 17, 255);  // #111111
		glowColor = ImColor(1.00f, 0.35f, 0.55f, 0.90f);
	}

	RBX::Instance silent_closestPlr{ nullptr };
	RBX::Vector2 silent_lastPos{};
	RBX::Vector2 silent_targetPos{};

	std::thread([&]() {
		while (true)
		{
			if (!Settings::silentAimEnabled)
			{
				Sleep(100);

				continue;
			}

			RBX::Instance bestPlr{ nullptr };
			RBX::Vector2 bestPos{};

			float closestDistance{ Settings::silentAimFOVRadius };
			silent_closestPlr = nullptr;

			POINT mousePos;
			GetCursorPos(&mousePos);

			RBX::Instance mouseService{ dataModel.findFirstChildOfClass("MouseService") };
			RBX::Instance inputObject{ RBX::Memory::read<void*>((void*)((uintptr_t)mouseService.address + Offsets::InputObject)) };

			if (!players.address) { Sleep(100); continue; }
			for (RBX::Instance player : players.getChildren())
			{
				if (!player.address) continue;
				if (player.address == localPlayer.address) continue;
				std::string playerName{ player.name() };
				if (Settings::whitelistIgnoreAimbot && IsPlayerWhitelisted(playerName)) continue;

				RBX::Instance plr{ RBX::Memory::read<void*>((void*)((uintptr_t)player.address + Offsets::ModelInstance)) };
				if (!plr.address) continue; // not yet spawned / respawning

				RBX::Instance lockPart{ plr.findFirstChild(Settings::silentAimLockPart) };
				RBX::Instance torso{ plr.findFirstChild("Torso") };
				if (!torso.address) // if not R6
				{
					auto it{ std::find(aimbotLockPartsR6.begin(), aimbotLockPartsR6.end(), Settings::silentAimLockPart) };
					size_t index{ static_cast<size_t>(std::distance(aimbotLockPartsR6.begin(), it)) };

					lockPart = plr.findFirstChild(aimbotLockPartsR15[index]);
				}
				if (!lockPart.address) continue;

				RBX::Vector3 lockPartPos{ lockPart.getPosition() };
				RBX::Vector2 screenPos{ visualEngine.worldToScreen(lockPartPos) };

				float dx{ screenPos.x - mousePos.x };
				float dy{ screenPos.y - mousePos.y };
				float dist{ sqrtf(dx * dx + dy * dy) };

				if (dist < Settings::silentAimFOVRadius && dist < closestDistance)
				{
					closestDistance = dist;
					bestPlr = plr;
					bestPos = screenPos;
				}
			}

			silent_closestPlr = bestPlr;
			silent_targetPos = bestPos;

			if (silent_closestPlr.address == nullptr)
			{
				silent_targetPos.x = static_cast<float>(mousePos.x);
				silent_targetPos.y = static_cast<float>(mousePos.y);
			}

			Sleep(1);
		}
	}).detach();

	std::thread([&]() {
		while (true)
		{
			if (!Settings::silentAimEnabled)
			{
				Sleep(100);

				continue;
			}

			RBX::Instance mouseService{ dataModel.findFirstChildOfClass("MouseService") };
			RBX::Instance inputObject{ RBX::Memory::read<void*>((void*)((uintptr_t)mouseService.address + Offsets::InputObject)) };

			RBX::Memory::write<RBX::Vector2>((void*)((uintptr_t)inputObject.address + Offsets::MousePosition), silent_targetPos);
			RBX::Memory::write<RBX::Vector2>((void*)((uintptr_t)inputObject.address + Offsets::MousePosition), silent_targetPos);
			RBX::Memory::write<RBX::Vector2>((void*)((uintptr_t)inputObject.address + Offsets::MousePosition), silent_targetPos);
			RBX::Memory::write<RBX::Vector2>((void*)((uintptr_t)inputObject.address + Offsets::MousePosition), silent_targetPos);
			RBX::Memory::write<RBX::Vector2>((void*)((uintptr_t)inputObject.address + Offsets::MousePosition), silent_targetPos);
			RBX::Memory::write<RBX::Vector2>((void*)((uintptr_t)inputObject.address + Offsets::MousePosition), silent_targetPos);
		}
	}).detach();

	ULONGLONG lastPlrRefresh{ GetTickCount64() };
	while (true)
	{
		RBX::Instance dataModelTmp{ dataModelAddr };
		RBX::Instance workspaceTmp{ dataModelTmp.findFirstChild("Workspace") };
		
		if (workspaceTmp.address == nullptr)
		{
			while (workspaceTmp.address == nullptr)
			{
				dataModelAddr = RBX::getDataModel();
				dataModelTmp = RBX::Instance{ dataModelAddr };
				workspaceTmp = dataModelTmp.findFirstChild("Workspace");
				Sleep(1000);
			}
		}

			static int robloxMissingTicks = 0;
		HWND robloxHWND{ FindWindow(NULL, L"Roblox") };
		bool robloxFocused{ GetForegroundWindow() == robloxHWND };
		if (!robloxHWND)
		{
			++robloxMissingTicks;
			if (robloxMissingTicks > 20)
			{
				renderer.Shutdown();
				return 0;
			}
		}
		else
		{
			robloxMissingTicks = 0;
		}

		if (GetAsyncKeyState(Settings::toggleGuiKey) & 1)
		{
			Settings::imguiVisible = !Settings::imguiVisible;
		}

		dataModel = RBX::Instance(RBX::getDataModel());
		workspace = dataModel.findFirstChild("Workspace");
		players = dataModel.findFirstChild("Players");

		localPlayer = RBX::Instance(RBX::Memory::read<void*>((void*)((uintptr_t)players.address + Offsets::LocalPlayer)));
		localPlayerModelInstance = RBX::Instance(RBX::Memory::read<void*>((void*)((uintptr_t)localPlayer.address + Offsets::ModelInstance)));
		humanoid = localPlayerModelInstance.findFirstChild("Humanoid");
		hrp = localPlayerModelInstance.findFirstChild("HumanoidRootPart");
		
		camera = RBX::Memory::read<void*>((void*)((uintptr_t)workspace.address + Offsets::Camera));

		// Detect DataModel change (server rejoin) to force immediate refresh
		static void* lastDataModelAddr{ nullptr };
		if (dataModel.address != lastDataModelAddr)
		{
			lastDataModelAddr = dataModel.address;
			lastPlrRefresh = 0; // force refresh below
			locked = false;
			lockedPlr = RBX::Instance(nullptr);
			playersList.clear();
		}

		// Mode-aware player acquisition loop
		if (GetTickCount64() - lastPlrRefresh > 200 || playersList.empty())
		{
			playersList.clear();
			
			if (Settings::gameMode == "Universal")
			{
				if (players.address)
				{
					for (RBX::Instance plr : players.getChildren())
					{
						if (plr.address) playersList.push_back(plr);
					}
				}
			}
			else if (Settings::gameMode == "Rivals")
			{
				// Rivals optimization: Direct Workspace Character search
				if (workspace.address)
				{
					for (RBX::Instance p : workspace.getChildren())
					{
						if (!p.address) continue;
						// Rivals characters often have specific Humanoid/Model structure
						if (p.findFirstChild("Humanoid").address != nullptr)
						{
							playersList.push_back(p);
						}
					}
				}
			}

			lastPlrRefresh = GetTickCount64();
		}

		renderer.StartRender();
		ImDrawList* drawList = ImGui::GetBackgroundDrawList();

		if (isLoadingScreen)
		{
			SetWindowLong(renderer.hwnd, GWL_EXSTYLE, WS_EX_TOOLWINDOW | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_LAYERED);
			SetWindowPos(renderer.hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
			loadingTimer += ImGui::GetIO().DeltaTime;
			ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
			ImGui::SetNextWindowSize(ImVec2((float)monitorWidth, (float)monitorHeight));
			ImGui::Begin("LoadingScreen", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoBringToFrontOnFocus);
			drawList = ImGui::GetWindowDrawList();
			drawList->AddRectFilledMultiColor(
				ImVec2(0.0f, 0.0f), ImVec2((float)monitorWidth, (float)monitorHeight),
				IM_COL32(18, 14, 24, 255), IM_COL32(18, 14, 24, 255),
				IM_COL32(6, 4, 10, 255),   IM_COL32(6, 4, 10, 255));

			ImVec2 center((float)monitorWidth / 2.0f, (float)monitorHeight / 2.0f);
			float t = loadingTimer * 2.5f;

			float logoBase = 180.0f;
			float pulse = 1.0f + 0.03f * sinf(t * 2.0f);
			float lw = logoBase * pulse;
			float lh = lw;
			if (dcusLogoImg && dcusLogoImgW > 0)
				lh = lw * ((float)dcusLogoImgH / (float)dcusLogoImgW);
			float lx = center.x - lw * 0.5f;
			float ly = center.y - lh * 0.5f - 40.0f;

			for (int g = 8; g > 0; --g)
			{
				int ga = (int)(8.0f + 8.0f * sinf(t * 1.5f));
				drawList->AddCircle(
					{ center.x, ly + lh * 0.5f }, lw * 0.55f + g * 6.0f,
					ACol(ga), 64, 2.0f);
			}

			if (dcusLogoImg)
			{
				drawList->AddImage((void*)dcusLogoImg, { lx, ly }, { lx + lw, ly + lh },
					{ 0, 0 }, { 1, 1 }, IM_COL32(255, 255, 255, 230));
			}
			else
			{
				drawList->AddRectFilled({ lx, ly }, { lx + lw, ly + lh }, ACol(180), 24.0f);
			}

			float textAlpha = loadingTimer < 0.4f ? loadingTimer / 0.4f : 1.0f;
			int textA = (int)(textAlpha * 255.0f);

			ImFont* font = ImGui::GetFont();
			float prevScale = font->Scale;
			font->Scale = 2.6f;
			ImGui::PushFont(font);
			const char* text1 = "Dcus";
			const char* text2 = " Strix";
			ImVec2 ts1 = ImGui::CalcTextSize(text1);
			ImVec2 ts2 = ImGui::CalcTextSize(text2);
			float totalW = ts1.x + ts2.x;
			float startX = center.x - totalW / 2.0f;
			float textY = ly + lh + 18.0f;
			drawList->AddText({ startX + 2.0f, textY + 3.0f }, IM_COL32(0, 0, 0, (int)(180 * textAlpha)), text1);
			drawList->AddText({ startX + ts1.x + 2.0f, textY + 3.0f }, IM_COL32(0, 0, 0, (int)(180 * textAlpha)), text2);
			drawList->AddText({ startX, textY }, ACol(textA), text1);
			drawList->AddText({ startX + ts1.x, textY }, IM_COL32(225, 220, 235, textA), text2);
			font->Scale = prevScale;
			ImGui::PopFont();

			const char* subText = "Initializing Engine...";
			ImVec2 subSize = ImGui::CalcTextSize(subText);
			drawList->AddText({ center.x - subSize.x / 2.0f, textY + 60.0f },
				IM_COL32(150, 140, 170, textA), subText);

			float progress = ImClamp(loadingTimer / 2.5f, 0.0f, 1.0f);
			float barW = 360.0f, barH = 6.0f;
			ImVec2 barMin(center.x - barW / 2.0f, textY + 90.0f);
			ImVec2 barMax(center.x + barW / 2.0f, textY + 90.0f + barH);
			drawList->AddRectFilled(barMin, barMax, IM_COL32(30, 28, 38, 255), barH / 2.0f);
			ImVec2 fillMax(barMin.x + barW * progress, barMax.y);
			drawList->AddRectFilled(barMin, fillMax, ACol(textA), barH / 2.0f);
			drawList->AddRectFilled(
				{ barMin.x, barMin.y }, { fillMax.x, barMin.y + barH * 0.4f },
				IM_COL32(255, 255, 255, 40), barH / 2.0f, ImDrawFlags_RoundCornersTop);
			for (int g = 5; g > 0; --g) {
				drawList->AddRect({ barMin.x - g, barMin.y - g }, { fillMax.x + g, barMax.y + g },
					ACol((int)(30.0f * (1.0f - g / 6.0f) * textAlpha)), barH / 2.0f + g, 0, 1.0f);
			}

			ImGui::End();

			if (loadingTimer > 3.0f) {
				isLoadingScreen = false;
				Settings::licenceValidated = CheckLicenceOnStartup();
			}

			renderer.EndRender();
			Sleep(Settings::mainLoopDelay);
			continue;
		}

		if (licenceEntryVisible && !Settings::licenceValidated)
		{
			SetWindowLong(renderer.hwnd, GWL_EXSTYLE, WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_LAYERED);
			SetWindowPos(renderer.hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
			licenceTextAnim += ImGui::GetIO().DeltaTime;
			if (licenceFadeOut)
			{
				licenceFadeTimer += ImGui::GetIO().DeltaTime;
				if (licenceFadeTimer > 0.6f)
				{
					licenceEntryVisible = false;
					licenceFadeOut = false;
				}
			}
			float fadeAlpha = licenceFadeOut ? 1.0f - (licenceFadeTimer / 0.6f) : 1.0f;
			int overlayAlpha = (int)(fadeAlpha * 255);

			ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
			ImGui::SetNextWindowSize(ImVec2((float)monitorWidth, (float)monitorHeight));
			ImGui::Begin("LicenceScreen", nullptr,
				ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
				ImGuiWindowFlags_NoBringToFrontOnFocus);
			{
				ImDrawList* bgdl = ImGui::GetWindowDrawList();
				bgdl->AddRectFilled({ 0,0 }, { (float)monitorWidth, (float)monitorHeight },
					IM_COL32(5, 4, 8, (int)(200 * fadeAlpha)));
			}
			ImGui::End();

			const ImVec2 winSize{ 440.0f, 560.0f };
			float floatY = sinf(licenceTextAnim * 1.5f) * 3.0f;
			ImGui::SetNextWindowPos(
				{ (float)monitorWidth * 0.5f - winSize.x * 0.5f,
				  (float)monitorHeight * 0.5f - winSize.y * 0.5f + floatY });
			ImGui::SetNextWindowSize(winSize);

			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
			ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 14.0f);
			ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
			ImGui::Begin("DcusLogin", nullptr,
				ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
				ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings |
				ImGuiWindowFlags_NoBringToFrontOnFocus);

			ImVec2 wp = ImGui::GetWindowPos();
			ImVec2 ws = ImGui::GetWindowSize();
			ImVec2 wmax{ wp.x + ws.x, wp.y + ws.y };
			ImDrawList* dl = ImGui::GetWindowDrawList();

			for (int s = 0; s < 14; ++s)
			{
				float k = (float)(s + 1);
				ImU32 sCol = IM_COL32(0, 0, 0, (int)(50.0f * (1.0f - k / 16.0f) * fadeAlpha));
				dl->AddRect({ wp.x - k, wp.y - k }, { wmax.x + k, wmax.y + k }, sCol, 14.0f + k, 0, 1.0f);
			}
			for (int s = 0; s < 10; ++s) {
				float k = (float)(s + 1);
				dl->AddRect({ wp.x - k * 1.3f, wp.y - k * 1.3f }, { wmax.x + k * 1.3f, wmax.y + k * 1.3f },
					ACol((int)(18.0f * (1.0f - k / 11.0f) * fadeAlpha)), 14.0f + k, 0, 1.0f);
			}
			dl->AddRectFilled(wp, wmax,
				ImGui::ColorConvertFloat4ToU32({ Settings::themeBgTop.x, Settings::themeBgTop.y, Settings::themeBgTop.z, fadeAlpha }), 14.0f);
			dl->AddLine({ wp.x + 14, wp.y + 1.5f }, { wmax.x - 14, wp.y + 1.5f },
				IM_COL32(255, 255, 255, (int)(60 * fadeAlpha)), 1.0f);
			dl->AddRect(wp, wmax, ACol((int)(160 * fadeAlpha)), 14.0f, 0, 1.5f);

			const float HEADER_H = 130.0f;
			dl->AddRectFilled(wp, { wmax.x, wp.y + HEADER_H },
				ACol((int)(40 * fadeAlpha)), 14.0f, ImDrawFlags_RoundCornersTop);

			if (dcusLogoImg)
			{
				float lw = 80.0f;
				float lh = lw;
				if (dcusLogoImgW > 0) lh = lw * ((float)dcusLogoImgH / (float)dcusLogoImgW);
				float lx = wp.x + (ws.x - lw) * 0.5f;
				float ly = wp.y + 22.0f;
				dl->AddImage((void*)dcusLogoImg, { lx, ly }, { lx + lw, ly + lh },
					{ 0, 0 }, { 1, 1 }, IM_COL32(255, 255, 255, overlayAlpha));
			}

			ImFont* font = ImGui::GetFont();
			float prevScale = font->Scale;
			font->Scale = 1.7f;
			ImGui::PushFont(font);
			const char* titleText = "Dcus Strix";
			ImVec2 ts = ImGui::CalcTextSize(titleText);
			float titleX = wp.x + (ws.x - ts.x) * 0.5f;
			float titleY = wp.y + 112.0f;
			dl->AddText({ titleX + 1.0f, titleY + 2.0f }, IM_COL32(0, 0, 0, (int)(200 * fadeAlpha)), titleText);
			dl->AddText({ titleX, titleY }, IM_COL32(235, 225, 245, overlayAlpha), titleText);
			font->Scale = prevScale;
			ImGui::PopFont();

			dl->AddLine({ wp.x + 18, wp.y + HEADER_H + 4 }, { wmax.x - 18, wp.y + HEADER_H + 4 },
				ACol((int)(110 * fadeAlpha)), 1.0f);

			const char* statusText = "Enter License Key";
			ImVec2 statusSize = ImGui::CalcTextSize(statusText);
			dl->AddText({ wp.x + (ws.x - statusSize.x) * 0.5f, wp.y + HEADER_H + 28 },
				IM_COL32(200, 195, 215, overlayAlpha), statusText);
			const char* hintText = "Saved automatically";
			ImVec2 hintSize = ImGui::CalcTextSize(hintText);
			dl->AddText({ wp.x + (ws.x - hintSize.x) * 0.5f, wp.y + HEADER_H + 50 },
				IM_COL32(140, 130, 165, overlayAlpha), hintText);

			float inputW = ws.x - 60.0f, inputH = 44.0f;
			ImVec2 inputMin{ wp.x + 30.0f, wp.y + HEADER_H + 90.0f };
			ImVec2 inputMax{ inputMin.x + inputW, inputMin.y + inputH };
			for (int g = 4; g > 0; --g)
			{
				dl->AddRect({ inputMin.x - g, inputMin.y - g }, { inputMax.x + g, inputMax.y + g },
					ACol((int)(28 * (1.0f - g / 5.0f) * fadeAlpha)), 10.0f + g, 0, 1.0f);
			}
			dl->AddRectFilled(inputMin, inputMax,
				IM_COL32(22, 18, 32, overlayAlpha), 10.0f);
			dl->AddRect(inputMin, inputMax, ACol(overlayAlpha), 10.0f, 0, 1.5f);
			dl->AddLine({ inputMin.x + 8, inputMin.y + 1.5f }, { inputMax.x - 8, inputMin.y + 1.5f },
				IM_COL32(255, 255, 255, (int)(40 * fadeAlpha)), 1.0f);

			ImGui::SetCursorScreenPos(ImVec2(inputMin.x + 14.0f, inputMin.y + (inputH - ImGui::GetTextLineHeight()) * 0.5f));
			ImGui::PushItemWidth(inputW - 28.0f);
			ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(0, 0, 0, 0));
			ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, IM_COL32(0, 0, 0, 0));
			ImGui::PushStyleColor(ImGuiCol_FrameBgActive, IM_COL32(0, 0, 0, 0));
			ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(0, 0, 0, 0));
			ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(225, 220, 235, overlayAlpha));
			ImGui::PushStyleColor(ImGuiCol_TextSelectedBg, ACol((int)(140 * fadeAlpha)));
			bool submitted = ImGui::InputTextWithHint("##licenceInput", "Key",
				Settings::licenceKeyInput, sizeof(Settings::licenceKeyInput),
				ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
			if (submitted)
			{
				if (ValidateLicence(Settings::licenceKeyInput))
				{
					Settings::licenceValidated = true;
					licenceFadeOut = true;
					licenceFadeTimer = 0.0f;
					std::ofstream licOut("Licence.txt");
					if (licOut.is_open()) { licOut << Settings::licenceKeyInput << "\n"; licOut.close(); }
				}
			}
			if (!licenceFadeOut)
				ImGui::SetKeyboardFocusHere(-1);
			ImGui::PopStyleColor(6);
			ImGui::PopItemWidth();

			float btnW = 200.0f, btnH = 46.0f;
			ImVec2 btnMin{ wp.x + (ws.x - btnW) * 0.5f, inputMax.y + 36.0f };
			ImVec2 btnMax{ btnMin.x + btnW, btnMin.y + btnH };
			bool btnHovered = ImGui::IsMouseHoveringRect(btnMin, btnMax);
			bool btnHeld = btnHovered && ImGui::IsMouseDown(ImGuiMouseButton_Left);
			float btnLight = btnHeld ? -0.08f : (btnHovered ? 0.08f : 0.0f);

			for (int s = 0; s < 6; ++s) {
				float k = (float)(s + 1);
				dl->AddRect({ btnMin.x - k, btnMin.y - k + 2.0f }, { btnMax.x + k, btnMax.y + k + 2.0f },
					IM_COL32(0, 0, 0, (int)(50 * (1.0f - k / 7.0f) * fadeAlpha)), 10.0f + k, 0, 1.0f);
			}
			dl->AddRectFilled(btnMin, btnMax,
				AColShift(0.10f + btnLight, overlayAlpha), 10.0f);
			dl->AddLine({ btnMin.x + 6, btnMin.y + 1.5f }, { btnMax.x - 6, btnMin.y + 1.5f },
				IM_COL32(255, 255, 255, (int)(110 * fadeAlpha)), 1.0f);
			dl->AddRect(btnMin, btnMax, AColShift(0.25f, overlayAlpha), 10.0f, 0, 1.2f);
			font->Scale = 1.15f;
			ImGui::PushFont(font);
			const char* btnText = "Login";
			ImVec2 btnTextSize = ImGui::CalcTextSize(btnText);
			dl->AddText({ btnMin.x + (btnW - btnTextSize.x) * 0.5f + 1.0f,
				btnMin.y + (btnH - btnTextSize.y) * 0.5f + 1.0f },
				IM_COL32(0, 0, 0, (int)(160 * fadeAlpha)), btnText);
			dl->AddText({ btnMin.x + (btnW - btnTextSize.x) * 0.5f,
				btnMin.y + (btnH - btnTextSize.y) * 0.5f },
				IM_COL32(255, 255, 255, overlayAlpha), btnText);
			font->Scale = prevScale;
			ImGui::PopFont();

			if (btnHovered && ImGui::IsMouseReleased(ImGuiMouseButton_Left))
			{
				if (ValidateLicence(Settings::licenceKeyInput))
				{
					Settings::licenceValidated = true;
					licenceFadeOut = true;
					licenceFadeTimer = 0.0f;
					std::ofstream licOut("Licence.txt");
					if (licOut.is_open()) { licOut << Settings::licenceKeyInput << "\n"; licOut.close(); }
				}
			}

			const char* footer = "guns.lol/dcusz";
			ImVec2 fts = ImGui::CalcTextSize(footer);
			dl->AddText({ wp.x + (ws.x - fts.x) * 0.5f, wmax.y - 26.0f },
				IM_COL32(120, 110, 145, overlayAlpha), footer);

			ImGui::End();
			ImGui::PopStyleColor();
			ImGui::PopStyleVar(2);

			renderer.EndRender();
			Sleep(Settings::mainLoopDelay);
			continue;
		}

		if (gameSelectorVisible)
		{
			SetWindowLong(renderer.hwnd, GWL_EXSTYLE, WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_LAYERED);
			SetWindowPos(renderer.hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
			gameSelectorAnim += ImGui::GetIO().DeltaTime;
			float fadeIn = ImClamp(gameSelectorAnim * 2.0f, 0.0f, 1.0f);
			int baseAlpha = (int)(fadeIn * 255);

			ImDrawList* bgdl = ImGui::GetBackgroundDrawList();
			bgdl->AddRectFilled({ 0, 0 }, { (float)monitorWidth, (float)monitorHeight }, IM_COL32(5, 4, 8, (int)(180 * fadeIn)));

			const ImVec2 selSize{ 340.0f, 200.0f };
			float floatY = sinf(gameSelectorAnim * 1.2f) * 2.0f;
			ImGui::SetNextWindowPos({ (float)monitorWidth * 0.5f - selSize.x * 0.5f,
				                       (float)monitorHeight * 0.5f - selSize.y * 0.5f + floatY });
			ImGui::SetNextWindowSize(selSize);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
			ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 14.0f);
			ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
			ImGui::Begin("GameSelector", nullptr,
				ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
				ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings |
				ImGuiWindowFlags_NoBringToFrontOnFocus);

			ImVec2 wp = ImGui::GetWindowPos();
			ImVec2 ws = ImGui::GetWindowSize();
			ImVec2 wmax{ wp.x + ws.x, wp.y + ws.y };
			ImDrawList* dl = ImGui::GetWindowDrawList();

			for (int s = 0; s < 14; ++s)
			{
				float k = (float)(s + 1);
				ImU32 sCol = IM_COL32(0, 0, 0, (int)(50.0f * (1.0f - k / 16.0f) * fadeIn));
				dl->AddRect({ wp.x - k, wp.y - k }, { wmax.x + k, wmax.y + k }, sCol, 14.0f + k, 0, 1.0f);
			}
			dl->AddRectFilled(wp, wmax,
				ImGui::ColorConvertFloat4ToU32({ Settings::themeBgTop.x, Settings::themeBgTop.y, Settings::themeBgTop.z, fadeIn }), 14.0f);
			dl->AddRect(wp, wmax, ACol((int)(160 * fadeIn)), 14.0f, 0, 1.5f);

			ImFont* font = ImGui::GetFont();
			float prevScale = font->Scale;
			font->Scale = 1.5f;
			ImGui::PushFont(font);
			const char* title = "Game";
			ImVec2 ts = ImGui::CalcTextSize(title);
			dl->AddText({ wp.x + (ws.x - ts.x) * 0.5f + 1.0f, wp.y + 28.0f + 1.0f }, IM_COL32(0, 0, 0, (int)(200 * fadeIn)), title);
			dl->AddText({ wp.x + (ws.x - ts.x) * 0.5f, wp.y + 28.0f }, IM_COL32(255, 255, 255, baseAlpha), title);
			font->Scale = prevScale;
			ImGui::PopFont();

			ImGui::SetCursorScreenPos({ wp.x + 24.0f, wp.y + 80.0f });
			ImGui::BeginGroup();
			for (const char* mode : { "Universal", "Rivals" })
			{
				bool active = Settings::gameMode == mode;
				ImVec2 btnMin = ImGui::GetCursorScreenPos();
				ImVec2 btnSize{ (ws.x - 48.0f), 42.0f };
				ImVec2 btnMax{ btnMin.x + btnSize.x, btnMin.y + btnSize.y };
				bool hovered = ImGui::IsMouseHoveringRect(btnMin, btnMax);
				float btnLight = hovered ? 0.15f : 0.0f;
				if (active)
				{
					dl->AddRectFilled(btnMin, btnMax, AColShift(0.12f, baseAlpha), 10.0f);
					for (int g = 6; g > 0; --g)
						dl->AddRect(btnMin, btnMax, ACol((int)(25 * (1.0f - g / 7.0f) * fadeIn)), 10.0f, 0, 1.5f);
				}
				else
				{
					dl->AddRectFilled(btnMin, btnMax, IM_COL32(30, 30, 35, (int)(200 * fadeIn)), 10.0f);
				}
				if (btnLight > 0)
					dl->AddRectFilled(btnMin, btnMax, IM_COL32(255, 255, 255, (int)(20 * fadeIn)), 10.0f);
				dl->AddRect(btnMin, btnMax, AColShift(0.25f, baseAlpha), 10.0f, 0, 1.2f);

				ImVec2 textSize = ImGui::CalcTextSize(mode);
				dl->AddText({ btnMin.x + (btnSize.x - textSize.x) * 0.5f,
					btnMin.y + (btnSize.y - textSize.y) * 0.5f },
					active ? IM_COL32(255, 255, 255, baseAlpha) : IM_COL32(180, 180, 185, baseAlpha), mode);

				if (hovered && ImGui::IsMouseReleased(ImGuiMouseButton_Left))
				{
					Settings::gameMode = mode;
					json s;
					if (std::filesystem::exists("settings.json"))
					{
						std::ifstream i("settings.json");
						if (i.is_open()) { i >> s; i.close(); }
					}
					s["gameMode"] = mode;
					std::ofstream o("settings.json");
					if (o.is_open()) { o << s.dump(4); o.close(); }
				}
				ImGui::Dummy(btnSize);
				ImGui::Spacing();
			}
			ImGui::EndGroup();

			const char* closeText = "Close";
			ImVec2 closeSize = ImGui::CalcTextSize(closeText);
			ImVec2 closePos{ wp.x + (ws.x - closeSize.x) * 0.5f, wmax.y - 32.0f };
			bool closeHovered = ImGui::IsMouseHoveringRect(closePos, { closePos.x + closeSize.x, closePos.y + closeSize.y });
			dl->AddText(closePos, closeHovered ? ACol(baseAlpha) : IM_COL32(140, 140, 150, baseAlpha), closeText);
			if (closeHovered && ImGui::IsMouseReleased(ImGuiMouseButton_Left))
				gameSelectorVisible = false;

			ImGui::End();
			ImGui::PopStyleColor();
			ImGui::PopStyleVar(2);

			renderer.EndRender();
			Sleep(Settings::mainLoopDelay);
			continue;
		}

		if (Settings::imguiVisible)
		{
			SetWindowLong(renderer.hwnd, GWL_EXSTYLE, WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_LAYERED);
			SetWindowPos(renderer.hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
			
			ImGuiIO& imguiIo = ImGui::GetIO();
			ImVec2 mousePos = imguiIo.MousePos;
			drawList = ImGui::GetBackgroundDrawList();
			drawList->AddRectFilled({ 0.f, 0.f }, { static_cast<float>(monitorWidth), static_cast<float>(monitorHeight) }, IM_COL32(5, 5, 7, 180));

			POINT mouse;
			GetCursorPos(&mouse);

			RECT rc;
			GetWindowRect(renderer.hwnd, &rc);

			// Weather Effects
			if (Settings::overlayEffect != "None")
			{
				static std::vector<RBX::Vector2> particles;
				if (particles.empty()) {
					for (int i = 0; i < 100; i++) particles.push_back({ (float)(rand() % monitorWidth), (float)(rand() % monitorHeight) });
				}
				
				bool isRain = (Settings::overlayEffect == "Rain");
				for (auto& p : particles) {
					p.y += isRain ? 12.0f : 2.5f;
					if (!isRain) p.x += sinf(p.y * 0.01f) * 1.5f;
					if (p.y > monitorHeight) { p.y = -10.0f; p.x = (float)(rand() % monitorWidth); }
					
					if (isRain)
						drawList->AddLine({ p.x, p.y }, { p.x, p.y + 10.0f }, IM_COL32(150, 150, 250, 120), 1.2f);
					else
						drawList->AddCircleFilled({ p.x, p.y }, 2.0f, IM_COL32(255, 255, 255, 180), 8);
				}
			}
			{
				const ImU32 cAccent     = ACol(255);
				const ImU32 cAccentHov  = AColShift(0.15f, 255);
				const ImU32 cAccentDim  = AColShift(-0.15f, 255);
				const ImU32 cIconIdle   = IM_COL32(180, 180, 195, 255);
				const ImU32 cDockBg     = IM_COL32( 14,  14,  18, 235);
				const ImU32 cDockBorder = ACol(160);

				const float iconCellW   = 38.0f;
				const float iconCellH   = 30.0f;
				const float iconPad     = 6.0f;
				const float iconCount   = 4;
				const float dockW       = iconCount * iconCellW + (iconCount + 1) * iconPad;
				const float dockH       = iconCellH + iconPad * 2.0f;
				const float cx          = monitorWidth / 2.0f;
				const float dockY0      = monitorHeight - 30.0f - dockH;

				ImVec2 dockMin{ cx - dockW * 0.5f, dockY0 };
				ImVec2 dockMax{ cx + dockW * 0.5f, dockY0 + dockH };

				drawList->AddRectFilled(dockMin, dockMax, cDockBg, 10.0f);
				drawList->AddRect(dockMin, dockMax, cDockBorder, 10.0f, 0, 1.0f);

				auto IconCell = [&](int idx) -> std::pair<ImVec2, ImVec2> {
					ImVec2 mn{ dockMin.x + iconPad + idx * (iconCellW + iconPad), dockMin.y + iconPad };
					ImVec2 mx{ mn.x + iconCellW, mn.y + iconCellH };
					return { mn, mx };
				};

				auto DrawHomeIcon = [&](ImVec2 mn, ImVec2 mx, ImU32 col) {
					float cx_ = (mn.x + mx.x) * 0.5f;
					float cy_ = (mn.y + mx.y) * 0.5f;
					float s   = 11.5f;
					drawList->AddLine({ cx_ - s,         cy_ + 0.5f },
					                  { cx_,             cy_ - s    }, col, 2.0f);
					drawList->AddLine({ cx_,             cy_ - s    },
					                  { cx_ + s,         cy_ + 0.5f }, col, 2.0f);
					drawList->AddLine({ cx_ - s + 1.2f,  cy_ + 0.5f },
					                  { cx_ - s + 1.2f,  cy_ + s    }, col, 1.8f);
					drawList->AddLine({ cx_ + s - 1.2f,  cy_ + 0.5f },
					                  { cx_ + s - 1.2f,  cy_ + s    }, col, 1.8f);
					drawList->AddLine({ cx_ - s + 1.2f,  cy_ + s    },
					                  { cx_ + s - 1.2f,  cy_ + s    }, col, 1.8f);
					drawList->AddRect({ cx_ - 3.5f, cy_ + s - 5.0f }, { cx_ + 3.5f, cy_ + s }, col, 0.0f, 0, 1.6f);
				};
				auto DrawSlidersIcon = [&](ImVec2 mn, ImVec2 mx, ImU32 col) {
					float cx_ = (mn.x + mx.x) * 0.5f;
					float cy_ = (mn.y + mx.y) * 0.5f;
					float w = 12.0f;
					for (int i = 0; i < 3; i++) {
						float y = cy_ - 8.0f + i * 8.0f;
						drawList->AddLine({ cx_ - w, y }, { cx_ + w, y }, col, 2.0f);
						float kx = cx_ + (i % 2 == 0 ? -4.5f : 4.5f);
						drawList->AddCircleFilled({ kx, y }, 3.2f, col, 12);
					}
				};
				auto DrawPaletteIcon = [&](ImVec2 mn, ImVec2 mx, ImU32 col) {
					float cx_ = (mn.x + mx.x) * 0.5f;
					float cy_ = (mn.y + mx.y) * 0.5f;
					drawList->PathArcTo({ cx_, cy_ + 4.0f }, 11.5f, IM_PI + 0.35f, -0.35f, 24);
					drawList->PathStroke(col, 0, 2.0f);
					drawList->PathArcTo({ cx_, cy_ - 4.0f }, 11.5f, 0.35f, IM_PI - 0.35f, 24);
					drawList->PathStroke(col, 0, 2.0f);
					drawList->AddCircleFilled({ cx_, cy_ }, 3.5f, col, 16);
				};
				auto DrawKeyIcon = [&](ImVec2 mn, ImVec2 mx, ImU32 col) {
					float cx_ = (mn.x + mx.x) * 0.5f;
					float cy_ = (mn.y + mx.y) * 0.5f;
					drawList->AddCircle({ cx_ - 6.0f, cy_ }, 5.5f, col, 18, 2.0f);
					drawList->AddCircleFilled({ cx_ - 6.0f, cy_ }, 2.2f, col, 12);
					drawList->AddLine({ cx_ - 0.5f, cy_ }, { cx_ + 11.0f, cy_ }, col, 2.0f);
					drawList->AddLine({ cx_ + 5.5f, cy_ }, { cx_ + 5.5f, cy_ + 4.5f }, col, 1.8f);
					drawList->AddLine({ cx_ + 10.0f, cy_ }, { cx_ + 10.0f, cy_ + 6.0f }, col, 1.8f);
				};

				// Cell 0 - Home / Menu
				{
					auto [mn, mx] = IconCell(0);
					bool hov = ImRect(mn, mx).Contains(mousePos);
					bool active = Settings::mainMenuVisible;
					ImU32 bg = active ? cAccentDim : (hov ? IM_COL32(40, 40, 50, 220) : IM_COL32(0,0,0,0));
					if (bg & 0xFF000000) drawList->AddRectFilled(mn, mx, bg, 6.0f);
					DrawHomeIcon(mn, mx, active ? IM_COL32_WHITE : (hov ? cAccentHov : cAccent));
					if (hov && imguiIo.MouseClicked[0]) Settings::mainMenuVisible = !Settings::mainMenuVisible;
					if (hov) drawList->AddText({ mousePos.x + 15.0f, mousePos.y + 15.0f }, IM_COL32_WHITE, "Menu");
				}
				// Cell 1 - Explorer
				{
					auto [mn, mx] = IconCell(1);
					bool hov = ImRect(mn, mx).Contains(mousePos);
					bool active = Settings::explorerWinVisible;
					ImU32 bg = active ? cAccentDim : (hov ? IM_COL32(40, 40, 50, 220) : IM_COL32(0,0,0,0));
					if (bg & 0xFF000000) drawList->AddRectFilled(mn, mx, bg, 6.0f);
					DrawSlidersIcon(mn, mx, active ? IM_COL32_WHITE : (hov ? cAccentHov : cAccent));
					if (hov && imguiIo.MouseClicked[0]) Settings::explorerWinVisible = !Settings::explorerWinVisible;
					if (hov) drawList->AddText({ mousePos.x + 15.0f, mousePos.y + 15.0f }, IM_COL32_WHITE, "Explorer");
				}
				// Cell 2 - ESP Preview (palette)
				{
					auto [mn, mx] = IconCell(2);
					bool hov = ImRect(mn, mx).Contains(mousePos);
					bool active = Settings::espPreviewOpened;
					ImU32 bg = active ? cAccentDim : (hov ? IM_COL32(40, 40, 50, 220) : IM_COL32(0,0,0,0));
					if (bg & 0xFF000000) drawList->AddRectFilled(mn, mx, bg, 6.0f);
					DrawPaletteIcon(mn, mx, active ? IM_COL32_WHITE : (hov ? cAccentHov : cAccent));
					if (hov && imguiIo.MouseClicked[0]) Settings::espPreviewOpened = !Settings::espPreviewOpened;
					if (hov) drawList->AddText({ mousePos.x + 15.0f, mousePos.y + 15.0f }, IM_COL32_WHITE, "ESP Preview");
				}
				// Cell 3 - Keybinds
				{
					auto [mn, mx] = IconCell(3);
					bool hov = ImRect(mn, mx).Contains(mousePos);
					bool active = Settings::keybindListVisible;
					ImU32 bg = active ? cAccentDim : (hov ? IM_COL32(40, 40, 50, 220) : IM_COL32(0,0,0,0));
					if (bg & 0xFF000000) drawList->AddRectFilled(mn, mx, bg, 6.0f);
					DrawKeyIcon(mn, mx, active ? IM_COL32_WHITE : (hov ? cAccentHov : cAccent));
					if (hov && imguiIo.MouseClicked[0]) Settings::keybindListVisible = !Settings::keybindListVisible;
					if (hov) drawList->AddText({ mousePos.x + 15.0f, mousePos.y + 15.0f }, IM_COL32_WHITE, "Keybinds");
				}
			}

			// Auto-rotate ESP gradient
			if (Settings::espEnabled && Settings::espAutoRotate && Settings::espGradientRotate)
			{
				Settings::espRotation += ImGui::GetIO().DeltaTime * Settings::espGradientSpeed * 60.0f;
				if (Settings::espRotation > 360.0f) Settings::espRotation -= 360.0f;
			}

			// Auto-rotate FOV gradient
			if (Settings::aimbotFOVEnabled && Settings::aimbotFOVAutoRotate && Settings::aimbotFOVGradientRotate)
			{
				Settings::aimbotFOVRotation += ImGui::GetIO().DeltaTime * Settings::aimbotFOVSpeed * 60.0f;
				if (Settings::aimbotFOVRotation > 360.0f) Settings::aimbotFOVRotation -= 360.0f;
			}

			if (Settings::mainMenuVisible)
			{
				ImDrawList* bg = ImGui::GetBackgroundDrawList();

				// ============== Dcus Logo behind the window (screen dim is already drawn earlier) ==============
				if (dcusLogoImg)
				{
					float lw = 380.0f;
					float lh = lw;
					if (dcusLogoImgH > 0)
						lh = lw * ((float)dcusLogoImgH / (float)dcusLogoImgW);
					float lx = (float)monitorWidth * 0.5f - lw * 0.5f;
					float ly = (float)monitorHeight * 0.5f - lh * 0.5f;
					bg->AddImage((void*)dcusLogoImg, { lx, ly }, { lx + lw, ly + lh },
						{ 0, 0 }, { 1, 1 }, IM_COL32(255, 255, 255, 170));
				}

				// ============== Vertical Main Window ==============
				const ImVec2 winSize{ 500.0f, 720.0f };
				ImGui::SetNextWindowSize(winSize, ImGuiCond_Always);
				ImGui::SetNextWindowPos(
					{ (float)monitorWidth * 0.5f - winSize.x * 0.5f, (float)monitorHeight * 0.5f - winSize.y * 0.5f },
					ImGuiCond_FirstUseEver);

				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
				ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 14.0f);
				ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));

				ImGui::Begin("DcusExternal", (bool*)0,
					ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoResize |
					ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar |
					ImGuiWindowFlags_NoScrollWithMouse);

				ImDrawList* dl = ImGui::GetWindowDrawList();
				ImVec2 wp = ImGui::GetWindowPos();
				ImVec2 ws = ImGui::GetWindowSize();
				ImVec2 wmax{ wp.x + ws.x, wp.y + ws.y };

				{
					// Matcha-style deep dark background
					dl->AddRectFilled(wp, wmax, IM_COL32(12, 12, 15, 255), 14.0f);
				}

				// High-grade outer glowing stroke
				dl->AddRect(wp, wmax, ACol(180), 14.0f, 0, 1.0f);
				dl->AddRect({ wp.x - 1.0f, wp.y - 1.0f }, { wmax.x + 1.0f, wmax.y + 1.0f }, ACol(60), 15.0f, 0, 1.0f);
				dl->AddRect({ wp.x - 3.0f, wp.y - 3.0f }, { wmax.x + 3.0f, wmax.y + 3.0f }, ACol(20), 17.0f, 0, 2.0f);

				const float HEADER_H = 34.0f;

				ImFont* font = ImGui::GetFont();
				float prevScale = font->Scale;
				font->Scale = 1.1f;
				ImGui::PushFont(font);
				const char* title = "Dcus Strix";
				ImVec2 ts = ImGui::CalcTextSize(title);
				float iconSz = 22.0f;
				float titleX = wp.x + 12.0f;
				float iconY = wp.y + (HEADER_H - iconSz) * 0.5f;
				float titleY = wp.y + (HEADER_H - ts.y) * 0.5f;
				if (dcusLogoImg) {
					dl->AddImage((void*)dcusLogoImg, { titleX, iconY }, { titleX + iconSz, iconY + iconSz },
						{ 0, 0 }, { 1, 1 }, IM_COL32(255, 255, 255, 230));
				}
				dl->AddText({ titleX + iconSz + 8.0f, titleY }, IM_COL32(245, 245, 250, 255), title);
				font->Scale = prevScale;
				ImGui::PopFont();

				dl->AddLine({ wp.x, wp.y + HEADER_H }, { wmax.x, wp.y + HEADER_H },
					IM_COL32(60, 60, 70, 200), 1.0f);

				const float TAB_BAR_Y = wp.y + HEADER_H + 2.0f;
				const float TAB_BAR_H = 24.0f;
				static const std::vector<std::string> tabs{ "Aiming", "Visuals", "Misc", "Output", "Settings", "Scripts", "Players" };

				float tabX = wp.x + 10.0f;
				float tabY = TAB_BAR_Y;
				for (size_t i = 0; i < tabs.size(); ++i)
				{
					ImVec2 lts = ImGui::CalcTextSize(tabs[i].c_str());
					float tabW = lts.x + 12.0f;
					// Wrap to next line if needed and adjust Y
					if (tabX + tabW > wmax.x - 10.0f && i > 0) {
						tabX = wp.x + 10.0f;
						tabY += TAB_BAR_H + 4.0f;
					}
					ImVec2 tmin{ tabX, tabY };
					ImVec2 tmax{ tabX + tabW, tabY + TAB_BAR_H };

					ImGui::SetCursorScreenPos(tmin);
					ImGui::PushID((int)i);
					ImGui::InvisibleButton("##tab", ImVec2(tabW, TAB_BAR_H));
					bool hov = ImGui::IsItemHovered();
					bool clk = ImGui::IsItemClicked();
					ImGui::PopID();
					bool active = (Settings::currentTab == tabs[i]);

					float textX = tmin.x + (tabW - lts.x) * 0.5f;
					float textY = tmin.y + (TAB_BAR_H - lts.y) * 0.5f;
					if (active)
					{
						// Accent glow behind text
						for (int g = 4; g > 0; --g) {
							float k = (float)g;
							dl->AddText({ textX, textY }, ACol((int)(25.0f * (1.0f - k / 5.0f))), tabs[i].c_str());
						}
						dl->AddText({ textX, textY }, ACol(255), tabs[i].c_str());
					}
					else
					{
						dl->AddText({ textX, textY },
							hov ? IM_COL32(255, 255, 255, 200) : IM_COL32(255, 255, 255, 100),
							tabs[i].c_str());
					}

					if (clk) Settings::currentTab = tabs[i];
					tabX += tabW + 6.0f;
				}
				// Divider below tabs (dynamic Y based on wrap)
				dl->AddLine({ wp.x, tabY + TAB_BAR_H + 4.0f }, { wmax.x, tabY + TAB_BAR_H + 4.0f },
					IM_COL32(50, 50, 60, 160), 1.0f);
				
				const float BODY_Y0 = tabY + TAB_BAR_H + 8.0f;
				const float BODY_PAD = 8.0f;
				ImVec2 bodyMin{ wp.x + 6.0f, BODY_Y0 };
				ImVec2 bodyMax{ wmax.x - 6.0f, wmax.y - 8.0f };

				// No panel background - clean inline content like reference

				ImGui::SetCursorScreenPos({ bodyMin.x + BODY_PAD, bodyMin.y + BODY_PAD });
				ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
				ImGui::BeginChild("##body",
					ImVec2(bodyMax.x - bodyMin.x - BODY_PAD * 2.0f, bodyMax.y - bodyMin.y - BODY_PAD * 2.0f),
					false,
					ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollWithMouse);

				// ===== Smooth scrolling (replaces native jerky wheel handling) =====
				{
					static std::unordered_map<std::string, float> scrollTargets;
					float& tgt = scrollTargets[Settings::currentTab];
					if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem))
					{
						float wheel = ImGui::GetIO().MouseWheel;
						if (wheel != 0.0f) tgt -= wheel * 60.0f;
					}
					float maxY = ImGui::GetScrollMaxY();
					if (tgt < 0.0f) tgt = 0.0f;
					if (tgt > maxY) tgt = maxY;
					float cur = ImGui::GetScrollY();
					float dt = ImGui::GetIO().DeltaTime;
					float lerpT = ImClamp(dt * 16.0f, 0.0f, 1.0f);
					float ny = cur + (tgt - cur) * lerpT;
					ImGui::SetScrollY(ny);
				}

				// Sync accent color every frame so theme changes apply immediately
				glowColor = ImColor(Settings::themeAccent.x, Settings::themeAccent.y, Settings::themeAccent.z, Settings::themeAccent.w);
				const ImU32 cAccent  = ACol(255);
				const ImU32 cAccent2 = AColShift(0.15f, 255);
				const ImU32 cText    = ImGui::ColorConvertFloat4ToU32(Settings::themeText);
				const ImU32 cSubText = ImGui::ColorConvertFloat4ToU32(Settings::themeSubText);
				const ImU32 cInput   = IM_COL32(30, 30, 35, 255);
				const ImU32 cInputHi = IM_COL32(42, 42, 48, 255);
				const ImU32 cBorder  = ACol(150);

				auto Label = [&](const char* t) {
					ImDrawList* d = ImGui::GetWindowDrawList();
					ImVec2 p = ImGui::GetCursorScreenPos();
					ImVec2 sz = ImGui::CalcTextSize(t);
					d->AddText(p, cSubText, t);
					ImGui::Dummy(ImVec2(sz.x, sz.y + 2.0f));
				};

				// ===== Groupbox state (cached-height, no ChannelsSplit -> no popup conflicts / no abort) =====
				static std::unordered_map<ImGuiID, float> gbHeightCache;
				ImVec2 gbStartPos{};
				float  gbWidth = 0.0f;
				ImGuiID gbCurId = 0;

				auto BeginGroupbox = [&](const char* titleStr) {
					ImGui::PushID(titleStr);
					ImGui::Spacing();

					gbCurId = ImGui::GetID(titleStr);
					gbStartPos = ImGui::GetCursorScreenPos();
					gbWidth = ImGui::GetContentRegionAvail().x;

					const float HEAD_H = 22.0f;
					const float ROUND = 4.0f;

					float cachedBodyH = 60.0f;
					auto it = gbHeightCache.find(gbCurId);
					if (it != gbHeightCache.end()) cachedBodyH = it->second;

					ImVec2 pmin = gbStartPos;
					ImVec2 pmax = { pmin.x + gbWidth, pmin.y + cachedBodyH };

					ImDrawList* d = ImGui::GetWindowDrawList();

					// Background and Full border (Stroke)
					d->AddRectFilled(pmin, pmax, IM_COL32(15, 15, 18, 255), ROUND);
					d->AddRect(pmin, pmax, IM_COL32(50, 50, 60, 255), ROUND, 0, 1.0f);

					// Title text
					ImVec2 ts2 = ImGui::CalcTextSize(titleStr);
					d->AddText({ pmin.x + 10.0f, pmin.y + (HEAD_H - ts2.y) * 0.5f },
						IM_COL32(230, 230, 240, 255), titleStr);
					
					// Line extending from title
					d->AddLine({ pmin.x + 10.0f + ts2.x + 6.0f, pmin.y + HEAD_H * 0.5f },
						{ pmax.x - 10.0f, pmin.y + HEAD_H * 0.5f }, IM_COL32(60, 60, 70, 180), 1.0f);

					ImGui::Dummy(ImVec2(0, HEAD_H + 4.0f));
					ImGui::Indent(10.0f);
				};

				auto EndGroupbox = [&]() {
					ImGui::Unindent(10.0f);
					ImGui::Dummy(ImVec2(0, 6.0f));

					float endY = ImGui::GetCursorScreenPos().y;
					float h = endY - gbStartPos.y - 2.0f;
					if (h < 30.0f) h = 30.0f;
					gbHeightCache[gbCurId] = h;

					ImGui::PopID();
				};

				// Backwards-compatible Section name -> single-line header within current group
				auto Section = [&](const char* titleStr) {
					ImGui::Spacing();
					ImVec2 sp = ImGui::GetCursorScreenPos();
					float w = ImGui::GetContentRegionAvail().x;
					ImVec2 ts2 = ImGui::CalcTextSize(titleStr);
					ImDrawList* d = ImGui::GetWindowDrawList();
					d->AddText({ sp.x, sp.y }, cAccent, titleStr);
					d->AddLine({ sp.x + ts2.x + 8.0f, sp.y + ts2.y * 0.5f },
						{ sp.x + w, sp.y + ts2.y * 0.5f }, cBorder, 1.0f);
					ImGui::Dummy(ImVec2(0, ts2.y + 6.0f));
				};
				auto Toggle = [&](const char* label, bool* v) {
					ImGuiID id = ImGui::GetID(label);
					ImGui::PushID(label);
					float w = ImGui::GetContentRegionAvail().x;
					float h = 20.0f;
					ImVec2 p = ImGui::GetCursorScreenPos();
					ImGui::InvisibleButton("##t", ImVec2(w, h));
					if (ImGui::IsItemClicked()) *v = !*v;
					
					float t = Anim(id, *v, Settings::animationSpeed);
					ImDrawList* d = ImGui::GetWindowDrawList();
					
					float boxSize = 13.0f;
					float boxY = p.y + (h - boxSize) * 0.5f;
					ImVec2 bmin{ p.x, boxY };
					ImVec2 bmax{ p.x + boxSize, boxY + boxSize };

					// Animated background (interpolating from dark to accent)
					ImU32 bgCol = AColMix(1.0f - t, IM_COL32(25, 25, 30, 255));
					d->AddRectFilled(bmin, bmax, bgCol, 3.0f);

					// Animated glow
					if (t > 0.01f) {
						for (int g = 1; g <= 3; ++g)
							d->AddRect(bmin, bmax, ACol((int)(45.0f * t / g)), 3.0f, 0, (float)g * 1.5f);
					}

					// Full outline (Stroke)
					d->AddRect(bmin, bmax, AColMix(1.0f - t, IM_COL32(60, 60, 70, 255)), 3.0f, 0, 1.0f);

					ImVec2 ts2 = ImGui::CalcTextSize(label);
					d->AddText({ p.x + boxSize + 10.0f, p.y + (h - ts2.y) * 0.5f }, 
						AColMix(1.0f - t, IM_COL32(255, 255, 255, 255)), label);
					
					ImGui::PopID();
				};
				auto Slider = [&](const char* idStr, float* v, float vmin, float vmax, const char* fmt) {
					ImGuiID id = ImGui::GetID(idStr);
					ImGui::PushID(idStr);
					float w = ImGui::GetContentRegionAvail().x;
					float h = 20.0f;
					float trackH = 10.0f;
					ImVec2 p = ImGui::GetCursorScreenPos();
					
					char buf[64]; snprintf(buf, sizeof(buf), fmt, *v);
					ImVec2 ts2 = ImGui::CalcTextSize(buf);
					float sliderW = w - ts2.x - 14.0f;
					
					ImGui::InvisibleButton("##s", ImVec2(w, h));
					bool hovered = ImGui::IsItemHovered();
					bool held = ImGui::IsItemActive() || (hovered && ImGui::IsMouseDown(ImGuiMouseButton_Left));
					if (held) {
						float mouseT = ImClamp((ImGui::GetIO().MousePos.x - p.x) / sliderW, 0.0f, 1.0f);
						*v = vmin + (vmax - vmin) * mouseT;
					}

					float t = (vmax > vmin) ? ImClamp((*v - vmin) / (vmax - vmin), 0.0f, 1.0f) : 0.0f;
					float animT = Anim(id, true, Settings::animationSpeed); // Keep it updating
					// We use another animation entry for the visual slider position to make it smooth
					static std::map<ImGuiID, float> visualT;
					visualT[id] = ImLerp(visualT[id], t, ImGui::GetIO().DeltaTime * Settings::animationSpeed);
					float vt = visualT[id];

					ImDrawList* d = ImGui::GetWindowDrawList();
					float cy = p.y + h * 0.5f;
					ImVec2 tmin{ p.x, cy - trackH * 0.5f };
					ImVec2 tmax{ p.x + sliderW, cy + trackH * 0.5f };

					d->AddRectFilled(tmin, tmax, IM_COL32(25, 25, 30, 255), trackH * 0.5f);
					d->AddRect(tmin, tmax, IM_COL32(60, 60, 70, 255), trackH * 0.5f, 0, 1.0f);

					if (vt > 0.0f) {
						d->AddRectFilled(tmin, { p.x + sliderW * vt, tmax.y }, cAccent, trackH * 0.5f);
					}

					// Vertical "Nozzle" Handle
					float handleW = 6.0f, handleH = 14.0f;
					// Offset X to prevent popping out at min/max
					float hx = p.x + (sliderW * vt);
					ImVec2 hmin{ hx - handleW * 0.5f, cy - handleH * 0.5f };
					ImVec2 hmax{ hx + handleW * 0.5f, cy + handleH * 0.5f };
					
					d->AddRectFilled(hmin, hmax, IM_COL32(240, 240, 245, 255), 2.0f);
					d->AddRect(hmin, hmax, IM_COL32(40, 40, 45, 255), 2.0f, 0, 1.0f);

					d->AddText({ p.x + sliderW + 8.0f, p.y + (h - ts2.y) * 0.5f }, IM_COL32(220, 220, 230, 255), buf);
					ImGui::PopID();
				};
				auto SliderI = [&](const char* idStr, int* v, int vmin, int vmax, const char* fmt) {
					ImGuiID id = ImGui::GetID(idStr);
					ImGui::PushID(idStr);
					float w = ImGui::GetContentRegionAvail().x;
					float h = 20.0f;
					float trackH = 10.0f;
					char buf[64]; snprintf(buf, sizeof(buf), fmt, *v);
					ImVec2 ts2 = ImGui::CalcTextSize(buf);
					float sliderW = w - ts2.x - 14.0f;
					ImVec2 p = ImGui::GetCursorScreenPos();
					ImGui::InvisibleButton("##si", ImVec2(w, h));
					bool hovered = ImGui::IsItemHovered();
					bool held = ImGui::IsItemActive() || (hovered && ImGui::IsMouseDown(ImGuiMouseButton_Left));
					if (held) {
						float mouseT = ImClamp((ImGui::GetIO().MousePos.x - p.x) / sliderW, 0.0f, 1.0f);
						*v = vmin + (int)((vmax - vmin) * mouseT + 0.5f);
					}
					
					float t = (vmax > vmin) ? ImClamp((*v - vmin) / (float)(vmax - vmin), 0.0f, 1.0f) : 0.0f;
					static std::map<ImGuiID, float> visualT;
					visualT[id] = ImLerp(visualT[id], t, ImGui::GetIO().DeltaTime * Settings::animationSpeed);
					float vt = visualT[id];

					ImDrawList* d = ImGui::GetWindowDrawList();
					float cy = p.y + h * 0.5f;
					ImVec2 tmin{ p.x, cy - trackH * 0.5f };
					ImVec2 tmax{ p.x + sliderW, cy + trackH * 0.5f };

					d->AddRectFilled(tmin, tmax, IM_COL32(25, 25, 30, 255), trackH * 0.5f);
					d->AddRect(tmin, tmax, IM_COL32(60, 60, 70, 255), trackH * 0.5f, 0, 1.0f);

					if (vt > 0.0f) {
						d->AddRectFilled(tmin, { p.x + sliderW * vt, tmax.y }, cAccent, trackH * 0.5f);
					}

					float handleW = 6.0f, handleH = 14.0f;
					float hx = p.x + (sliderW * vt);
					ImVec2 hmin{ hx - handleW * 0.5f, cy - handleH * 0.5f };
					ImVec2 hmax{ hx + handleW * 0.5f, cy + handleH * 0.5f };
					
					d->AddRectFilled(hmin, hmax, IM_COL32(240, 240, 245, 255), 2.0f);
					d->AddRect(hmin, hmax, IM_COL32(40, 40, 45, 255), 2.0f, 0, 1.0f);

					d->AddText({ p.x + sliderW + 8.0f, p.y + (h - ts2.y) * 0.5f }, IM_COL32(220, 220, 230, 255), buf);
					ImGui::PopID();
				};
				auto Combo = [&](const char* idStr, std::string* val, const std::vector<std::string>& opts) {
					ImGuiID id = ImGui::GetID(idStr);
					ImGui::PushID(idStr);
					float w = ImGui::GetContentRegionAvail().x;
					float h = 26.0f;
					ImVec2 p = ImGui::GetCursorScreenPos();
					bool clicked = ImGui::InvisibleButton("##cb", ImVec2(w, h));
					bool hov = ImGui::IsItemHovered();
					ImDrawList* d = ImGui::GetWindowDrawList();
					
					float t = Anim(id, hov, Settings::animationSpeed);

					// Stroke and background (animated hover)
					ImU32 bgCol = AColMix(1.0f - (t * 0.3f), IM_COL32(25, 25, 30, 255));
					d->AddRectFilled(p, { p.x + w, p.y + h }, bgCol, 4.0f);
					d->AddRect(p, { p.x + w, p.y + h }, AColMix(1.0f - t, IM_COL32(60, 60, 70, 255)), 4.0f, 0, 1.0f);

					const char* disp = val->empty() ? "---" : val->c_str();
					ImVec2 ts2 = ImGui::CalcTextSize(disp);
					d->AddText({ p.x + 10.0f, p.y + (h - ts2.y) * 0.5f }, AColMix(1.0f - t, IM_COL32(255, 255, 255, 255)), disp);
					
					// Arrow
					float chx = p.x + w - 14.0f, chy = p.y + h * 0.5f;
					d->AddTriangleFilled({ chx - 4, chy - 2 }, { chx + 4, chy - 2 }, { chx, chy + 3 }, AColMix(1.0f - t, IM_COL32(180, 180, 190, 255)));
					
					ImGuiID popId = ImGui::GetID("##cbpop");
					if (clicked) ImGui::OpenPopupEx(popId);
					ImGui::SetNextWindowPos({ p.x, p.y + h + 2.0f });
					ImGui::SetNextWindowSize({ w, 0 });
					ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4, 4));
					ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 4.0f);
					ImGui::PushStyleColor(ImGuiCol_PopupBg, ImGui::ColorConvertU32ToFloat4(IM_COL32(20, 20, 24, 255)));
					ImGui::PushStyleColor(ImGuiCol_Border, ImGui::ColorConvertU32ToFloat4(IM_COL32(60, 60, 70, 255)));
					if (ImGui::BeginPopupEx(popId, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize)) {
						for (size_t i = 0; i < opts.size(); ++i) {
							ImGui::PushID((int)i);
							ImVec2 ip = ImGui::GetCursorScreenPos();
							ImVec2 iSz{ w - 8.0f, 22.0f };
							bool ic = ImGui::InvisibleButton("##it", iSz);
							bool ih = ImGui::IsItemHovered();
							bool sel = (*val == opts[i]);
							ImDrawList* idl = ImGui::GetWindowDrawList();
							if (sel) idl->AddRectFilled(ip, { ip.x + iSz.x, ip.y + iSz.y }, AColShift(-0.25f, 200), 3.0f);
							else if (ih) idl->AddRectFilled(ip, { ip.x + iSz.x, ip.y + iSz.y }, IM_COL32(40, 40, 48, 255), 3.0f);
							ImVec2 ots = ImGui::CalcTextSize(opts[i].c_str());
							idl->AddText({ ip.x + 8.0f, ip.y + (iSz.y - ots.y) * 0.5f }, IM_COL32(255, 255, 255, 255), opts[i].c_str());
							if (ic) { *val = opts[i]; ImGui::CloseCurrentPopup(); }
							ImGui::PopID();
						}
						ImGui::EndPopup();
					}
					ImGui::PopStyleColor(2);
					ImGui::PopStyleVar(2);
					ImGui::PopID();
				};
				auto ColorBtn = [&](const char* idStr, ImVec4* col) {
					ImGui::PushID(idStr);
					float sz = 20.0f;
					ImVec2 p = ImGui::GetCursorScreenPos();
					bool clicked = ImGui::InvisibleButton("##cl", ImVec2(sz, sz));
					ImDrawList* d = ImGui::GetWindowDrawList();
					d->AddRectFilled(p, { p.x + sz, p.y + sz }, ImGui::ColorConvertFloat4ToU32(*col), 4.0f);
					d->AddRect(p, { p.x + sz, p.y + sz }, cBorder, 4.0f, 0, 1.0f);
					ImGuiID id = ImGui::GetID("##clpop");
					if (clicked) ImGui::OpenPopupEx(id);
					ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));
					if (ImGui::BeginPopupEx(id, ImGuiWindowFlags_AlwaysAutoResize)) {
						ImGui::ColorPicker4("##pck", (float*)col,
							ImGuiColorEditFlags_AlphaBar |
							ImGuiColorEditFlags_AlphaPreviewHalf |
							ImGuiColorEditFlags_DisplayRGB |
							ImGuiColorEditFlags_DisplayHex |
							ImGuiColorEditFlags_PickerHueBar);
						ImGui::EndPopup();
					}
					ImGui::PopStyleVar();
					ImGui::PopID();
				};
				auto Btn = [&](const char* label) -> bool {
					ImGui::PushID(label);
					float w = ImGui::GetContentRegionAvail().x;
					float h = 26.0f;
					ImVec2 p = ImGui::GetCursorScreenPos();
					bool clk = ImGui::InvisibleButton("##bt", ImVec2(w, h));
					bool hov = ImGui::IsItemHovered();
					bool held = ImGui::IsItemActive();
					ImDrawList* d = ImGui::GetWindowDrawList();
					ImU32 bg = held ? AColShift(-0.1f, 230) : (hov ? IM_COL32(45, 45, 55, 255) : IM_COL32(30, 30, 36, 255));
					d->AddRectFilled(p, { p.x + w, p.y + h }, bg, 4.0f);
					d->AddRect(p, { p.x + w, p.y + h }, hov ? cAccent : IM_COL32(65, 65, 75, 255), 4.0f, 0, 1.0f);
					ImVec2 ts2 = ImGui::CalcTextSize(label);
					d->AddText({ p.x + (w - ts2.x) * 0.5f, p.y + (h - ts2.y) * 0.5f }, IM_COL32(230, 230, 240, 255), label);
					ImGui::PopID();
					return clk;
				};
				auto Input = [&](const char* idStr, char* buf, size_t n) {
					float w = ImGui::GetContentRegionAvail().x;
					float h = 26.0f;
					ImVec2 p = ImGui::GetCursorScreenPos();
					ImDrawList* d = ImGui::GetWindowDrawList();
					d->AddRectFilled(p, { p.x + w, p.y + h }, IM_COL32(25, 25, 30, 255), 4.0f);
					d->AddRect(p, { p.x + w, p.y + h }, IM_COL32(60, 60, 70, 255), 4.0f, 0, 1.0f);
					ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0,0,0,0));
					ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0,0,0,0));
					ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0,0,0,0));
					ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0,0,0,0));
					ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 5));
					ImGui::PushItemWidth(w);
					ImGui::SetCursorScreenPos({ p.x, p.y });
					ImGui::InputText(idStr, buf, n);
					ImGui::PopItemWidth();
					ImGui::PopStyleVar();
					ImGui::PopStyleColor(4);
				};
				auto Hot = [&](const char* idStr, int* k) {
					float w = 100.0f, h = 24.0f;
					ImVec2 p = ImGui::GetCursorScreenPos();
					ImDrawList* d = ImGui::GetWindowDrawList();
					d->AddRectFilled(p, { p.x + w, p.y + h }, IM_COL32(25, 25, 30, 255), 4.0f);
					d->AddRect(p, { p.x + w, p.y + h }, IM_COL32(60, 60, 70, 255), 4.0f, 0, 1.0f);
					
					std::string kn = GetKeyName(*k);
					ImVec2 ksz = ImGui::CalcTextSize(kn.c_str());
					d->AddText({ p.x + (w - ksz.x) * 0.5f, p.y + (h - ksz.y) * 0.5f }, cAccent, kn.c_str());

					ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0,0,0,0));
					ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0,0,0,0));
					ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0,0,0,0));
					ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0,0,0,0));
					ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0,0,0,0)); // Hide original text
					ImGui::SetCursorScreenPos({ p.x, p.y });
					ImGui::Hotkey(k, ImVec2(w, h));
					ImGui::PopStyleColor(5);
				};

				float colW = (ImGui::GetContentRegionAvail().x - 10.0f) * 0.5f;
				auto BeginColumn = [&](const char* id, float w) {
					ImGui::BeginChild(id, ImVec2(w, 0), false, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar);
				};
				auto EndColumn = [&]() {
					ImGui::EndChild();
				};

				// ---------- TAB CONTENT ----------
				if (Settings::currentTab == "Aiming")
				{
					BeginColumn("##left", colW);
					{
						BeginGroupbox("Aimbot");
						Toggle("Enabled", &Settings::aimbotEnabled);
						Label("Aimbot Mode");
						static std::vector<std::string> aimModes{ "Hold", "Toggle" };
						Combo("##aimmode", &Settings::aimbotMode, aimModes);
						
						Toggle("Prediction", &Settings::aimbotPredictionEnabled);
						Toggle("Sticky Aim", &Settings::aimbotStickyAim);
						Toggle("Ignore Whitelist", &Settings::whitelistIgnoreAimbot);
						Label("Lock Part"); Combo("##lp", &Settings::aimbotLockPart, aimbotLockPartsR6);
						Label("Smoothness"); Slider("##sm", &Settings::aimbotStrenght, 0.01f, 1.0f, "%.2f");
						Label("Prediction X"); Slider("##px", &Settings::aimbotPredictionX, 1.0f, 50.0f, "%.0f");
						Label("Prediction Y"); Slider("##py", &Settings::aimbotPredictionY, 1.0f, 50.0f, "%.0f");
						Label("Key"); ImGui::SameLine(); Hot("##akb", &Settings::aimbotKey);
						EndGroupbox();

						BeginGroupbox("Triggerbot");
						Toggle("Enabled", &Settings::triggerbotEnabled);
						Toggle("Indicate Click", &Settings::triggerbotIndicateClicking);
						Label("Trigger Part"); Combo("##tp", &Settings::triggerbotTriggerPart, aimbotLockPartsR6);
						Label("Detection Radius"); Slider("##dr", &Settings::triggerbotDetectionRadius, 1.0f, 100.0f, "%.1f");
						Label("Key"); ImGui::SameLine(); Hot("##tkb", &Settings::triggerbotKey);
						EndGroupbox();
					}
					EndColumn();
					ImGui::SameLine();
					BeginColumn("##right", colW);
					{
						BeginGroupbox("FOV");
						Toggle("Show Circle", &Settings::aimbotFOVEnabled);
						Toggle("Filled", &Settings::aimbotFOVFilled);
						Toggle("Gradient", &Settings::aimbotFOVGradient);
						Toggle("Gradient Rotate", &Settings::aimbotFOVGradientRotate);
						Toggle("Auto Rotate", &Settings::aimbotFOVAutoRotate);
						Label("FOV Radius"); Slider("##fr", &Settings::aimbotFOVRadius, 10.0f, 500.0f, "%.0f");
						Label("Rotation Speed"); Slider("##fos", &Settings::aimbotFOVSpeed, 0.1f, 10.0f, "%.1fx");
						if (!Settings::aimbotFOVAutoRotate) {
							Label("Rotation Angle"); Slider("##fora", &Settings::aimbotFOVRotation, 0.0f, 360.0f, "%.0f deg");
						}
						Label("Color"); ImGui::SameLine(); ColorBtn("##fc", &Settings::aimbotFovColor);
						EndGroupbox();

						BeginGroupbox("Silent Aim");
						Toggle("Enabled", &Settings::silentAimEnabled);
						Label("Lock Part"); Combo("##slp", &Settings::silentAimLockPart, aimbotLockPartsR6);
						Label("FOV Radius"); Slider("##sfr", &Settings::silentAimFOVRadius, 10.0f, 1000.0f, "%.0f");
						EndGroupbox();
					}
					EndColumn();
				}
				else if (Settings::currentTab == "Visuals")
				{
					BeginColumn("##left", colW);
					{
						BeginGroupbox("ESP");
						Toggle("Enabled", &Settings::espEnabled);
						Toggle("Filled", &Settings::espFilled);
						Toggle("Gradient", &Settings::espGradient);
						Toggle("Gradient Rotate", &Settings::espGradientRotate);
						Toggle("Auto Rotate", &Settings::espAutoRotate);
						Label("Rotation Speed"); Slider("##rs", &Settings::espGradientSpeed, 0.1f, 10.0f, "%.1fx");
						if (!Settings::espAutoRotate) {
							Label("Rotation Angle"); Slider("##ra", &Settings::espRotation, 0.0f, 360.0f, "%.0f deg");
						}
						Toggle("Show Name", &Settings::espShowName);
						Toggle("Show Distance", &Settings::espShowDistance);
						Toggle("Show Health", &Settings::espShowHealth);
						Toggle("Ignore Dead", &Settings::espIgnoreDeadPlrs);
						Label("ESP Type"); Combo("##et", &Settings::espType, espTypes);
						Label("Max Distance"); SliderI("##dist", &Settings::espDistance, 0, 500, "%d");
						Label("Color"); ImGui::SameLine(); ColorBtn("##ec", &Settings::espColor);
						if (Btn("Open ESP Preview")) Settings::espPreviewOpened = !Settings::espPreviewOpened;
						if (Btn("Reset Element Positions")) {
							Settings::espNameOffset = ImVec2(0, 0);
							Settings::espDistOffset = ImVec2(0, 0);
							Settings::espHealthOffset = ImVec2(0, 0);
						}
						EndGroupbox();
					}
					EndColumn();
					ImGui::SameLine();
					BeginColumn("##right", colW);
					{
						BeginGroupbox("Tracers");
						Toggle("Enabled", &Settings::tracersEnabled);
						Label("Tracer Type"); Combo("##tt", &Settings::tracerType, tracerTypes);
						Label("Color"); ImGui::SameLine(); ColorBtn("##tc", &Settings::tracerColor);
						EndGroupbox();
					}
					EndColumn();
				}
				else if (Settings::currentTab == "Misc")
				{
					BeginColumn("##left", colW);
					{
						BeginGroupbox("Player");
						Input("##pn", Settings::othersRobloxPlr, 30);
						if (Btn("Spectate")) {
							RBX::Memory::write<void*>((void*)((uintptr_t)camera.address + Offsets::CameraSubject),
								workspace.findFirstChild(std::string(Settings::othersRobloxPlr)).address);
						}
						if (Btn("Stop Spectate")) {
							RBX::Memory::write<void*>((void*)((uintptr_t)camera.address + Offsets::CameraSubject), humanoid.address);
						}
						if (Btn("Teleport to Player")) {
							RBX::Instance plr{ players.findFirstChild(Settings::othersRobloxPlr) };
							RBX::Instance plrMi{ plr.getModelInstance() };
							RBX::Instance plrHrp{ plrMi.findFirstChild("HumanoidRootPart") };
							RBX::Memory::write<RBX::Vector3>((void*)((uintptr_t)hrp.getPrimitive() + Offsets::Position), plrHrp.getPosition());
						}
						EndGroupbox();

						BeginGroupbox("Teleport");
						Slider("##tx", &Settings::othersTeleportPos.x, -10000.0f, 10000.0f, "X: %.0f");
						Slider("##ty", &Settings::othersTeleportPos.y, -10000.0f, 10000.0f, "Y: %.0f");
						Slider("##tz", &Settings::othersTeleportPos.z, -10000.0f, 10000.0f, "Z: %.0f");
						if (Btn("Teleport to coordinates")) {
							RBX::Memory::write<RBX::Vector3>((void*)((uintptr_t)hrp.getPrimitive() + Offsets::Position), Settings::othersTeleportPos);
						}
						EndGroupbox();
					}
					EndColumn();
					ImGui::SameLine();
					BeginColumn("##right", colW);
					{
						BeginGroupbox("Stats");
						Label("WalkSpeed"); SliderI("##ws", &Settings::walkSpeedSet, 0, 1000, "%d");
						if (Btn("Set WalkSpeed")) { RBX::setWalkSpeed(humanoid, (float)Settings::walkSpeedSet); }
						Label("JumpPower"); SliderI("##jp", &Settings::jumpPowerSet, 0, 1000, "%d");
						if (Btn("Set JumpPower")) { RBX::setJumpPower(humanoid, (float)Settings::jumpPowerSet); }
						EndGroupbox();

						BeginGroupbox("Movement");
						Toggle("Fly", &Settings::flyEnabled);
						Label("Fly Key"); ImGui::SameLine(); Hot("##fkb", &Settings::flyKey);
						Toggle("Noclip", &Settings::noclipEnabled);
						EndGroupbox();

						BeginGroupbox("Orbit");
						if (Btn(Settings::orbitEnabled ? "Stop Orbiting" : "Start Orbiting")) {
							Settings::orbitEnabled = !Settings::orbitEnabled;
						}
						EndGroupbox();
					}
					EndColumn();
				}
				else if (Settings::currentTab == "Output")
				{
					BeginColumn("##left", colW);
					{
						BeginGroupbox("Console Output");
						{
							auto snap = BootLog::snapshot();
							float consoleH = ImGui::GetContentRegionAvail().y - 10.0f;
							ImGui::BeginChild("##console", ImVec2(0, consoleH), true);
							for (const auto& line : snap) {
								ImGui::TextUnformatted(line.c_str());
							}
							ImGui::EndChild();
						}
						EndGroupbox();
					}
					EndColumn();
					ImGui::SameLine();
					BeginColumn("##right", colW);
					{
						BeginGroupbox("System Info");
						Label("Dcus External v0.7");
						Label("BootLog active");
						Label("Console forwarding enabled");
						EndGroupbox();
					}
					EndColumn();
				}
				else if (Settings::currentTab == "Settings")
				{
					BeginColumn("##left", colW);
					{
						BeginGroupbox("Config");
						static std::vector<std::string> cfgFiles;
						static std::string selectedCfg;
						static bool cfgScanned = false;
						auto rescanConfigs = [&]() {
							cfgFiles.clear();
							try {
								for (const auto& e : std::filesystem::directory_iterator(std::filesystem::current_path())) {
									if (!e.is_regular_file()) continue;
									auto p = e.path();
									if (p.extension() != ".json") continue;
									std::string name = p.stem().string();
									if (name == "settings" || name == "DcusSettings") continue;
									cfgFiles.push_back(name);
								}
								std::sort(cfgFiles.begin(), cfgFiles.end());
							} catch (...) {}
							if (!cfgFiles.empty() && std::find(cfgFiles.begin(), cfgFiles.end(), selectedCfg) == cfgFiles.end())
								selectedCfg = cfgFiles.front();
							if (cfgFiles.empty()) selectedCfg.clear();
						};
						if (!cfgScanned) { rescanConfigs(); cfgScanned = true; }

						Label("Available");
						if (cfgFiles.empty()) {
							static std::vector<std::string> empty{ "(no configs found)" };
							static std::string emptyPick = "(no configs found)";
							Combo("##cfgsel", &emptyPick, empty);
						} else {
							Combo("##cfgsel", &selectedCfg, cfgFiles);
						}
						if (Btn("Load Selected")) {
							if (!selectedCfg.empty() && LoadFullConfig(selectedCfg)) {
								strncpy_s(Settings::configFileName, sizeof(Settings::configFileName), selectedCfg.c_str(), _TRUNCATE);
								glowColor = ImColor(Settings::themeAccent.x, Settings::themeAccent.y,
									Settings::themeAccent.z, Settings::themeAccent.w);
							}
						}
						if (Btn("Refresh List")) { rescanConfigs(); }

						Label("Save As");
						Input("##cfg", Settings::configFileName, 30);
						if (Btn("Save Config")) {
							std::string name = Settings::configFileName[0] ? Settings::configFileName : "default";
							if (SaveFullConfig(name)) {
								rescanConfigs();
								selectedCfg = name;
							}
						}
						EndGroupbox();

						BeginGroupbox("General");
						{
							int prevKey = Settings::toggleGuiKey;
							Toggle("Streamproof", &Settings::streamproofEnabled);
							Toggle("Require Roblox focus", &Settings::rbxWindowNeedsToBeSelected);
							Label("Main Loop Delay (ms)"); SliderI("##mld", &Settings::mainLoopDelay, 1, 50, "%d ms");
							Label("Toggle GUI Key"); ImGui::SameLine(); Hot("##tgk", &Settings::toggleGuiKey);
							if (prevKey != Settings::toggleGuiKey) SaveDcusSettings();
							
							ImGui::Spacing();
							Toggle("Show Explorer", &Settings::explorerWinVisible);
							Toggle("Show Keybind List", &Settings::keybindListVisible);
						}
						EndGroupbox();
					}
					EndColumn();
					ImGui::SameLine();
					BeginColumn("##right", colW);
					{
						BeginGroupbox("Theme");
						{
							ImVec4 prevAcc = Settings::themeAccent;
							ImVec4 prevBgT = Settings::themeBgTop;
							ImVec4 prevBgB = Settings::themeBgBot;
							ImVec4 prevTxt = Settings::themeText;
							ImVec4 prevSub = Settings::themeSubText;
							int prevTgl = Settings::toggleGuiKey;

							Label("Accent");      ImGui::SameLine(); ColorBtn("##ac", &Settings::themeAccent);
							Label("Background Top");   ImGui::SameLine(); ColorBtn("##bt", &Settings::themeBgTop);
							Label("Background Bottom");ImGui::SameLine(); ColorBtn("##bb", &Settings::themeBgBot);
							Label("Text Color");       ImGui::SameLine(); ColorBtn("##tc", &Settings::themeText);
							Label("Sub Text Color");   ImGui::SameLine(); ColorBtn("##stc", &Settings::themeSubText);

							ImGui::Spacing();
							Label("Animation Speed"); Slider("##anispd", &Settings::animationSpeed, 1.0f, 30.0f, "%.1f");
							Label("Feature List Pos");
							static std::vector<std::string> posOpts{ "Top Center", "Top Left", "Top Right", "Bottom Center", "Bottom Left", "Bottom Right" };
							Combo("##flpos", &Settings::activeListPosition, posOpts);

							Label("Overlay Effect");
							static std::vector<std::string> effects{ "None", "Snow", "Rain" };
							Combo("##ovleff", &Settings::overlayEffect, effects);

							glowColor = ImColor(Settings::themeAccent.x, Settings::themeAccent.y,
								Settings::themeAccent.z, Settings::themeAccent.w);

							auto neq = [](const ImVec4& a, const ImVec4& b) {
								return a.x != b.x || a.y != b.y || a.z != b.z || a.w != b.w;
							};
							if (neq(prevAcc, Settings::themeAccent) || neq(prevBgT, Settings::themeBgTop) ||
								neq(prevBgB, Settings::themeBgBot) || neq(prevTxt, Settings::themeText) ||
								neq(prevSub, Settings::themeSubText) || prevTgl != Settings::toggleGuiKey)
							{
								SaveDcusSettings();
							}
							if (Btn("Reset to Default Pink")) {
								Settings::themeAccent = { 1.00f, 0.35f, 0.55f, 0.90f };
								glowColor = ImColor(Settings::themeAccent.x, Settings::themeAccent.y,
									Settings::themeAccent.z, Settings::themeAccent.w);
								SaveDcusSettings();
							}
						}
						EndGroupbox();

						BeginGroupbox("Dcus Page");
						{
							const char* url = "https://guns.lol/dcusz";
							Label(url);
							if (Btn("Open in Browser")) {
								ShellExecuteA(NULL, "open", url, NULL, NULL, SW_SHOWNORMAL);
							}
							if (Btn("Copy URL")) {
								if (OpenClipboard(NULL)) {
									EmptyClipboard();
									size_t sz = strlen(url) + 1;
									HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, sz);
									if (h) {
										memcpy(GlobalLock(h), url, sz);
										GlobalUnlock(h);
										SetClipboardData(CF_TEXT, h);
									}
									CloseClipboard();
								}
							}
						}
						EndGroupbox();

						BeginGroupbox("Exit");
						if (Btn("Quit")) {
							SaveDcusSettings();
							RBX::Memory::detach();
							renderer.Shutdown();
							return 0;
						}
						EndGroupbox();
					}
					EndColumn();
				}
				else if (Settings::currentTab == "Scripts")
				{
					BeginColumn("##left", colW);
					{
						BeginGroupbox("Editor");
						Label("Script Viewer coming soon...");
						EndGroupbox();
					}
					EndColumn();
					ImGui::SameLine();
					BeginColumn("##right", colW);
					{
						BeginGroupbox("Controls");
						Label("No scripts loaded.");
						EndGroupbox();
					}
					EndColumn();
				}
				else if (Settings::currentTab == "Players")
				{
					BeginColumn("##left", colW);
					{
						BeginGroupbox("Server Players");
						ImGui::BeginChild("##sp", ImVec2(0, 180), true);
						int idx = 0;
						for (RBX::Instance plr : playersList) {
							std::string n = plr.name();
							if (n.empty() || n == localPlayer.name()) continue;
							ImGui::PushID(idx++);
							if (ImGui::Selectable(n.c_str(), Settings::selectedWhitelistPlayer == n))
								Settings::selectedWhitelistPlayer = n;
							ImGui::PopID();
						}
						ImGui::EndChild();
						if (Btn("Add to Whitelist") && !Settings::selectedWhitelistPlayer.empty()) {
							if (!IsPlayerWhitelisted(Settings::selectedWhitelistPlayer))
								Settings::whitelistPlayers.push_back(Settings::selectedWhitelistPlayer);
						}
						EndGroupbox();
					}
					EndColumn();
					ImGui::SameLine();
					BeginColumn("##right", colW);
					{
						BeginGroupbox("Whitelisted");
						ImGui::BeginChild("##wp", ImVec2(0, 180), true);
						int removeIdx = -1;
						for (size_t i = 0; i < Settings::whitelistPlayers.size(); i++) {
							const std::string& n = Settings::whitelistPlayers[i];
							ImGui::PushID((int)i);
							ImGui::Selectable(n.empty() ? "<empty>" : n.c_str(), false);
							if (ImGui::BeginPopupContextItem("##ctx")) {
								if (ImGui::MenuItem("Remove")) removeIdx = (int)i;
								ImGui::EndPopup();
							}
							ImGui::PopID();
						}
						if (removeIdx >= 0 && removeIdx < (int)Settings::whitelistPlayers.size())
							Settings::whitelistPlayers.erase(Settings::whitelistPlayers.begin() + removeIdx);
						ImGui::EndChild();
						if (Btn("Clear All")) Settings::whitelistPlayers.clear();
						EndGroupbox();
					}
					EndColumn();
				}

				ImGui::EndChild();
				ImGui::PopStyleColor(); // ChildBg
				ImGui::End();
				ImGui::PopStyleColor(); // WindowBg
				ImGui::PopStyleVar(2);  // Padding + Rounding
			}

			if (Settings::espPreviewOpened)
			{
				float anim = Anim(ImGui::GetID("##espprev"), Settings::espPreviewOpened, Settings::animationSpeed);
				if (anim > 0.01f) {
					ImGui::SetNextWindowSize({ 360, 480 });
					ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
					ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 10.0f);
					ImGui::PushStyleVar(ImGuiStyleVar_Alpha, anim);
					ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));

					ImGui::Begin("ESP Preview", (bool*)0,
						ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoResize |
						ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar |
						ImGuiWindowFlags_NoScrollWithMouse);

					ImDrawList* drawList{ ImGui::GetWindowDrawList() };
					ImVec2 winPos{ ImGui::GetWindowPos() };
					ImVec2 winSize{ ImGui::GetWindowSize() };

					{
						// Matcha-style subwindow bg and border
						drawList->AddRectFilled(winPos, { winPos.x + winSize.x, winPos.y + winSize.y }, IM_COL32(12, 12, 15, 255), 10.0f);
					}
					
					// High-grade outer glowing stroke
					drawList->AddRect(winPos, { winPos.x + winSize.x, winPos.y + winSize.y }, ACol(180), 10.0f, 0, 1.0f);
					drawList->AddRect({ winPos.x - 1.0f, winPos.y - 1.0f }, { winPos.x + winSize.x + 1.0f, winPos.y + winSize.y + 1.0f }, ACol(60), 11.0f, 0, 1.0f);
				
				// Minimal header
				drawList->AddText({ winPos.x + 12.0f, winPos.y + 10.0f }, IM_COL32(245, 245, 250, 255), "ESP Preview");
				drawList->AddLine({ winPos.x + 100.0f, winPos.y + 18.0f }, { winPos.x + winSize.x - 12.0f, winPos.y + 18.0f }, IM_COL32(60, 60, 70, 180), 1.0f);

				drawList->AddRectFilled({ winPos.x, winPos.y + winSize.y - 24.0f }, { winPos.x + winSize.x, winPos.y + winSize.y }, IM_COL32(18, 18, 22, 255), 10.0f, ImDrawFlags_RoundCornersBottom);
				const char* hint = "Drag NAME / DIST / HEALTH to reposition";
				ImVec2 hsz = ImGui::CalcTextSize(hint);
				drawList->AddText({ winPos.x + (winSize.x - hsz.x) * 0.5f, winPos.y + winSize.y - 20.0f }, IM_COL32(140, 140, 150, 180), hint);

				// Avatar / target box centered in canvas
				const float boxW = 170.0f, boxH = 170.0f;
				float avaX = winPos.x + (winSize.x - boxW) * 0.5f;
				float avaY = winPos.y + 90.0f;
				if (avatarImg)
				{
					drawList->AddImageRounded((void*)avatarImg, { avaX, avaY }, { avaX + boxW, avaY + boxH }, ImVec2(0,0), ImVec2(1,1), IM_COL32_WHITE, 4.0f);
				}
				else
				{
					drawList->AddRectFilled({ avaX, avaY }, { avaX + boxW, avaY + boxH }, IM_COL32(28, 26, 34, 255), 4.0f);
					ImVec2 ns = ImGui::CalcTextSize("No Avatar");
					drawList->AddText({ avaX + (boxW - ns.x) * 0.5f, avaY + (boxH - ns.y) * 0.5f }, IM_COL32(90, 85, 100, 255), "No Avatar");
				}
				// subtle box outline
				drawList->AddRect({ avaX - 0.5f, avaY - 0.5f }, { avaX + boxW + 0.5f, avaY + boxH + 0.5f }, IM_COL32(60, 60, 70, 180), 4.0f, 0, 1.0f);

				if (Settings::espEnabled)
				{
					ImU32 espCol = ImGui::ColorConvertFloat4ToU32(Settings::espColor);
					ImU32 espTrans = (espCol & 0x00FFFFFF) | (IM_COL32_A_MASK & ((ImU32)0 << 24));

					if (Settings::espType == "Square")
					{
						if (!Settings::espFilled)
						{
							drawList->AddRect({ avaX, avaY }, { avaX + boxW, avaY + boxH }, espCol, 0.0f, 0, 1.5f);
						}
						else if (Settings::espGradient)
						{
							// Rotated translucent gradient
							ImU32 base = espCol & 0x00FFFFFF;
							int maxA = 170;
							float ang = Settings::espGradientRotate ? Settings::espRotation : 0.0f;
							float rad = ang * 3.14159265f / 180.0f;
							float dx = cosf(rad), dy = sinf(rad);
							auto cAlpha = [&](float cx, float cy) -> ImU32 {
								float proj = cx * dx + cy * dy;
								float t = (proj + 0.7071f) / 1.4142f;
								if (t < 0) t = 0; if (t > 1) t = 1;
								return base | ((ImU32)((int)(maxA * (1.0f - t))) << 24);
							};
							ImU32 tl = cAlpha(-0.5f, -0.5f);
							ImU32 tr = cAlpha( 0.5f, -0.5f);
							ImU32 br = cAlpha( 0.5f,  0.5f);
							ImU32 bl = cAlpha(-0.5f,  0.5f);
							drawList->AddRectFilledMultiColor(
								{ avaX, avaY }, { avaX + boxW, avaY + boxH },
								tl, tr, br, bl);
							drawList->AddRect({ avaX, avaY }, { avaX + boxW, avaY + boxH }, espCol, 0.0f, 0, 1.0f);
						}
						else
						{
							ImU32 fill = (espCol & 0x00FFFFFF) | ((ImU32)110 << 24);
							drawList->AddRectFilled({ avaX, avaY }, { avaX + boxW, avaY + boxH }, fill);
							drawList->AddRect({ avaX, avaY }, { avaX + boxW, avaY + boxH }, espCol, 0.0f, 0, 1.5f);
						}
					}
					else if (Settings::espType == "Skeleton")
					{
						drawList->AddLine({ avaX + boxW * 0.5f, avaY }, { avaX + boxW * 0.5f, avaY + boxH * 0.47f }, espCol, 1.5f);
						drawList->AddLine({ avaX, avaY + boxH * 0.47f }, { avaX + boxW * 0.5f, avaY + boxH * 0.47f }, espCol, 1.5f);
						drawList->AddLine({ avaX + boxW, avaY + boxH * 0.47f }, { avaX + boxW * 0.5f, avaY + boxH * 0.47f }, espCol, 1.5f);
						drawList->AddLine({ avaX + boxW * 0.32f, avaY + boxH }, { avaX + boxW * 0.5f, avaY + boxH * 0.47f }, espCol, 1.5f);
						drawList->AddLine({ avaX + boxW * 0.68f, avaY + boxH }, { avaX + boxW * 0.5f, avaY + boxH * 0.47f }, espCol, 1.5f);
					}
					else if (Settings::espType == "Corners")
					{
						float L = 12.0f;
						drawList->AddLine({ avaX,        avaY        }, { avaX + L,    avaY        }, espCol, 1.5f);
						drawList->AddLine({ avaX,        avaY        }, { avaX,        avaY + L    }, espCol, 1.5f);
						drawList->AddLine({ avaX + boxW, avaY        }, { avaX + boxW - L, avaY    }, espCol, 1.5f);
						drawList->AddLine({ avaX + boxW, avaY        }, { avaX + boxW, avaY + L    }, espCol, 1.5f);
						drawList->AddLine({ avaX,        avaY + boxH }, { avaX + L,    avaY + boxH }, espCol, 1.5f);
						drawList->AddLine({ avaX,        avaY + boxH }, { avaX,        avaY + boxH - L }, espCol, 1.5f);
						drawList->AddLine({ avaX + boxW, avaY + boxH }, { avaX + boxW - L, avaY + boxH }, espCol, 1.5f);
						drawList->AddLine({ avaX + boxW, avaY + boxH }, { avaX + boxW, avaY + boxH - L }, espCol, 1.5f);
					}

					// ---- DRAGGABLE ELEMENTS ----
					ImGuiIO& io2 = ImGui::GetIO();

					auto DraggableElement = [&](const char* id, ImVec2 anchor, ImVec2 size, ImVec2* offset,
						std::function<void(ImVec2 /*topLeft*/)> drawFn)
					{
						ImVec2 pos{ anchor.x + offset->x, anchor.y + offset->y };
						drawFn(pos);

						ImGui::SetCursorScreenPos(pos);
						ImGui::PushID(id);
						ImGui::InvisibleButton("##d", size);
						bool hov  = ImGui::IsItemHovered();
						bool act  = ImGui::IsItemActive();
						if (act && ImGui::IsMouseDragging(0, 0.0f)) {
							offset->x += io2.MouseDelta.x;
							offset->y += io2.MouseDelta.y;
						}
						// hover/drag highlight outline
						if (hov || act) {
							ImU32 outline = act ? IM_COL32(255, 255, 255, 220) : ACol(220);
							drawList->AddRect({ pos.x - 2.0f, pos.y - 2.0f }, { pos.x + size.x + 2.0f, pos.y + size.y + 2.0f }, outline, 3.0f, 0, 1.0f);
						}
						ImGui::PopID();
					};

					if (Settings::espShowName)
					{
						std::string previewName = (localPlayer.address && !localPlayer.name().empty()) ? localPlayer.name() : "Player";
						ImVec2 nameSz = ImGui::CalcTextSize(previewName.c_str());
						ImVec2 anchor{ avaX + (boxW - nameSz.x) * 0.5f, avaY - nameSz.y - 6.0f };
						DraggableElement("name", anchor, nameSz, &Settings::espNameOffset,
							[&](ImVec2 p) {
								// soft shadow
								drawList->AddText({ p.x + 1.0f, p.y + 1.0f }, IM_COL32(0, 0, 0, 200), previewName.c_str());
								drawList->AddText(p, IM_COL32_WHITE, previewName.c_str());
							});
					}

					if (Settings::espShowDistance)
					{
						const char* distStr = "10";
						ImVec2 distSz = ImGui::CalcTextSize(distStr);
						ImVec2 anchor{ avaX + (boxW - distSz.x) * 0.5f, avaY + boxH + 4.0f };
						DraggableElement("dist", anchor, distSz, &Settings::espDistOffset,
							[&](ImVec2 p) {
								drawList->AddText({ p.x + 1.0f, p.y + 1.0f }, IM_COL32(0, 0, 0, 200), distStr);
								drawList->AddText(p, IM_COL32_WHITE, distStr);
							});
					}

					if (Settings::espShowHealth)
					{
						ImVec2 sz{ 6.0f, boxH };
						ImVec2 anchor{ avaX - 10.0f, avaY };
						DraggableElement("hp", anchor, sz, &Settings::espHealthOffset,
							[&](ImVec2 p) {
								// background
								drawList->AddRectFilled(p, { p.x + sz.x, p.y + sz.y }, IM_COL32(20, 20, 25, 220), 2.0f);
								// fill (75% example)
								float fill = 0.75f;
								float top = p.y + sz.y * (1.0f - fill);
								drawList->AddRectFilledMultiColor(
									{ p.x + 1.0f, top }, { p.x + sz.x - 1.0f, p.y + sz.y },
									IM_COL32( 80, 220,  90, 255), IM_COL32( 80, 220,  90, 255),
									IM_COL32(180, 230, 100, 255), IM_COL32(180, 230, 100, 255));
							});
					}
				}

					ImGui::End();
					ImGui::PopStyleColor();
					ImGui::PopStyleVar(3);
				}
			}

			if (Settings::explorerWinVisible)
			{
				float anim = Anim(ImGui::GetID("##explwin"), Settings::explorerWinVisible, Settings::animationSpeed);
				if (anim > 0.01f) {
					ImGui::SetNextWindowSize({ 500, 600 });
					ImGui::PushStyleVar(ImGuiStyleVar_Alpha, anim);
					ImGui::Begin("Explorer", (bool*)0, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar);

					ImVec2 winPos{ ImGui::GetWindowPos() };
					ImVec2 winSize{ ImGui::GetWindowSize() };
					ImDrawList* dl2{ ImGui::GetWindowDrawList() };
					
					dl2->AddRectFilled(winPos, { winPos.x + winSize.x, winPos.y + winSize.y }, IM_COL32(12, 12, 15, 255), 10.0f);
					dl2->AddRect(winPos, { winPos.x + winSize.x, winPos.y + winSize.y }, ACol(180), 10.0f, 0, 1.0f);
					dl2->AddRect({ winPos.x - 1.0f, winPos.y - 1.0f }, { winPos.x + winSize.x + 1.0f, winPos.y + winSize.y + 1.0f }, ACol(60), 11.0f, 0, 1.0f);
					
					dl2->AddText({ winPos.x + 12.0f, winPos.y + 10.0f }, IM_COL32(245, 245, 250, 255), "Explorer");
					dl2->AddLine({ winPos.x + 80.0f, winPos.y + 18.0f }, { winPos.x + winSize.x - 12.0f, winPos.y + 18.0f }, IM_COL32(60, 60, 70, 180), 1.0f);

					ImGui::SetCursorPosY(30.0f);
					ImGui::BeginChild("##scroll", ImVec2(0, -10), false, ImGuiWindowFlags_AlwaysVerticalScrollbar);

				std::function<void(RBX::Instance)> showExplorerChildren = [&](RBX::Instance inst) {
					if (!inst.address) return;
					std::string name = inst.name();
					if (name.empty()) name = "(unnamed)";

					if (ImGui::TreeNode((void*)inst.address, "%s", name.c_str()))
					{
						for (RBX::Instance ch : inst.getChildren())
						{
							showExplorerChildren(ch);
						}
						ImGui::TreePop();
					}
				};

				for (RBX::Instance chld : dataModel.getChildren())
				{
					showExplorerChildren(chld);
				}
				ImGui::EndChild();

				ImGui::End();
				ImGui::PopStyleVar();
			}
		}
	}

		if (!Settings::imguiVisible)
		{
			SetWindowLong(renderer.hwnd, GWL_EXSTYLE, WS_EX_TOOLWINDOW | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_LAYERED);
			SetWindowPos(renderer.hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
		}
			float anim = Anim(ImGui::GetID("##activefeats"), !Settings::imguiVisible, Settings::animationSpeed);
			if (anim < 0.01f) {
				// We don't return here as it's the main loop, we just skip drawing
			}
			else {
				struct Feat { const char* name; bool on; };
			Feat feats[] = {
				{ "AIMBOT",     Settings::aimbotEnabled    },
				{ "STICKY AIM", Settings::aimbotStickyAim  },
				{ "SILENT AIM", Settings::silentAimEnabled },
				{ "TRIGGER",    Settings::triggerbotEnabled},
				{ "ESP",        Settings::espEnabled       },
				{ "TRACERS",    Settings::tracersEnabled   },
				{ "NOCLIP",     Settings::noclipEnabled    },
				{ "FLY",        Settings::flyEnabled       },
				{ "ORBIT",      Settings::orbitEnabled     },
			};
			std::vector<const char*> chips;
			for (const auto& f : feats) if (f.on) chips.push_back(f.name);

			const float chipPadX = 10.0f, chipPadY = 5.0f, chipGap = 6.0f;
			const float cardPadX = 14.0f, cardPadY = 10.0f;
			const float titleH   = 18.0f;
			float chipsW = 0.0f;
			float chipH  = ImGui::GetTextLineHeight() + chipPadY * 2.0f;
			for (auto c : chips)
				chipsW += ImGui::CalcTextSize(c).x + chipPadX * 2.0f + chipGap;
			if (!chips.empty()) chipsW -= chipGap;

			float titleW = ImGui::CalcTextSize("Active Features").x;
			float cardW  = (std::max)(160.0f, (std::max)(titleW, chipsW) + cardPadX * 2.0f);
			float cardH  = cardPadY + titleH + 6.0f + (chips.empty() ? chipH : chipH) + cardPadY;

			ImVec2 cardPos{ (float)monitorWidth * 0.5f - cardW * 0.5f, 20.0f };
			
			if (Settings::activeListPosition == "Top Left")     cardPos = { 20.0f, 20.0f };
			else if (Settings::activeListPosition == "Top Right")    cardPos = { (float)monitorWidth - cardW - 20.0f, 20.0f };
			else if (Settings::activeListPosition == "Bottom Left")  cardPos = { 20.0f, (float)monitorHeight - cardH - 20.0f };
			else if (Settings::activeListPosition == "Bottom Center") cardPos = { (float)monitorWidth * 0.5f - cardW * 0.5f, (float)monitorHeight - cardH - 20.0f };
			else if (Settings::activeListPosition == "Bottom Right") cardPos = { (float)monitorWidth - cardW - 20.0f, (float)monitorHeight - cardH - 20.0f };

			ImVec2 cardMax{ cardPos.x + cardW, cardPos.y + cardH };
			ImDrawList* fdl = ImGui::GetForegroundDrawList();

			{
				fdl->AddRectFilled(cardPos, cardMax, IM_COL32(15, 15, 20, (int)(240 * anim)), 8.0f);
			}
			fdl->AddRect(cardPos, cardMax, ACol((int)(180 * anim)), 8.0f, 0, 1.0f);
			fdl->AddRect({ cardPos.x - 1.0f, cardPos.y - 1.0f }, { cardMax.x + 1.0f, cardMax.y + 1.0f }, ACol((int)(60 * anim)), 9.0f, 0, 1.0f);

			fdl->AddText({ cardPos.x + (cardW - titleW) * 0.5f, cardPos.y + cardPadY },
				IM_COL32(245, 245, 250, (int)(255 * anim)), "Active Features");

			float chipY = cardPos.y + cardPadY + titleH + 6.0f;
			if (chips.empty())
			{
				const char* none = "No active features";
				ImVec2 ns = ImGui::CalcTextSize(none);
				fdl->AddText({ cardPos.x + (cardW - ns.x) * 0.5f, chipY + (chipH - ns.y) * 0.5f },
					IM_COL32(140, 130, 165, (int)(220 * anim)), none);
			}
			else
			{
				float chipX = cardPos.x + (cardW - chipsW) * 0.5f;
				for (auto c : chips)
				{
					ImVec2 cs = ImGui::CalcTextSize(c);
					float cw = cs.x + chipPadX * 2.0f;
					ImVec2 cmn{ chipX, chipY };
					ImVec2 cmx{ chipX + cw, chipY + chipH };
					fdl->AddRectFilled(cmn, cmx, AColShift(-0.05f, (int)(220 * anim)), chipH * 0.5f);
					fdl->AddRect(cmn, cmx, ACol((int)(160 * anim)), chipH * 0.5f, 0, 1.0f);
					fdl->AddText({ cmn.x + chipPadX, cmn.y + chipPadY }, IM_COL32(255, 250, 255, (int)(255 * anim)), c);
					chipX += cw + chipGap;
				}
			}
		}
		// --------------------------

		if (Settings::keybindListVisible)
		{
			float anim = Anim(ImGui::GetID("##keywin"), Settings::keybindListVisible, Settings::animationSpeed);
			if (anim > 0.01f) {
				ImGui::SetNextWindowSize({ 260, 200 });
				ImGui::SetNextWindowPos(ImVec2((float)monitorWidth - 280.0f, 60.0f), ImGuiCond_FirstUseEver);
				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
				ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 10.0f);
				ImGui::PushStyleVar(ImGuiStyleVar_Alpha, anim);
				ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
				ImGui::Begin("Keybinds", (bool*)0,
					ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoResize |
					ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar |
					ImGuiWindowFlags_NoScrollWithMouse);

				ImVec2 wpK{ ImGui::GetWindowPos() };
				ImVec2 wsK{ ImGui::GetWindowSize() };
				ImVec2 wmK{ wpK.x + wsK.x, wpK.y + wsK.y };
				ImDrawList* dlK{ ImGui::GetWindowDrawList() };

				// Matcha Style Subwindow
				dlK->AddRectFilled(wpK, wmK, IM_COL32(12, 12, 15, 255), 10.0f);
				
				// Outer stroke
				dlK->AddRect(wpK, wmK, ACol(180), 10.0f, 0, 1.0f);
				dlK->AddRect({ wpK.x - 1.0f, wpK.y - 1.0f }, { wmK.x + 1.0f, wmK.y + 1.0f }, ACol(60), 11.0f, 0, 1.0f);

				// Minimal header
				dlK->AddText({ wpK.x + 12.0f, wpK.y + 10.0f }, IM_COL32(245, 245, 250, 255), "Keybinds");
				dlK->AddLine({ wpK.x + 80.0f, wpK.y + 18.0f }, { wmK.x - 12.0f, wpK.y + 18.0f }, IM_COL32(60, 60, 70, 180), 1.0f);

				ImGui::SetCursorScreenPos({ wpK.x + 12.0f, wpK.y + 40.0f });
				
				auto KeyRow = [&](const char* name, int key, bool active) -> void {
					ImVec2 rp = ImGui::GetCursorScreenPos();
					float w = wsK.x - 24.0f;
					float h = 24.0f;
					std::string kn = GetKeyName(key);
					
					// Stylish row
					ImU32 rowBg = active ? ACol(40) : IM_COL32(25, 25, 30, 150);
					dlK->AddRectFilled(rp, { rp.x + w, rp.y + h }, rowBg, 4.0f);
					dlK->AddRect(rp, { rp.x + w, rp.y + h }, active ? ACol(180) : IM_COL32(50, 50, 60, 200), 4.0f, 0, 1.0f);
					
					dlK->AddText({ rp.x + 8.0f, rp.y + 4.0f }, IM_COL32_WHITE, name);
					ImVec2 kns = ImGui::CalcTextSize(kn.c_str());
					dlK->AddText({ rp.x + w - kns.x - 8.0f, rp.y + 4.0f }, active ? ACol(255) : IM_COL32(180, 180, 190, 200), kn.c_str());
					
					ImGui::Dummy({ w, h + 4.0f });
				};

				KeyRow("Aimbot", Settings::aimbotKey, Settings::aimbotEnabled && Settings::aimbotToggled);
				KeyRow("Trigger", Settings::triggerbotKey, Settings::triggerbotEnabled && (GetAsyncKeyState(Settings::triggerbotKey) & 0x8000));
				KeyRow("Fly", Settings::flyKey, Settings::flyEnabled && Settings::flyKeyToggled);
				if (Settings::silentAimEnabled) KeyRow("Silent Aim", 0, true);

				ImGui::End();
				ImGui::PopStyleColor();
				ImGui::PopStyleVar(3);
			}
		}

		drawList = ImGui::GetBackgroundDrawList();

		if (Settings::aimbotEnabled && (!Settings::rbxWindowNeedsToBeSelected || robloxFocused))
		{
			bool isToggle = (Settings::aimbotMode == "Toggle");
			bool keyJustPressed = (Settings::aimbotKey != 0 && (GetAsyncKeyState(Settings::aimbotKey) & 1));
			bool keyIsDown = (Settings::aimbotKey != 0 && (GetAsyncKeyState(Settings::aimbotKey) & 0x8000));
			static bool keybindPrevDown = false;
			
			if (isToggle) {
				if (keyJustPressed) Settings::aimbotToggled = !Settings::aimbotToggled;
			} else {
				Settings::aimbotToggled = keyIsDown;
			}

			bool keybindActive = Settings::aimbotToggled;

			if (keybindActive && !keybindPrevDown)
			{
				if (!locked)
				{
					float closestDistance{ Settings::aimbotFOVRadius };
					RBX::Instance closestPlr{ nullptr };
					RBX::Instance bestPlr{ nullptr };
					RBX::Vector2 bestPos{};

					for (RBX::Instance plrObj : playersList)
					{
						if (!plrObj.address) continue;
						if (Settings::gameMode == "Rivals") {
							if (plrObj.name() == localPlayer.name()) continue;
						} else {
							if (plrObj.address == localPlayer.address) continue;
						}
						if (Settings::whitelistIgnoreAimbot && IsPlayerWhitelisted(plrObj.name())) continue;

						RBX::Instance plr{ (Settings::gameMode == "Rivals") ? plrObj : plrObj.getModelInstance() };
						if (!plr.address) continue; // respawning / not spawned

						RBX::Instance lockPart{ plr.findFirstChild(Settings::aimbotLockPart) };
						RBX::Instance torso{ plr.findFirstChild("Torso") };
						if (!torso.address) // if not R6
						{
							auto it{ std::find(aimbotLockPartsR6.begin(), aimbotLockPartsR6.end(), Settings::aimbotLockPart) };
							size_t index{ static_cast<size_t>(std::distance(aimbotLockPartsR6.begin(), it)) };

							lockPart = plr.findFirstChild(aimbotLockPartsR15[index]);
						}
						if (!lockPart.address) continue;

						RBX::Vector3 lockPartPos{ lockPart.getPosition() };
						RBX::Vector2 screenPos{ visualEngine.worldToScreen(lockPartPos) };

						POINT mousePos;
						GetCursorPos(&mousePos);

						float dx{ screenPos.x - mousePos.x };
						float dy{ screenPos.y - mousePos.y };
						float dist{ sqrtf(dx * dx + dy * dy) };

						if (dist < Settings::aimbotFOVRadius && dist < closestDistance)
						{
							closestDistance = dist;
							closestPlr = plrObj; // store Player (stable), not character
						}
					}

					if (closestPlr.address != nullptr)
					{
						lockedPlr = closestPlr;
						locked = true;
					}
				}
			}

			if (keybindActive && locked && lockedPlr.address != nullptr)
			{
				// Resolve current character from the Player every frame (handles respawns).
				RBX::Instance lockedChar{ (Settings::gameMode == "Rivals") ? lockedPlr : lockedPlr.getModelInstance() };
				RBX::Instance lockPart{ nullptr };
				if (lockedChar.address)
				{
					lockPart = lockedChar.findFirstChild(Settings::aimbotLockPart);
					RBX::Instance torso{ lockedChar.findFirstChild("Torso") };
					if (!torso.address) // if not R6
					{
						auto it{ std::find(aimbotLockPartsR6.begin(), aimbotLockPartsR6.end(), Settings::aimbotLockPart) };
						size_t index{ static_cast<size_t>(std::distance(aimbotLockPartsR6.begin(), it)) };

						lockPart = lockedChar.findFirstChild(aimbotLockPartsR15[index]);
					}
				}

				if (lockPart.address)
				{
				RBX::Vector3 lockPartPos{ lockPart.getPosition() };

				if (Settings::aimbotPredictionEnabled)
				{
					RBX::Vector3 lockPartVelocity{ RBX::Memory::read<RBX::Vector3>((void*)((uintptr_t)lockPart.getPrimitive() + Offsets::Velocity)) };
					RBX::Vector3 velocity{};
					velocity.x = lockPartVelocity.x / Settings::aimbotPredictionX;
					velocity.y = lockPartVelocity.y / Settings::aimbotPredictionY;
					velocity.z = lockPartVelocity.z / Settings::aimbotPredictionX;

					lockPartPos.x += velocity.x;
					lockPartPos.y += velocity.y;
					lockPartPos.z += velocity.z;
				}

				RBX::Vector2 screenPos{ visualEngine.worldToScreen(lockPartPos) };

				if (screenPos.x >= 0.0f && screenPos.y >= 0.0f && screenPos.x <= monitorWidth && screenPos.y <= monitorHeight)
				{
					POINT mousePos;
					GetCursorPos(&mousePos);

					MoveMouse((screenPos.x - mousePos.x) * Settings::aimbotStrenght, (screenPos.y - mousePos.y) * Settings::aimbotStrenght);
				}
				} // end if(lockPart.address)
			}

			if (!keybindActive && keybindPrevDown)
			{
				locked = false;
				lockedPlr = RBX::Instance(nullptr);
			}

			keybindPrevDown = keybindActive;
		}

		if (Settings::aimbotFOVEnabled)
		{
			POINT mousePos;
			GetCursorPos(&mousePos);

			ImDrawList* fovDl = ImGui::GetForegroundDrawList();

			ImVec2 fovC{ static_cast<float>(mousePos.x), static_cast<float>(mousePos.y) };
			float  fovR = Settings::aimbotFOVRadius;
			ImU32  fovOutline = ImGui::ColorConvertFloat4ToU32(Settings::aimbotFovColor);
			ImU32  fovBase = fovOutline & 0x00FFFFFF;

			if (Settings::aimbotFOVFilled)
			{
				if (Settings::aimbotFOVGradient)
				{
					const int SEG = 64;
					float ang = Settings::aimbotFOVGradientRotate ? Settings::aimbotFOVRotation : 0.0f;
					float rad = ang * 3.14159265f / 180.0f;
					float dx = cosf(rad), dy = sinf(rad);
					const int MAX_A = 130;

					ImVec2 uv = fovDl->_Data->TexUvWhitePixel;
					fovDl->PrimReserve(SEG * 3, SEG + 1);
					unsigned int centerIdx = fovDl->_VtxCurrentIdx;

					ImU32 cCol = fovBase | ((ImU32)(MAX_A / 2) << 24);
					fovDl->PrimWriteVtx(fovC, uv, cCol);

					for (int i = 0; i < SEG; ++i)
					{
						float a = (float)i / (float)SEG * 6.28318530f;
						float cx = cosf(a), cy = sinf(a);
						ImVec2 v{ fovC.x + cx * fovR, fovC.y + cy * fovR };
						float tt = (cx * dx + cy * dy + 1.0f) * 0.5f;
						ImU32 vc = fovBase | ((ImU32)(int)(MAX_A * (1.0f - tt)) << 24);
						fovDl->PrimWriteVtx(v, uv, vc);
					}
					for (int i = 0; i < SEG; ++i)
					{
						int next = (i + 1) % SEG;
						fovDl->PrimWriteIdx((ImDrawIdx)centerIdx);
						fovDl->PrimWriteIdx((ImDrawIdx)(centerIdx + 1 + i));
						fovDl->PrimWriteIdx((ImDrawIdx)(centerIdx + 1 + next));
					}
				}
				else
				{
					ImU32 fill = fovBase | ((ImU32)80 << 24);
					fovDl->AddCircleFilled(fovC, fovR, fill, 64);
				}
			}

			fovDl->AddCircle(fovC, fovR, fovOutline, 64, 1.8f);
		}

		if (Settings::triggerbotEnabled && (static_cast<bool>(Settings::triggerbotKey != 0 && GetAsyncKeyState(Settings::triggerbotKey) & 0x8000)) && (!Settings::rbxWindowNeedsToBeSelected || robloxFocused))
		{
			POINT mousePos;
			GetCursorPos(&mousePos);

			for (RBX::Instance plrObj : playersList)
			{
				if (!plrObj.address) continue;
				if (Settings::gameMode == "Rivals") {
					if (plrObj.name() == localPlayer.name()) continue;
				} else {
					if (plrObj.address == localPlayer.address) continue;
				}
				if (Settings::whitelistIgnoreTriggerbot && IsPlayerWhitelisted(plrObj.name())) continue;

				RBX::Instance plr{ (Settings::gameMode == "Rivals") ? plrObj : plrObj.getModelInstance() };
				if (!plr.address) continue;

				RBX::Instance triggerPart{ plr.findFirstChild(Settings::triggerbotTriggerPart) };
				RBX::Instance torso{ plr.findFirstChild("Torso") };
				if (!torso.address)
				{
					auto it{ std::find(aimbotLockPartsR6.begin(), aimbotLockPartsR6.end(), Settings::triggerbotTriggerPart) };
					size_t index{ static_cast<size_t>(std::distance(aimbotLockPartsR6.begin(), it)) };

					triggerPart = plr.findFirstChild(aimbotLockPartsR15[index]);
				}
				if (!triggerPart.address) continue;

				RBX::Vector3 triggerPartPos{ triggerPart.getPosition() };
				RBX::Vector2 screenPos{ visualEngine.worldToScreen(triggerPartPos) };

				float dx{ screenPos.x - mousePos.x };
				float dy{ screenPos.y - mousePos.y };
				float dist{ sqrtf(dx * dx + dy * dy) };

				if (dist < Settings::triggerbotDetectionRadius)
				{
					INPUT input{ 0 };
					input.type = INPUT_MOUSE;
					input.mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
					SendInput(1, &input, sizeof(input));

					ZeroMemory(&input, sizeof(input));

					input.type = INPUT_MOUSE;
					input.mi.dwFlags = MOUSEEVENTF_LEFTUP;
					SendInput(1, &input, sizeof(input));

					if (Settings::triggerbotIndicateClicking)
						ImGui::GetForegroundDrawList()->AddCircleFilled({ static_cast<float>(mousePos.x), static_cast<float>(mousePos.y) }, Settings::triggerbotDetectionRadius, ACol(255));
				}
			}
		}

		if (Settings::espEnabled && (!Settings::rbxWindowNeedsToBeSelected || robloxFocused))
		{
			for (RBX::Instance plrObj : playersList)
			{
				if (!plrObj.address) continue;

				// Rivals mode: plrObj is a workspace Model, so compare names for self-check
				if (Settings::gameMode == "Rivals")
				{
					if (plrObj.name() == localPlayer.name()) continue;
				}
				else
				{
					if (plrObj.address == localPlayer.address) continue;
				}

				if (Settings::whitelistIgnoreESP && IsPlayerWhitelisted(plrObj.name())) continue;

				RBX::Instance plr{ (Settings::gameMode == "Rivals") ? plrObj : plrObj.getModelInstance() };
				if (!plr.address) continue;

				// Self-ESP Safety: Skip if too close to camera to prevent full-screen projection artifacts
				RBX::Instance plrHrp{ plr.findFirstChild("HumanoidRootPart") };
				if (!plrHrp.address) continue;
				float dist{ hrp.getDistance(plrHrp.getPosition()) };
				if (dist < 1.5f) continue;

				RBX::Vector3 BOX_TOP;
				RBX::Vector3 LEFT_ARM;
				RBX::Vector3 RIGHT_ARM;
				RBX::Vector3 BOX_BOTTOM;

				RBX::Instance torso{ plr.findFirstChild("Torso") };
				if (torso.address) // R6
				{
					BOX_TOP = plr.findFirstChild("Head").getPosition();
					LEFT_ARM = plr.findFirstChild("Left Arm").getPosition();
					RIGHT_ARM = plr.findFirstChild("Right Arm").getPosition();
					BOX_BOTTOM = plr.findFirstChild("Right Leg").getPosition();
				}
				else // R15
				{
					BOX_TOP = plr.findFirstChild("Head").getPosition();
					LEFT_ARM = plr.findFirstChild("LeftLowerArm").getPosition();
					RIGHT_ARM = plr.findFirstChild("RightLowerArm").getPosition();
					BOX_BOTTOM = plr.findFirstChild("RightFoot").getPosition();
				}

				RBX::Vector2 BOX_TOP_DRAW{ visualEngine.worldToScreen(BOX_TOP) };
				RBX::Vector2 BOX_BOTTOM_DRAW{ visualEngine.worldToScreen(BOX_BOTTOM) };
				RBX::Vector2 pos1{ visualEngine.worldToScreen({ LEFT_ARM.x, BOX_TOP.y, LEFT_ARM.z }) };
				RBX::Vector2 pos2{ visualEngine.worldToScreen({ RIGHT_ARM.x, BOX_BOTTOM.y, RIGHT_ARM.z }) };

				// Reject if any key point is unprojected (behind camera)
				if ((BOX_TOP_DRAW.x == 0 && BOX_TOP_DRAW.y == 0) ||
				    (BOX_BOTTOM_DRAW.x == 0 && BOX_BOTTOM_DRAW.y == 0) ||
				    (pos1.x == 0 && pos1.y == 0) ||
				    (pos2.x == 0 && pos2.y == 0))
					continue;

				// Sanity-check box size to prevent fullscreen fill flash
				float boxW = fabsf(pos2.x - pos1.x);
				float boxH = fabsf(pos2.y - pos1.y);
				if (boxW > monitorWidth * 0.4f || boxH > monitorHeight * 0.6f)
					continue;

				if (Settings::espDistance != 0 && dist > Settings::espDistance) continue;

				if (Settings::espType == "Square")
				{
					if (!Settings::espFilled)
					{
						drawList->AddRect({ pos1.x, pos1.y }, { pos2.x, pos2.y }, ImColor(Settings::espColor), 0.0f, 0, 1.5f);
					}
					else if (Settings::espGradient)
					{
						ImU32 espCol = ImGui::ColorConvertFloat4ToU32(Settings::espColor);
						ImU32 base = espCol & 0x00FFFFFF;
						int maxA = 170;
						float ang = Settings::espGradientRotate ? Settings::espRotation : 0.0f;
						float rad = ang * 3.14159265f / 180.0f;
						float dx = cosf(rad), dy = sinf(rad);
						auto cAlpha = [&](float cx, float cy) -> ImU32 {
							float proj = cx * dx + cy * dy;
							float t = (proj + 0.7071f) / 1.4142f;
							if (t < 0) t = 0; if (t > 1) t = 1;
							return base | ((ImU32)((int)(maxA * (1.0f - t))) << 24);
						};
						ImU32 tl = cAlpha(-0.5f, -0.5f);
						ImU32 tr = cAlpha( 0.5f, -0.5f);
						ImU32 br = cAlpha( 0.5f,  0.5f);
						ImU32 bl = cAlpha(-0.5f,  0.5f);
						drawList->AddRectFilledMultiColor({ pos1.x, pos1.y }, { pos2.x, pos2.y }, tl, tr, br, bl);
						drawList->AddRect({ pos1.x, pos1.y }, { pos2.x, pos2.y }, espCol, 0.0f, 0, 1.0f);
					}
					else
					{
						ImU32 espCol = ImGui::ColorConvertFloat4ToU32(Settings::espColor);
						ImU32 fill = (espCol & 0x00FFFFFF) | ((ImU32)110 << 24);
						drawList->AddRectFilled({ pos1.x, pos1.y }, { pos2.x, pos2.y }, fill);
						drawList->AddRect({ pos1.x, pos1.y }, { pos2.x, pos2.y }, espCol, 0.0f, 0, 1.5f);
					}
				}
				else if (Settings::espType == "Skeleton")
				{
					RBX::Vector3 torsoPos;
					RBX::Vector3 leftLegPos;
					RBX::Vector3 rightLegPos;

					if (torso.address)
					{
						torsoPos = torso.getPosition();
						leftLegPos = plr.findFirstChild("Left Leg").getPosition();
						rightLegPos = plr.findFirstChild("Right Leg").getPosition();
					}
					else
					{
						torsoPos = plr.findFirstChild("UpperTorso").getPosition();
						leftLegPos = plr.findFirstChild("LeftUpperLeg").getPosition();
						rightLegPos = plr.findFirstChild("RightUpperLeg").getPosition();
					}

					RBX::Vector2 torsoDraw{ visualEngine.worldToScreen(torsoPos) };
					RBX::Vector2 leftLegDraw{ visualEngine.worldToScreen(leftLegPos) };
					RBX::Vector2 rightLegDraw{ visualEngine.worldToScreen(rightLegPos) };
					RBX::Vector2 rightArmDraw{ visualEngine.worldToScreen(RIGHT_ARM) };
					RBX::Vector2 leftArmDraw{ visualEngine.worldToScreen(LEFT_ARM) };

					if ((torsoDraw.x == 0 && torsoDraw.y == 0) ||
					    (leftLegDraw.x == 0 && leftLegDraw.y == 0) ||
					    (rightLegDraw.x == 0 && rightLegDraw.y == 0) ||
					    (rightArmDraw.x == 0 && rightArmDraw.y == 0) ||
					    (leftArmDraw.x == 0 && leftArmDraw.y == 0))
						continue;

					drawList->AddLine({ BOX_TOP_DRAW.x, BOX_TOP_DRAW.y }, { torsoDraw.x, torsoDraw.y }, ImColor(Settings::espColor));
					drawList->AddLine({ rightArmDraw.x, rightArmDraw.y }, { torsoDraw.x, torsoDraw.y }, ImColor(Settings::espColor));
					drawList->AddLine({ leftArmDraw.x, leftArmDraw.y }, { torsoDraw.x, torsoDraw.y }, ImColor(Settings::espColor));
					drawList->AddLine({ rightLegDraw.x, rightLegDraw.y }, { torsoDraw.x, torsoDraw.y }, ImColor(Settings::espColor));
					drawList->AddLine({ leftLegDraw.x, leftLegDraw.y }, { torsoDraw.x, torsoDraw.y }, ImColor(Settings::espColor));
				}
				else if (Settings::espType == "Corners")
				{
					float left{ (std::min)(pos1.x, pos2.x) };
					float right{ (std::max)(pos1.x, pos2.x) };
					float top{ (std::min)(pos1.y, pos2.y) };
					float bottom{ (std::max)(pos1.y, pos2.y) };

					drawList->AddLine({ left, top }, { left + 10.0f, top }, ImColor(Settings::espColor));
					drawList->AddLine({ left, top }, { left, top + 10.0f }, ImColor(Settings::espColor));

					drawList->AddLine({ right, top }, { right - 10.0f, top }, ImColor(Settings::espColor));
					drawList->AddLine({ right, top }, { right, top + 10.0f }, ImColor(Settings::espColor));

					drawList->AddLine({ left, bottom }, { left + 10.0f, bottom }, ImColor(Settings::espColor));
					drawList->AddLine({ left, bottom }, { left, bottom - 10.0f }, ImColor(Settings::espColor));

					drawList->AddLine({ right, bottom }, { right - 10.0f, bottom }, ImColor(Settings::espColor));
					drawList->AddLine({ right, bottom }, { right, bottom - 10.0f }, ImColor(Settings::espColor));
				}

				if (Settings::espShowName && !(BOX_TOP_DRAW.x == 0 && BOX_TOP_DRAW.y == 0))
					drawList->AddText({ BOX_TOP_DRAW.x - ImGui::CalcTextSize(plr.name().c_str()).x * 0.5f, BOX_TOP_DRAW.y - ImGui::CalcTextSize(plr.name().c_str()).y - 5.0f }, IM_COL32_WHITE, plr.name().c_str());

				if (Settings::espShowDistance && !(BOX_BOTTOM_DRAW.x == 0 && BOX_BOTTOM_DRAW.y == 0))
				{
					RBX::Vector2 hrpScreen{ visualEngine.worldToScreen(plrHrp.getPosition()) };
					if (!(hrpScreen.x == 0 && hrpScreen.y == 0))
						drawList->AddText({ hrpScreen.x - ImGui::CalcTextSize(std::to_string((int)dist).c_str()).x * 0.5f, BOX_BOTTOM_DRAW.y - ImGui::CalcTextSize(std::to_string((int)dist).c_str()).y - 5.0f}, IM_COL32_WHITE, std::to_string((int)dist).c_str());
				}

				if (Settings::espShowHealth && !(BOX_TOP_DRAW.x == 0 && BOX_TOP_DRAW.y == 0) && !(BOX_BOTTOM_DRAW.x == 0 && BOX_BOTTOM_DRAW.y == 0))
				{
					RBX::Instance plrHumanoid{ plr.findFirstChild("Humanoid") };
					if (!plrHumanoid.address) continue;
					float health{ RBX::Memory::read<float>((void*)((uintptr_t)plrHumanoid.address + Offsets::Health)) };
					float maxHealth{ RBX::Memory::read<float>((void*)((uintptr_t)plrHumanoid.address + Offsets::MaxHealth)) };

					float healthBar{ (health / maxHealth) * (BOX_BOTTOM_DRAW.y - BOX_TOP_DRAW.y) };
					float HEALTH_BAR_TOP{ BOX_BOTTOM_DRAW.y - healthBar };

					drawList->AddRectFilled({ pos1.x - 6.0f, BOX_TOP_DRAW.y }, { pos1.x - 2.0f, BOX_BOTTOM_DRAW.y }, IM_COL32(100, 100, 100, 200));
					drawList->AddRectFilled({ pos1.x - 5.0f, HEALTH_BAR_TOP }, { pos1.x - 3.0f, BOX_BOTTOM_DRAW.y }, IM_COL32(0, 255, 0, 255));
				}
			}
		}

		if (Settings::tracersEnabled && (!Settings::rbxWindowNeedsToBeSelected || robloxFocused))
		{
			for (RBX::Instance plrObj : playersList)
			{
				if (!plrObj.address) continue;
				if (Settings::gameMode == "Rivals") {
					if (plrObj.name() == localPlayer.name()) continue;
				} else {
					if (plrObj.address == localPlayer.address) continue;
				}
				if (Settings::whitelistIgnoreESP && IsPlayerWhitelisted(plrObj.name())) continue;

				RBX::Instance plr{ (Settings::gameMode == "Rivals") ? plrObj : plrObj.getModelInstance() };
				if (!plr.address) continue;

				if (Settings::espIgnoreDeadPlrs)
				{
					RBX::Instance humanoidInst{ plr.findFirstChild("Humanoid") };
					if (!humanoidInst.address) continue;
					float health{ RBX::Memory::read<float>((void*)((uintptr_t)humanoidInst.address + Offsets::Health)) };
					if (health <= 0.0f) continue;
				}

				RBX::Instance torso{ plr.findFirstChild("Torso") };
				if (!torso.address)
				{
					torso = plr.findFirstChild("UpperTorso");
				}
				if (!torso.address) continue;

				RBX::Vector2 torsoDraw{ visualEngine.worldToScreen(torso.getPosition()) };
				if (torsoDraw.x == 0 && torsoDraw.y == 0) continue;

				if (Settings::tracerType == "Mouse")
				{
					POINT mousePos;
					GetCursorPos(&mousePos);

					drawList->AddLine({ torsoDraw.x, torsoDraw.y }, { static_cast<float>(mousePos.x), static_cast<float>(mousePos.y) }, ImColor(Settings::tracerColor));
				}
				else if (Settings::tracerType == "Corner")
				{
					drawList->AddLine({ torsoDraw.x, torsoDraw.y }, { 0.0f, 0.0f }, ImColor(Settings::tracerColor));
				}
				else if (Settings::tracerType == "Top")
				{
					drawList->AddLine({ torsoDraw.x, torsoDraw.y }, { static_cast<float>(monitorWidth / 2), 0.0f }, ImColor(Settings::tracerColor));
				}
				else if (Settings::tracerType == "Bottom")
				{
					drawList->AddLine({ torsoDraw.x, torsoDraw.y }, { static_cast<float>(monitorWidth / 2), (float)monitorHeight }, ImColor(Settings::tracerColor));
				}
			}
		}

		if (Settings::flyEnabled)
		{
			if (GetAsyncKeyState(Settings::flyKey) & 1)
			{
				Settings::flyKeyToggled = !Settings::flyKeyToggled;
			}

			if (Settings::flyKeyToggled)
			{
				float flySpeed{ 5.0f };
				void* primitive{ hrp.getPrimitive() };

				RBX::Vector3 camPos{ RBX::Memory::read<RBX::Vector3>((void*)((uintptr_t)camera.address + Offsets::CameraPos)) };
				RBX::Matrix3 camRot{ RBX::Memory::read<RBX::Matrix3>((void*)((uintptr_t)camera.address + Offsets::CameraRotation)) };
				RBX::Vector3 pos{ RBX::Memory::read<RBX::Vector3>((void*)((uintptr_t)primitive + Offsets::Position)) };

				RBX::Vector3 lookVector{ -camRot.data[2], -camRot.data[5], -camRot.data[8] };
				RBX::Vector3 rightVector{ camRot.data[0], camRot.data[3], camRot.data[6] };

				RBX::Vector3 moveDirection{};

				if (GetAsyncKeyState('W') & 0x8000)
				{
					moveDirection.x += lookVector.x;
					moveDirection.y += lookVector.y;
					moveDirection.z += lookVector.z;
				}
				if (GetAsyncKeyState('S') & 0x8000)
				{
					moveDirection.x -= lookVector.x;
					moveDirection.y -= lookVector.y;
					moveDirection.z -= lookVector.z;
				}
				if (GetAsyncKeyState('A') & 0x8000)
				{
					moveDirection.x -= rightVector.x;
					moveDirection.y -= rightVector.y;
					moveDirection.z -= rightVector.z;
				}
				if (GetAsyncKeyState('D') & 0x8000)
				{
					moveDirection.x += rightVector.x;
					moveDirection.y += rightVector.y;
					moveDirection.z += rightVector.z;
				}
				if (GetAsyncKeyState(VK_SPACE) & 0x8000)
				{
					moveDirection.y += 1.0f;
				}
				if (GetAsyncKeyState(VK_LCONTROL) & 0x8000)
				{
					moveDirection.y -= 1.0f;
				}

				if (moveDirection.x != 0 && moveDirection.y != 0 && moveDirection.z != 0)
				{
					float len{ std::sqrt(moveDirection.x * moveDirection.x + moveDirection.y * moveDirection.y) };
					if (len == 0) continue;
					moveDirection.x /= len;
					moveDirection.y /= len;
					moveDirection.z /= len;

					moveDirection.x *= flySpeed;
					moveDirection.y *= flySpeed;
					moveDirection.z *= flySpeed;
				}

				RBX::Vector3 newPos{ pos.x + moveDirection.x, pos.y + moveDirection.y, pos.z + moveDirection.z };

				RBX::Memory::write<RBX::Vector3>((void*)((uintptr_t)primitive + Offsets::Position), newPos);
				RBX::Memory::write<RBX::Vector3>((void*)((uintptr_t)primitive + Offsets::Velocity), { 0.0f, 0.0f, 0.0f });
			}
		}

		if (Settings::noclipEnabled)
		{
			RBX::Instance head{ localPlayerModelInstance.findFirstChild("Head") };
			RBX::Instance torso{ localPlayerModelInstance.findFirstChild("Torso") };
			RBX::Instance torso2{ nullptr };
			if (!torso.address)
			{
				torso = localPlayerModelInstance.findFirstChild("UpperTorso");
				torso2 = localPlayerModelInstance.findFirstChild("LowerTorso");
			}

			RBX::Memory::write<int>((void*)((uintptr_t)head.getPrimitive() + Offsets::CanCollide), 0);
			RBX::Memory::write<int>((void*)((uintptr_t)torso.getPrimitive() + Offsets::CanCollide), 0);
			if (torso2.address)
				RBX::Memory::write<int>((void*)((uintptr_t)torso2.getPrimitive() + Offsets::CanCollide), 0);

			RBX::Memory::write<int>((void*)((uintptr_t)hrp.getPrimitive() + Offsets::CanCollide), 0);
		}

		if (Settings::orbitEnabled)
		{
			RBX::Instance plr{ players.findFirstChild(Settings::othersRobloxPlr) };
			RBX::Instance plrMi{ plr.getModelInstance() };
			RBX::Instance plrHrp{ plrMi.findFirstChild("HumanoidRootPart") };

			void* primitive{ hrp.getPrimitive() };

			rot += 0.016f * rotspeed;

			float offsetAngle = (float)rot;
			RBX::Vector3 offset{ (float)(sin(offsetAngle) * eclipse), 0.0f, (float)(cos(offsetAngle) * radius) };

			RBX::Vector3 targetPos{ RBX::Memory::read<RBX::Vector3>((void*)((uintptr_t)plrHrp.getPrimitive() + Offsets::Position))};
			RBX::Vector3 newPos{ targetPos.x + offset.x, targetPos.y + offset.y, targetPos.z + offset.z };

			RBX::Memory::write<RBX::Vector3>((void*)((uintptr_t)primitive + Offsets::Position), newPos);
		}

		renderer.EndRender();

		Sleep(Settings::mainLoopDelay);
	}

	renderer.Shutdown();

	return 0;
}
