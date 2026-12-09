#pragma once
#include <vector>
#include <string>
#include <memory>
#include <functional>
#include <filesystem>
#include <unordered_set>
#include <util.hpp>
#include "podmod.hpp"
#include <settings.hpp>
#ifdef IS_LINUX
#include <dlfcn.h>
#endif

class Poddy;

struct ModManagerSettings {
	std::vector<std::string> manifests;
	std::vector<std::string> installed;
};

/*
struct PodModWrap {
	virtual PodModPtr get(std::shared_ptr<Poddy> pod) = 0;
};
#define WRAPPODMOD(name, base, ...) class name : public PodModWrap { virtual PodModPtr get(std::shared_ptr<Poddy> pod) { return std::make_shared<base>(pod, __VA_ARGS__); } };
*/

typedef PodMod* (*dypodmod_t)(Poddy*);
typedef void (*dypodmodclose_t)(PodMod*);

class DyPodMod {
public:
	DyPodMod(std::string path, Tui *tui);
	PodMod *get(Poddy *pod);
	void *free();
	virtual ~DyPodMod();
	PodUtil::ErrorQueuePtr errq;
private:
	dypodmod_t init;
	dypodmodclose_t close;
	PodMod *rawPtr;
	void *handle;
};

typedef std::function<bool(const std::string&, const std::string&)> _PodModComp;
class ModManager : public PodSettings {
public:
	ModManager(Poddy *pod, SettingsIface *siface);
	void loadExternal(const std::string &path);
	void addTab(PodMod *tab);
	std::map<std::string, PodMod*, _PodModComp> tabs;
	~ModManager();
private:
	std::vector<std::string> order;
	SettingsIface *settings;
	std::unordered_set<DyPodMod*> externs;
};
