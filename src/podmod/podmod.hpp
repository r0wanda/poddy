#pragma once
#include <string>
#include <memory>
#include <functional>
#include <filesystem>
#include <ftxui/component/component.hpp>
#include <ftxui/component/app.hpp>
#include <ftxui/dom/elements.hpp>
#include <util.hpp>


class Tui;
class Poddy;
class Gpod;

/**
 * @brief podmod without window
 * 
 */
class IndepPodMod {
public:
	const std::string name;
	/**
	 * @brief IndepPodMod constructor
	 * 
	 * @param _name name of the module
	 */
	IndepPodMod(std::string _name, Poddy *pod);
	PodUtil::ErrorQueuePtr errq;
	virtual ~IndepPodMod() = default;
protected:
	std::filesystem::path configPath;
	std::filesystem::path cachePath;
	Poddy *poddy;
	Gpod *gpod;
	Tui *tui;
};

/**
 * @brief module with window
 * 
 */
class PodMod : public virtual IndepPodMod {
public:
	ftxui::Component content;
	PodMod();
	virtual ~PodMod() = 0;
protected:
};
typedef std::function<PodMod*(Poddy*)> PodModWrapper;
//typedef std::function<IndepPodModPtr(std::shared_ptr<Poddy>)>& IndepPodModWrapper;
#define WRAPPODMOD(base) static_cast<PodModWrapper>([](Poddy *pod) -> PodMod* { return new base(pod); })
