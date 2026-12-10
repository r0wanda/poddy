#include "manager.hpp"
#include <algorithm>
#include <tui.hpp>

DyPodMod::DyPodMod(std::string path, Tui *tui): errq(std::make_shared<PodUtil::ErrorQueue>(path, tui->errq)),
init(nullptr), close(nullptr), rawPtr(nullptr) {
	// init handle, wait to actually load symbols
	handle = dlopen(path.c_str(), RTLD_LAZY);
	char *err = dlerror();
	if (!handle || err) {
		if (err) errq->error(err);
		else errq->error("couldn't load " + path);
		return;
	}
}

PodMod *DyPodMod::get(Poddy *pod) {
	if (rawPtr) return rawPtr;
	if (!handle) return nullptr;

	init = reinterpret_cast<dypodmod_t>(dlsym(handle, "create_object"));
	char *err = dlerror();
	if (err) {
		errq->error(err);
		return nullptr;
	}
	close = reinterpret_cast<dypodmodclose_t>(dlsym(handle, "free_object"));
	err = dlerror();
	if (err) {
		errq->error(err);
		return nullptr;
	}

	rawPtr = init(pod);

	return rawPtr;
}

void *DyPodMod::free() {
	if (!rawPtr) return nullptr;
	close(rawPtr);
	init = nullptr;
	close = nullptr;
	dlclose(handle);
	handle = nullptr;
	void *ptr = rawPtr; // for indexing purposes
	rawPtr = nullptr;
	return ptr;
}
DyPodMod::~DyPodMod() {
	free();
}

ModManager::ModManager(Poddy *pod, SettingsIface *siface): IndepPodMod::IndepPodMod("mod manager", pod), settings(siface) {
	tabs = decltype(tabs)([this](const std::string &a, const std::string &b) -> bool {
		// sort tabs by preset order
		return std::find(order.begin(), order.end(), a) < std::find(order.begin(), order.end(), b);
	});
	addTab(siface);
}

void ModManager::addTab(PodMod *tab) {
	// default: use cached order
	auto orderIt = std::find(order.begin(), order.end(), tab->name);
	if (orderIt == order.end()) {
		// fallback: use order specified by manifest
		
		if (PodManifestMod *mod = dynamic_cast<PodManifestMod*>(tab)) {
			orderIt = std::find(order.begin(), order.end(), mod->manifest.before);
		} else if (orderIt == order.end()) {
			// fallback: insert before settings tab
			orderIt = std::find(order.begin(), order.end(), settings->name);
			// secret fallback: insert at end if settings isnt found for some reason (bc find returns end)
		}
	}
	// order determines map sort
	order.insert(orderIt, tab->name);
	tabs.insert({ tab->name, tab });
	tui->refreshTabs();
}

void ModManager::loadExternal(const std::string &path) {
	DyPodMod *dym = new DyPodMod(path, tui);
	externs.insert(dym);
	addTab(dym->get(poddy));
}

ModManager::~ModManager() {
	// external mods use different free mechanism
	std::unordered_set<void*> ign;
	for (DyPodMod *dy : externs) {
		void *ptr = dy->free();
		ign.insert(ptr);
	}
	// free internal mods, ignoring externs
	for (auto &p : tabs) {
		if (ign.contains(reinterpret_cast<void*>(p.second))) continue;
		delete p.second;
	}
}
