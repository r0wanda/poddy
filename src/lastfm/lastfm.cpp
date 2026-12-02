#include <regex>
#include <string>
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include <string.h>
#include <iostream>
#include <gpod/itdb.h>
#include <openssl/evp.h>
#include <openssl/md5.h>
#include <httplib.h>
#include "lastfm.hpp"
#include "cache.hpp"
#include <gpod.hpp>
#define GERROR(e, fatal) if (e) { if (e->message) std::cerr << e->message; g_error_free(e); e = NULL; if (fatal) return 1; }

struct LastFmSettings {
	std::string apiKey;
	std::string apiSecret;
	bool useCache = false;
	std::vector<std::string> ignoredArtists;
};

LastfmIgnList::LastfmIgnList(const nlohmann::json &list) {
	
}

LastfmIgnore::LastfmIgnore(const nlohmann::json &sch) {
	// TODO: patch
	schema.validate(sch);
	
}

Lastfm::Lastfm(const char *key, const char *sec):
	apikey(key), secret(sec),
	userAgent("poddy (https://github.com/r0wanda/poddy)"),
	client("https://ws.audioscrobbler.com/2.0/"),
	cache(cachePath / "lastpod.db", configPath / "ignore.json") {
	client.set_default_headers({
		{ "User-Agent", userAgent }
	});
};

nlohmann::json Lastfm::fetch(const std::string &method, std::map<std::string, std::string> opts) {
	std::string sig = "";
	httplib::Params param;
	opts.insert({
		{ "api_key", apikey },
		{ "method", method }
	});
	bool first = true;
	for (const std::pair<std::string, std::string> &opt : opts) {
		param.insert(opt);
		sig += opt.first + opt.second;
	}
	param.insert({ "format", "json" });
	sig += secret;
	param.insert({ "api_sig", md5(sig) });

	auto res = httplib::Get("/", params);
	if (!res) {
		errq->error(httplib::to_string(res.error()));
		return nlohmann::json::parse("{}");
	}

	nlohmann::json res = nlohmann::json::parse(res->body);
	if (res.contains("error")) errq->error(res["error"] << ": " << res.value("message", "no message"));
	return res;
}

nlohmann::json Lastfm::post(const std::string &method, std::map<std::string, std::string> opts) {
	std::string sig = "";
	httplib::Params param;
	opts.insert({
		{ "api_key", apikey },
		{ "method", method },
		{ "sk", sk }
	});
	for (const std::pair<std::string, std::string> &opt : opts) {
		param.insert(opt);
		sig += opt.first + opt.second;
	}
	sig += secret;
	param.insert({ "api_sig", md5(sig) });
	param.insert({ "format", "json" });

	//std::cout << body << std::endl;
	httplib::Headers headers = {
		{ "Content-Type", "application/x-www-form-urlencoded" },
		{ "Content-Length", std::to_strong(body.length()) }
	};
	auto res = client.Post("/", headers, param)

	if (!res) {
		errq->error(httplib::to_string(res.error()))
		return nlohmann::json::parse("{}");
	}

	nlohmann::json res = nlohmann::json::parse(res->body);
	if (res.contains("error")) errq->error(res["error"] << ": " << res.value("message", "no message"));
	return res;
}

nlohmann::json Lastfm::authfetch(std::string method, std::map<std::string, std::string> opts) {
	opts["sk"] = sk;
	return fetch(method, opts);
}

void Lastfm::load() {
	if (!cache.lfmsk.empty()) {
		sk = cache.lfmsk;
		nlohmann::json res = authfetch("user.getInfo", {});
		try {
			username = res.at("user").at("name");
			return;
		} catch (const std::exception &ex) {
			errq->error(ex);
		}
	}
	//std::cout << "logging in" << std::endl;
	login();
	cache.lfmsk = sk;
	return;
}

void Lastfm::login() {
	auto tok = fetch("auth.getToken", {});
	std::string token = tok["token"];

	std::cout << "\"https://www.last.fm/api/auth/?api_key=" + apikey + "&token=" + token + "\"" << std::endl;
#ifdef IS_LINUX
	// TODO: options
	std::string cmd = "xdg-open \"https://www.last.fm/api/auth/?api_key=" + apikey + "&token=" + token + "\"";
	std::system(cmd.c_str());
#endif
	// TODO: tui 
	//std::cout << "press enter when authentication is complete";
	//std::cin.ignore();

	nlohmann::json session = fetch("auth.getSession", {{ "token", token }});
	std::string name;
	try {
		sk = session.at("session").at("key");
		name = session.at("session").at("name")
	} catch (const std::exception &ex) {
		// TODO: handle errors
	}
	// TODO: display
	std::cout << "logged in as " << name << std::endl;
}

LastfmResponse Lastfm::scrobble(const std::vector<const GpodTrackPtr> &tracks, const std::vector<unsigned long> &tss) {
	std::map<std::string, std::string> body;
	if (tracks.size() != tss.size()) {
		errq->error("invalid scrobble batch");
		return LastfmResponse{tracks.size(), 0};
	}
	LastfmResponse report;
	int i = 0;
	for (const GpodTrackPtr &sc : tracks) {
		if (i == 50) {
			errq->warn("too many tracks in one batch");
			report.ignored += sc.size() - 50;
			break;
		}
		body[scrobbleI(i, "artist")] = std::string(sc->artist->name);
		body[scrobbleI(i, "track")] = std::string(sc->title);
		body[scrobbleI(i, "timestamp")] = std::to_string(tss.at(i));
		body[scrobbleI(i, "album")] = std::string(sc->album->title);
		body[scrobbleI(i, "duration")] = std::to_string(sc->track->tracklen / 1000);
		prev = sc;
		sc = sc->next;
		i++;
	}

	nlohmann::json res = post("track.scrobble", body);
	//std::cerr << res << std::endl;
	// TODO: report which tracks were ignored
	if (res.contains("error")) {
		report.ignored = tracks.size();
	} else {
		try {
			const nlohmann::json &attr = res.at("scrobbles").at("@attr");
			report.ignored += attr.at("ignored");
			report.accepted += attr.at("accepted");
		} catch (const std::exception &ex) {
			report.ignored(tracks.size());
		}
	}
	
	return report;
}

std::string Lastfm::getUsername() {
	return username;
}

std::string Lastfm::scrobbleI(int i, std::string key) const {
	std::string str = key + "[" + std::to_string(i) + "]";
	return str;
}

std::string Lastfm::md5(const std::string &sig) {
	std::ostringstream ssig;
	unsigned char digest[MD5_DIGEST_LENGTH];
#if OPENSSL_VERSION_NUMBER >= 0x30000000L
	EVP_Q_digest(NULL, "MD5", NULL, sig.c_str(), sig.size(), digest, NULL);
#else
	MD5_CTX ctx;
	MD5_Init(&ctx);
	MD5_Update(&ctx, sig.c_str(), sig.size());
	MD5_Final(digest, &ctx);
#endif
	for (int i = 0; i < MD5_DIGEST_LENGTH; i++) {
		ssig << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(digest[i]);
	}
	return ssig.str();
}

void Lastfm::scrobbleDb() {
	//std::string inp;

	//Lastfm lfm(std::getenv("LASTFM_API_KEY"), std::getenv("LASTFM_API_SECRET"));

	/*GError *err = nullptr;
	Itdb_iTunesDB *itdb;
	if (inp.empty()) {
		if (argc < 2) {
			std::cerr << "usage: " << g_path_get_basename(argv[0]) << " <mountpoint>" << std::endl;
			return 1;
		}
		inp = argv[1];
	}

	itdb = itdb_parse(inp.data(), &err);
	GERROR(err, true);*/

	//std::cout << "tracks: " << gpod->tracks.size() << std::endl;
	LastfmResponse report;
	
	std::vector<const GpodTrackPtr> scrobbles;
	std::vector<unsigned long> tss;
	for (const GpodTrackPtr &gtr : gpod.tracks) {
		GpodTrackPlayData tr = gtr->playData;
		if (tr->playcount < 1) continue;

		unsigned short playcount = tr.playcount;
		cache.dbset(&cache.db, gtr->title, tr.playcount, ts);
		auto cData = cache.dbget(&cache.initdb, tr);

		if (ts <= cData.second) continue;
		int plays = playcount - cData.first;
		for (int i = 0; i < plays; i++) {
			if (scrobbles.size() == 48) {
				report += scrobble(scrobbles, tss);
				tss.clear();
				scrobbles.clear();
			}
			// add 60 seconds between repeated tracks bc itdb doesnt track all timestamps for plays
			tss.push_back(tr.ts + i * 60);
			scrobbles.push_back(gtr);
		}
	}
	report += scrobble(scrobbles, tss);
	
	//std::cout << "scrobbled " << (total + n) << " songs" << std::endl;
	//std::cout << "ignored " << ign << " songs" << std::endl;

	cache.write();
	return 0;
}
