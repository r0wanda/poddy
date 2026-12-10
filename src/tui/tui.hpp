#pragma once
#include <memory>
#include <ftxui/component/component.hpp>
#include <ftxui/component/app.hpp>
#include <ftxui/dom/elements.hpp>
#include <util.hpp>

class PodMod;
class Tui;
class Poddy;

class TuiErrorQueue : public PodUtil::ErrorQueue {
public:
	TuiErrorQueue(Tui *tuiPtr);
	void error(PodUtil::ErrQ err) override;
private:
	Tui *tui;
};

class ProgressBar {
public:

};

/**
 * extensible tui framework to manage and displat modules
 */
class Tui {
public:
	ftxui::App *app;
	ftxui::Component renderer;
	ftxui::Component container;
	ftxui::Components tabsC;
	std::vector<ProgressBar*> prog;
	
	Tui(Poddy *pod);
	void refreshTabs();
	void popup(ftxui::Component pop);
	void dispError(PodUtil::ErrQ err);
	PodMod *getCurTab();
	PodUtil::ErrorQueuePtr errq;
private:
	ProgressBar totalProg;
	Poddy *poddy;
	int curTab;
	std::vector<std::string> tabNames;
	ftxui::Component tabmenu;
	ftxui::Component toggle;
};
