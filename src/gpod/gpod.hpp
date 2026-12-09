#pragma once
#include <map>
#include <ctime>
#include <string>
#include <vector>
#include <memory>
#include <ranges>
#include <cstdint>
#include <optional>
#include <algorithm>
#include <functional>
#include <type_traits>
#include <unordered_map>
#include <gpod/itdb.h>
#include <taglib/tag.h>
#include <taglib/fileref.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <ftxui/dom/elements.hpp>
#include <util.hpp>

// typedefs
class Gpod;
//typedef std::shared_ptr<Gpod> GpodPtr;
class GpodBase;
//typedef std::shared_ptr<GpodBase> GpodBasePtr;
class GpodArtwork;
//typedef std::shared_ptr<GpodArtwork> GpodArtworkPtr;
typedef std::unordered_map<Itdb_Artwork*, GpodArtwork*> GpodPhotoDB;
class GpodTrack;
//typedef std::shared_ptr<GpodTrack> GpodTrackPtr;
class GpodAlbum;
//typedef std::shared_ptr<GpodAlbum> GpodAlbumPtr;
class GpodArtist;
//typedef std::shared_ptr<GpodArtist> GpodArtistPtr;
class GpodSortContainer;
//typedef std::shared_ptr<GpodSortContainer> GpodSortContainerPtr;

struct GpodSettings {
	bool eject;
};

struct GpodSortItem {
	std::string sortName;
	bool ascend = true;
	int trackN = -1;
	bool operator<(const GpodSortItem &it);
};
struct GpodBaseInfo {
	
};
/**
 * @brief Gpod* sorting methods
 * { display name, { string to sort, ascending? } }
 */
typedef std::map<const std::string, GpodSortItem> GpodSortMap;

/**
 * @brief gpod base class
 * 
 */
class GpodBase {
public:
	enum Type {
		Track,
		Artist,
		Album,
		Playlist
	};
	static constexpr std::string typeStr(Type tp);
	GpodBase(Type tp, Gpod *gp);
	GpodBase(Type tp, std::string nm, Gpod *gp);
	GpodBase(Type tp, std::string nm, std::string sortNm, Gpod *gp);
	const Type type;
	std::string name;
	std::string sortName;
	virtual std::string display() const;
	GpodSortMap sort;
	virtual ~GpodBase() = default;
	PodUtil::ErrorQueuePtr errq;

	friend class Gpod;
private:
	Gpod *gpod = nullptr;
	void errQInit();
};

/**
 * @brief sort gpodbase objects
 * takes ownership of objects, will free when closed
 * should remain open until end of program
 */
class GpodSortContainer : public PodUtil::GetPtr<GpodSortContainer> {
public:
	GpodSortContainer(GpodPtr gp);
	GpodSortContainer(std::vector<GpodBasePtr> vec, GpodPtr gp);
	
	std::vector<GpodBasePtr> get(const std::string &key);
	void sort(std::string key);
	void initSorts();
	void addItem(GpodBasePtr base);
	void finalize();
	std::vector<std::string> sortKeys() const;

	std::string currentName;
	bool ascending;
	std::vector<GpodBase*> items;
	PodUtil::ErrorQueuePtr errq;
	
	~GpodSortContainer();

	friend class Gpod;
	friend class GpodBase;
protected:
	bool finalized;
private:
	std::map<std::string, std::vector<GpodBase>> sorts;
	GpodPtr gpod;
};

struct ImgViewCache {
	int mode;
	int w;
	int h;
	bool operator==(const ImgViewCache &ivc);
	inline bool operator!=(const ImgViewCache &ivc) {
		return !operator==(ivc);
	}
};
class ImageView: public ftxui::Node {
public:
	enum ImgMode {
		ASCII,
		BLOCK,
		HBLOCK,
		SIXEL,
		KITTY,
		ITERM
	};
    explicit ImageView(GdkPixbuf *_pxb);
	explicit ImageView(const GdkPixbuf *_pxb);
	void setMode(ImgMode m);

    void Render(ftxui::Screen& screen) override;
	~ImageView();
private:
	ImgViewCache cache;
	ftxui::Cell *lastImg;
	ImgMode mode;
	std::function<ftxui::Cell(int x, int y)> ascii(const GdkPixbuf *npxb);
	std::function<ftxui::Cell(int x, int y)> block(const GdkPixbuf *npxb);
	std::function<ftxui::Cell(int x, int y)> hblock(const GdkPixbuf *npxb);
	GdkPixbuf *pxb;
	static const GdkPixbuf *placeholder;
};

class GpodArtwork : public PodUtil::GetPtr<GpodArtwork> {
public:
	GpodArtwork(Itdb_Artwork *art, GpodPtr pod);
	//void write(GpodTrackPtr tr);
	std::shared_ptr<ImageView> makeImageView();
	
	explicit inline operator Itdb_Artwork*() {
		return art;
	}
	explicit operator GdkPixbuf*() const;
	/**
	 * @brief find gpodartwork in gpodphotodb, if not found create new artwork
	 * 
	 * @param gpod 
	 * @param art 
	 * @return GpodArtworkPtr 
	 */
	static GpodArtworkPtr findMake(Itdb_Artwork *art, GpodPtr gpod);
protected:
	GpodPtr gpod;
	Itdb_Artwork *art = nullptr;
private:
	
};
typedef std::pair<uint8_t, uint8_t> _ImageSz;

struct GpodTrackData {
	GpodTrackData() = default;
	GpodTrackData(Itdb_Track *tr);
	std::string genre;
	std::string filetype;
	std::string comment;
	std::string category;
	std::string composer;
	std::string description;
	int id;
	unsigned int size;
	unsigned int tracklen;
	int cdN;
	int cds;
	unsigned int trackN;
	unsigned int tracks;
	int bitrate;
	int samplerate;
	int year;
	int volume;
	int soundcheck;
};
/*struct GpodTrackSort {
	std::string sort_title;
	std::string sort_composer;
	std::string sort_tvshow;
};*/
struct GpodTrackPlayData {
	GpodTrackPlayData(Itdb_Track *tr);
	unsigned short playcount;
	unsigned short recentPlaycount;
	unsigned long ts;
};

class GpodTrack : public GpodBase {
public:
	GpodArtistPtr artist;
	GpodAlbumPtr album;
	GpodTrackPlayData playData;
	GpodTrackData trackData;
	GpodArtworkPtr artwork;
	
	GpodTrack(Itdb_Track *tr, GpodPtr gp);
	GpodTrack(TagLib::FileRef ref, GpodPtr gp);
	void setArtist(GpodArtistPtr ar);
	void setAlbum(GpodAlbumPtr al);
	std::string display() const override;
	explicit inline operator Itdb_Track*() {
		return track;
	}
protected:
	Itdb_Track *track = nullptr;
};

class GpodAlbum : public GpodBase {
public:
	GpodArtistPtr artist;
	GpodArtworkPtr artwork;
	// not gpodsortcontainer bc album tracks have a set order
	// maybe in future add sorting in album view? cant think of a reason tho
	std::vector<GpodTrackPtr> tracks;

	GpodAlbum(const std::string &n, const std::string &sortNm, int year, Itdb_Artwork *art, GpodArtistPtr arst, GpodPtr gp);

	void addTrack(GpodTrackPtr tr);

	std::string display() const override;
protected:
//	void finalize();
};

struct GpodArtistSort {
	std::string sort_artist;
};

class GpodArtist : public GpodBase {
public:
	GpodSortContainerPtr tracks;
	GpodSortContainerPtr albums;

	GpodArtist(const std::string &n, const std::string &sortNm, GpodPtr gp);

	void addTrack(GpodTrackPtr tr);
	void addAlbum(GpodAlbumPtr al, bool addTracks = false);
	std::optional<GpodAlbumPtr> getAlbum(std::string name);
	//std::string display() const override;
	void finalize();
protected:
};

#define GPODARTIST(b) GPODBASEPTR_CAST(b, GpodArtist)

class GpodPlaylist : public GpodBase {
public:
	std::vector<GpodTrackPtr> tracks;
	explicit inline operator Itdb_Playlist*() {
		return plist;
	}
protected:
	Itdb_Playlist *plist;
};

#define GPODPLAYLIST(b) GPODBASEPTR_CAST(b, GpodPlaylist)


class Gpod : public PodUtil::GetPtr<Gpod> {
public:
	GpodSortContainer tracks;
	GpodSortContainer artists;
	GpodSortContainer albums;
	GpodSortContainer playlists;
	std::unordered_map<std::string, GpodArtistPtr> artistMap;
	GpodPhotoDB photoDB;

	Gpod(const std::string &dbPath);

	void addTrack(GpodTrack *tr);
	void addArtist(GpodArtist *ar);
	void addAlbum(GpodAlbum *al);
	void process(std::function<void(int)> perCb);
	void eject();

	explicit inline operator Itdb_iTunesDB*() {
		return itdb;
	}
	explicit inline operator Itdb_Device*() {
		return itdb->device;
	}

	PodUtil::ErrorQueuePtr errq;
	~Gpod();

	friend class GpodTrack;
	friend class GpodAlbum;
	friend class GpodArtist;
	friend class GpodPlaylist;
	friend class GpodSortContainer;
protected:
	Itdb_iTunesDB *itdb = nullptr;
	const std::string path;
};
