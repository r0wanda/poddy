#pragma once
#include <map>
#include <ctime>
#include <string>
#include <vector>
#include <memory>
#include <ranges>
#include <optional>
#include <algorithm>
#include <functional>
#include <type_traits>
#include <unordered_map>
#include <gpod/itdb.h>
#include <taglib/tag.h>
#include <taglib/fileref.h>
#include <util.hpp>

// typedefs
class Gpod;
typedef std::shared_ptr<Gpod> GpodPtr;
class GpodBase;
typedef std::shared_ptr<GpodBase> GpodBasePtr;
class GpodArtwork;
typedef std::shared_ptr<GpodArtwork> GpodArtworkPtr;
typedef std::unordered_map<Itdb_Artwork*, GpodArtworkPtr> GpodPhotoDB;
class GpodTrack;
typedef std::shared_ptr<GpodTrack> GpodTrackPtr;
class GpodAlbum;
typedef std::shared_ptr<GpodAlbum> GpodAlbumPtr;
class GpodArtist;
typedef std::shared_ptr<GpodArtist> GpodArtistPtr;
class GpodSortContainer;
typedef std::shared_ptr<GpodSortContainer> GpodSortContainerPtr;

struct GpodSettings {
	bool eject;
};

struct GpodSortItem {
	std::string sortName;
	bool ascend = true;
	int trackN = -1;
	bool compare(const GpodSortItem &it);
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
class GpodBase : public PodUtil::GetPtr<GpodBase> {
public:
	enum Type {
		Track,
		Artist,
		Album,
		Playlist
	};
	static constexpr std::string typeStr(Type tp);
	GpodBase(Type tp, GpodPtr gp);
	GpodBase(Type tp, std::string nm, GpodPtr gp);
	GpodBase(Type tp, std::string nm, std::string sortNm, GpodPtr gp);
	const Type type;
	std::string name;
	std::string sortName;
	virtual std::string display() const;
	GpodSortMap sort;
	virtual ~GpodBase() = default;
	PodUtil::ErrorQueuePtr errq;

	friend class Gpod;
private:
	GpodPtr gpod = nullptr;
	void errQInit();
};

/**
 * @brief sort gpodbase objects
 * 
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
	std::vector<GpodBasePtr> items;
	PodUtil::ErrorQueuePtr errq;
	
	friend class Gpod;
	friend class GpodBase;
protected:
	bool finalized;
private:
	std::map<std::string, std::vector<GpodBasePtr>> sorts;
	GpodPtr gpod;
};

class GpodArtwork : public PodUtil::GetPtr<GpodArtwork> {
public:
	GpodArtwork(Itdb_Artwork *art, GpodPtr pod);
	void write(GpodTrackPtr tr);
	
	explicit inline operator Itdb_Artwork*() {
		return art;
	}
	explicit inline operator const GdkPixbuf*() const {
		return GDK_PIXBUF(itdb_thumb_to_pixbuf_at_size(static_cast<Itdb_Device*>(*gpod), art->thumbnail, 0, 0)); // 0, 0 = dont scale
	}
	/**
	 * @brief find gpodartwork in gpodphotodb, if not found create new artwork
	 * 
	 * @param gpod 
	 * @param art 
	 * @return GpodArtworkPtr 
	 */
	static GpodArtworkPtr findMake(GpodPtr gpod, Itdb_Artwork *art);
protected:
	GpodPtr gpod;
	Itdb_Artwork *art = nullptr;
private:
	
};
typedef std::pair<uint8_t, uint8_t> _ImageSz;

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
    explicit ImageView(const GdkPixbuf *pxb) : pxb(pxb) {
		if (gdk_pixbuf_get_colorspace(pxb) != GDK_COLORSPACE_RGB) pxb = placeholder;

    }
	explicit ImageView(const GdkPixbuf *pxb) : pxb(pxb) {
		if (gdk_pixbuf_get_colorspace(pxb) != GDK_COLORSPACE_RGB) pxb = placeholder;

    }

	static std::string pxbuf2str(const GdkPixbuf *pxb, uint8_t w, uint8_t h) {

	}

    void Render(ftxui::Screen& screen) override {

        auto origin_image_width = (box_.x_max - box_.x_min + 1) * 4;
        auto origin_image_height = (box_.y_max - box_.y_min + 1) * 8;

        // NOTE: we deliberately don't use image_cache_.at(url_) here. This
        // widget's own ComputeRequirement() (earlier in this same frame)
        // guarantees url_ was in image_cache_ at that point -- but FTXUI
        // computes requirements for the *entire* tree before rendering any
        // of it, so if the number of distinct images on screen is close to
        // or over image_cache_'s capacity, a later widget's
        // ComputeRequirement() can evict this one's entry before we get
        // here. at() would throw std::out_of_range in that case, which
        // nothing catches on the way back up through FTXUI's render loop --
        // an uncaught exception there is a guaranteed std::terminate() /
        // SIGABRT, not a graceful failure. find() + a placeholder fallback
        // means a too-small cache costs you a flickered-back-to-black
        // thumbnail for a frame, not a crash. If you're seeing this happen
        // often, raise the caches with setImageCacheMaxSize() below rather
        // than relying on this fallback as the normal path.
        auto cache_it = image_cache_.find(url_);
        if (cache_it == image_cache_.end()) {
            cache_it = image_cache_.emplace(
                url_, ImageEntry{black_img, g_next_version.fetch_add(1, std::memory_order_relaxed)}).first;
        }
        auto& entry = cache_it->second;
        const cimg_library::CImg<unsigned char>* original = &entry.img;
        uint64_t version = entry.version;

        FitSize container_size(origin_image_width, origin_image_height);
        FitSize new_size = FitSize(original->_width, original->_height).fitted_within(container_size);
        ResizeKey key{url_hash_, new_size.width, new_size.height, version};

        auto it = resized_cache_.find(key);
        if (it != resized_cache_.end()) {
            original = &it->second;
        } else {
            auto img = original->get_resize(
                new_size.width, new_size.height, -100, -100, 5
            );

            it = resized_cache_.emplace(key, std::move(img)).first;
            original = &it->second;
        }

        auto get_pixel = [original](int row, int col) -> unsigned long {
            return (((unsigned long) (*original)(row, col, 0, 0)) << 16)
                | (((unsigned long) (*original)(row, col, 0, 1)) << 8)
                | (((unsigned long) (*original)(row, col, 0, 2)));
        };

        auto screen_y = box_.y_min;

        for (uint16_t y = 0; y <= original->height() - 8; y += 8) {
            auto screen_x = box_.x_min;

            for (uint16_t x = 0; x <= original->width() - 4; x += 4) {
                if(screen_x > box_.x_max)
                    break;

                CharKey char_key{
                    url_hash_,
                    x,
                    y,
                    version,
                    static_cast<uint16_t>(new_size.width),
                    static_cast<uint16_t>(new_size.height)
                };

                const CharData* charData;

                auto cache_it = char_cache_.find(char_key);
                if (cache_it != char_cache_.end()) {
                    charData = &cache_it->second;
                } else {
                    auto [new_it, _] = char_cache_.emplace(char_key, findCharData(get_pixel, x, y, kCharSelectionFlags));
                    charData = &new_it->second;
                }

                std::stringstream output;

                ftxui::Color bgColor(charData->bgColor[0], charData->bgColor[1], charData->bgColor[2]);
                ftxui::Color fgColor(charData->fgColor[0], charData->fgColor[1], charData->fgColor[2]);

                WriteUtf8Codepoint(output, charData->codePoint);

                auto cell = ftxui::Cell();

                cell.background_color = bgColor;
                cell.foreground_color = fgColor;
                cell.character = output.str();

                screen.PixelAt(screen_x++, screen_y) = cell;
            }
            ++screen_y;
        }
    }

	private:
		ImgMode mode;
		bool bw;
    	const GdkPixbuf *pxb;
		static const GdkPixbuf *placeholder;
	};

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
	GpodSortContainerPtr tracks;
	GpodSortContainerPtr artists;
	GpodSortContainerPtr albums;
	GpodSortContainerPtr playlists;
	std::unordered_map<std::string, GpodArtistPtr> artistMap;
	GpodPhotoDB photoDB;

	Gpod(const std::string &dbPath);

	void addTrack(GpodTrackPtr tr);
	void addArtist(GpodArtistPtr ar);
	void addAlbum(GpodAlbumPtr al);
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
