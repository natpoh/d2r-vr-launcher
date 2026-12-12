// deps.h - the shared dependency the launcher fetches for the mods (D2RLoader), and the checks that the files in the game folder
// are the ones a mod needs. The network itself is NOT here: a downloader is an interface (the prototype has none).
//
// Rules (from the two installers that exist today, which agree): a download is accepted only when its SHA-256 is one of the
// reviewed ones - an unknown hash stops everything before any game file is written; a verified file in the cache is reused
// by every mod; the files in the game folder are still checked against what the SELECTED mod needs.
#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "manifest.h"
#include "util.h"

namespace vrml {

struct Pin {
    std::string id;                       // "d2rloader"
    std::string version;                  // "1.4.1-beta"
    std::string url;
    std::string file;                     // the cache file name
    std::vector<std::string> sha256;      // every reviewed archive hash
    std::vector<std::string> hosts;       // the servers the download may go through, redirects included (empty: a test's loopback server only)
};

// D2RLoader 1.4.1-beta: the ZIP of D2RLoader's GitHub release v1.4.1-beta, the file D2R VR's Setup fetches (since 0.232) and whose hash
// d2r-pcvr's install.py pins too (Unleashed 0.4.1 needs it). On 2026-12-02 upstream took every earlier release down, 1.3.1-beta included: its address on d2rloader.net now
// hands out 1.4.0-beta, so the names there follow whatever release is current. The GitHub release is asked instead (it answers with a
// redirect to GitHub's file server); any other file is refused.
const Pin& D2RLoaderPin();

// The D2RLoader releases whose files count as reviewed in a game folder, newest first: the pinned 1.4.1-beta, 1.4.0-beta (the pin of
// launcher 0.3.8's first build) and 1.3.1-beta, the release both mods were made for before them. A folder with 1.4.0-beta is left as
// it is too. 1.3.1-beta cannot be downloaded any more, but a game folder that has it is left as it is:
// moving to 1.4.0-beta is the player's choice (once 1.4.0-beta has saved a character, 1.3.1-beta cannot read it). Each with the SHA-256
// of D2RLoader.exe, D2RCore.dll and d2rloader.mpq as unpacked from its reviewed ZIP; the built-in manifests' requires[d2rloader] accept
// exactly these (tests/deps_test.cpp).
struct LoaderRelease {
    std::string version;                            // "1.4.1-beta"
    std::map<std::string, std::string> sha256;      // the game-relative file ("D2RLoader.exe") -> its SHA-256
};
const std::vector<LoaderRelease>& ReviewedLoaders();
// The reviewed release ALL of whose files have these hashes (keyed like LoaderRelease::sha256); null when there is none: a file missing
// or another one, or the files of two releases mixed.
const LoaderRelease* ReviewedLoaderOf(const std::map<std::string, std::string>& sha256);
// The reviewed versions for a sentence: "1.4.1-beta or 1.4.0-beta or 1.3.1-beta".
std::string ReviewedLoaderVersions();

bool HashAccepted(const std::vector<std::string>& accepted, const std::string& hex);   // case-insensitive

// How far a download is: bytes so far and in all (0 = not known). Returning false cancels it.
using ProgressFn = std::function<bool(uint64_t done, uint64_t total)>;

class Downloader {
public:
    virtual ~Downloader() = default;
    // Fetch url into `dest` (any partial file is the downloader's to clean). false + *error on failure.
    virtual bool Fetch(const std::string& url, const fs::path& dest, std::string* error) = 0;
    // Optional: report progress of the next Fetch calls (a downloader that has none ignores it); cancelling makes Fetch fail with WasCancelled().
    virtual void SetProgress(ProgressFn) {}
    virtual bool WasCancelled() const { return false; }
};

class DepsCache {
public:
    DepsCache(fs::path home, Downloader* dl, Logger* log) : home_(std::move(home)), dl_(dl), log_(log) {}
    fs::path PathOf(const Pin& pin) const { return home_ / "deps" / P(pin.id) / P(pin.file); }
    Downloader* downloader() const { return dl_; }
    // The verified archive: a cached file whose hash is accepted is reused (no download); a cached file with another hash is
    // deleted and fetched again; a download with another hash is deleted and E_HASH is thrown (nothing else is touched).
    // Without a downloader and without a good cache: E_NOT_FOUND. A cancelled download: E_CANCELLED.
    fs::path Ensure(const Pin& pin);

private:
    fs::path home_;
    Downloader* dl_;
    Logger* log_;
};

// ---- is the game folder what a mod needs
struct RequirementResult {
    std::string id;
    bool optional = false;
    bool ok = true;
    std::vector<std::string> problems;
    std::map<std::string, std::string> sha256;     // the game-relative file -> its SHA-256, for every file that was there and hashed
};
// Checks every requirement's files (presence, and the hash when the manifest lists some) in `game`.
std::vector<RequirementResult> CheckRequirements(const Manifest& m, const fs::path& game);

}  // namespace vrml
