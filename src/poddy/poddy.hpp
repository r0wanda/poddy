#pragma once
#include <vector>
#include <tui.hpp>
#include <util.hpp>
#include <gpod.hpp>
#include <podmod.hpp>
#include <finddev.hpp>
#include <manager.hpp>
#include <settings.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>

class Poddy;

/**
 * @brief ipod interface window
 * 
 */
class PoddyMain : public PodSettingsMod {
public:
	PoddyMain(Poddy *pod);
	
	void loadMainMenu();
private:
	int selected;
	ftxui::Component controls;

	ftxui::Component mainMenu;
	ftxui::MenuEntryOption menuEntryOpt(GpodBase *item);
	void updateInfo();
	GpodBase *currentItem;

	ftxui::Component info;
};

class Poddy {
public:
	Tui tui;
	Gpod *gpod;
	FindDev findd;
	SettingsIface *settings;
	ModManager modules;
	PodUtil::ErrorQueuePtr errq;
	Poddy(const std::vector<PodModWrapper> &mods);
	void findIpod();

	~Poddy();
};
