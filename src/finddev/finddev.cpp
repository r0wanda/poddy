#include "finddev.hpp"
#include <regex>
#include <string>
#include <iostream>
#include <algorithm>
#include <unordered_set>
#include <ftxui/screen/color.hpp>
#include <util.hpp>

#ifdef IS_LINUX
#include <udisks/udisks.h>
#include <glib.h>
#endif

bool searchIpod(std::string str) {
	if (str.empty()) return false;
	static const std::regex rex("ipod", std::regex::icase);
	return std::regex_search(str, rex);
}

#ifdef IS_LINUX
DiskDev::DiskDev(UDisksBlock *b, UDisksFilesystem *fs, FindDev *fd):
	uuid(udisks_block_get_id_uuid(b)), path(udisks_block_get_device(b)),
	dev(fs), findd(fd) {
	std::string _name = udisks_block_get_id_label(b);
	std::string id = udisks_block_get_drive(b);
	g_object_unref(b);
	if (_name.empty()) {
		if (id.empty()) {
			_name = "unnamed disk";
			isIpod = 2;
		} else _name = id;
	} else if (searchIpod(id) || searchIpod(_name)) isIpod = 0;
	else isIpod = 1;
	name = _name;
}
#endif

static void deviceChange([[ maybe_unused ]] GDBusObjectManager *manager, [[ maybe_unused ]] GDBusObject *obj, gpointer data) {
	FindDev *dev = static_cast<FindDev*>(data);
	dev->refresh();
}
static void notifWorker(std::stop_token tok, FindDev *findd) {
	GMainContext *ctx = g_main_context_new();
	g_main_context_push_thread_default(ctx);
	GError *err = nullptr;
	UDisksClient *client = udisks_client_new_sync(nullptr, &err);
	GDBusObjectManager *manager = udisks_client_get_object_manager(client);
	std::stop_callback cb(tok, [ctx] {
		g_main_context_wakeup(ctx);
	});
	if (err) {
		findd->errq->error(err->message);
		goto workerCleanup;
	}

	g_signal_connect(manager, "object-added", G_CALLBACK(deviceChange), findd);
	g_signal_connect(manager, "object-removed", G_CALLBACK(deviceChange), findd);

	while (!tok.stop_requested()) {
		g_main_context_iteration(ctx, true);
	}

	workerCleanup:;
	if (client) g_object_unref(client);
	g_main_context_pop_thread_default(ctx);
	g_main_context_unref(ctx);
}

FindDev::FindDev(Tui *_tui): tui(_tui), menuSel(0), path("") {
#ifdef IS_LINUX
	GError *err = nullptr;
    client = udisks_client_new_sync(nullptr, &err);
    
    if (err) {
		errq->error(err, true);
		return;
	}

    manager = udisks_client_get_object_manager(client);
#endif
	refresh();
	start();

	using namespace ftxui;
	
	popup = PodUtil::DynamicRenderer(&menu, [this] {
		return vbox({
			hbox({text(devs[menuSel]->name) | bold}),
			menu->Render() | frame | size(HEIGHT, LESS_THAN, 10)
		});
	});

	popup |= CatchEvent([this](Event ev) {
		if (ev == Event::Return) {
			std::string msg = "connecting to " + devs[menuSel]->name;
			Render(*tui->app, text(msg) | size(HEIGHT, EQUAL, 5) | size(WIDTH, EQUAL, msg.size() + 2) | border);
			tui->app->Print();
			if (!devs[menuSel]->connect().empty()) tui->app->ExitLoopClosure()();
			return true;
		} else if (ev == Event::r) {
			refresh();
			return true;
		}
		return false;
	});
}

void FindDev::setupPopup() {
	menuSel = std::min(menuSel, (int)devs.size() - 1);
	static constexpr std::array<std::string, 3> icons{"✓", "?", "✕"};
	using namespace ftxui;
	Components ents;
	for (const DiskDev *dd : devs) {
		MenuEntryOption opt;
		opt.transform = [dd](EntryState st) {
			st.label = (st.active ? "> " : "  ") + st.label;
			Element e = text(st.label);
			switch (dd->isIpod) {
			case 0:
				e = hbox({
					e, text(" "),
					text(icons[0]) | color(Color::Green)
				});
				break;
			case 1:
				e = hbox({
					e, text(" "),
					text(icons[1]) | color(Color::Yellow)
				});
				break;
			default:
				e = hbox({
					e, text(" "),
					text(icons[2])
				});
				if (!st.focused) e |= color(Color::GrayDark);
			}
			if (st.focused) e |= inverted;
			return e;
		};
		std::string txt = dd->path + ": " + dd->name;
		ents.push_back(MenuEntry(txt, opt));
	}
	menu = Container::Vertical(ents, &menuSel);
}

void FindDev::start() {
	notifLoop = std::jthread(notifWorker, this);
}

void FindDev::stop() {
	notifLoop.request_stop();
}

void FindDev::refresh() {
#ifdef IS_LINUX
	std::unordered_set<std::string> uuids;
	GList *objects = g_dbus_object_manager_get_objects(manager);

    for (GList *l = objects; l != nullptr; l = l->next) {
        UDisksObject *object = UDISKS_OBJECT(l->data);
        UDisksBlock *block = udisks_object_get_block(object);
		UDisksFilesystem *fs = udisks_object_get_filesystem(object);
		if (block == nullptr || fs == nullptr) {
			if (block) g_object_unref(block);
			if (fs) g_object_unref(fs);
			continue;
		}

		std::string uuid(udisks_block_get_id_uuid(block));
		uuids.insert(uuid);
		// check if dev is already in list
		if (std::find_if(devs.begin(), devs.end(), [&uuid](const DiskDev *d) -> bool {
			return d->uuid == uuid;
		}) != devs.end()) continue;

		// create new dev if not yet added
		DiskDev *ddev = new DiskDev(block, fs, this);
		devs.push_back(ddev);
    }
	std::erase_if(devs, [&uuids](DiskDev *dd) {
		if (uuids.contains(dd->uuid)) return false;
		else {
			delete dd;
			return true;
		}
	});
    g_list_free_full(objects, g_object_unref);
#endif
	std::sort(devs.begin(), devs.end(), [](const DiskDev *a, const DiskDev *b) {
		return a->isIpod < b->isIpod;
	});
	setupPopup();
}

FindDev::~FindDev() {
#ifdef IS_LINUX
	g_object_unref(client);
#endif
	for (DiskDev *dd : devs) {
		delete dd;
	}
}

std::string DiskDev::connect() {
#ifdef IS_LINUX
	const gchar *const *mp = udisks_filesystem_get_mount_points(dev);
	if (mp != nullptr) {
		if (mp[0] != nullptr) return std::string(mp[0]);
	}
	GVariantBuilder bd;
	g_variant_builder_init(&bd, G_VARIANT_TYPE_VARDICT);
	GVariant *opt = g_variant_builder_end(&bd);

	gchar *mountPath;
	std::string mnt;
	GError *err = nullptr;

	if (udisks_filesystem_call_mount_sync(dev, opt, &mountPath, NULL, &err)) {
		mnt = mountPath;
		g_free(mountPath);
	} else {
		findd->errq->error(err);
		return "";
	}
#endif

	findd->connected = this;
	findd->path = mnt;
	return mnt;
}

DiskDev::~DiskDev() {
#ifdef IS_LINUX
	g_object_unref(dev);
#endif
	if (findd->connected == this) findd->connected = nullptr;
}

/*int main() {
	FindDev findd;
	for (DiskDev *dd : findd.devs) {
		std::cout << dd->path << ": " << dd->name << " " << (int)dd->isIpod << std::endl;
		//if (dd->path == "/dev/sdc1") std::cout << dd->connect() << std::endl;
	}
	return 0;
}*/
