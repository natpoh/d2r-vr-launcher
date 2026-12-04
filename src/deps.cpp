#include "deps.h"

#include "sha256.h"

namespace vrml {

const Pin& D2RLoaderPin() {
    static const Pin pin = {
        "d2rloader",
        "1.4.0-beta",
        // installer/D2R_VR_Setup.iss (D2RLoaderZipUrl); d2r-pcvr's LOADER_URL is d2rloader.net's name for the same file
        "https://github.com/D2RLoader/D2RLoader/releases/download/v1.4.0-beta/D2RLoader-1.4.0-beta.zip",
        "D2RLoader-1.4.0-beta.zip",
        // installer/D2R_VR_Setup.iss (D2RLoaderSha256), d2r-pcvr steamvr/install.py (LOADER_HASHES): 47,570,000 bytes, GitHub's own digest
        {"a4f45cbf28b597874e802019162bb19b1a6d40336761a4c3bf6b0ce9d64c0c95"},
        {"github.com", "*.githubusercontent.com"},
    };
    return pin;
}

const std::vector<LoaderRelease>& ReviewedLoaders() {
    static const std::vector<LoaderRelease> releases = {
        // installer/launcher/vrmod-manifest.template.json (requires[d2rloader]), d2r-pcvr's steamvr/evidence/2026-12-03-loader-1.4.0.json (payloads)
        {"1.4.0-beta",
         {{"D2RLoader.exe", "ebca4731f2a9e0115b50efe397b0c4028c40d1f0da9f4d75905c0350ce2d12a5"},
          {"D2RCore.dll", "ee2ad5b74b4c2bd2bb76b7dbcf3a6c24e7bb5bad005987995655ccd8e4517d2a"},
          {"d2rloader.mpq", "7051907880932fb9dd88a40ee094ed05902bb378fc472cfb785f6da59584b121"}}},
        // both of its ZIPs (the author repacked it on 2026-10-13: the same files): d2r-pcvr's steamvr/evidence/2026-10-13-loader-archive-repack.json
        {"1.3.1-beta",
         {{"D2RLoader.exe", "93021dad48533bcfca8a95c69a0cc00cdb9008a3ce6ceba1d04c7aca71985a10"},
          {"D2RCore.dll", "2a868d013d2e0830bd2d9e04b918b19e46a73cf726c833e70d089b948fdeb5a2"},
          {"d2rloader.mpq", "1f02aa4e3179cb8a8417125160aa3ef18003ea81ee1a4f54e0a76fd3f22d933b"}}},
    };
    return releases;
}

const LoaderRelease* ReviewedLoaderOf(const std::map<std::string, std::string>& sha256) {
    for (const LoaderRelease& r : ReviewedLoaders()) {
        bool all = true;
        for (const auto& f : r.sha256) {
            const auto it = sha256.find(f.first);
            if (it == sha256.end() || !IEquals(it->second, f.second)) {
                all = false;
                break;
            }
        }
        if (all) return &r;
    }
    return nullptr;
}

std::string ReviewedLoaderVersions() {
    std::string s;
    for (const LoaderRelease& r : ReviewedLoaders()) s += (s.empty() ? "" : " or ") + r.version;
    return s;
}

bool HashAccepted(const std::vector<std::string>& accepted, const std::string& hex) {
    if (!IsSha256Hex(hex)) return false;
    for (const std::string& a : accepted)
        if (IEquals(a, hex)) return true;
    return false;
}

fs::path DepsCache::Ensure(const Pin& pin) {
    const fs::path file = PathOf(pin);
    std::string h;
    if (IsFile(file)) {
        if (Sha256File(file, &h) && HashAccepted(pin.sha256, h)) {
            if (log_) log_->Line("deps: " + pin.file + " reused from the cache (hash ok)");
            return file;
        }
        if (log_) log_->Line("deps: the cached " + pin.file + " has another hash; deleted");
        RemoveQuiet(file);
    }
    if (!dl_) Throw("E_NOT_FOUND", pin.file + " is not in the cache and no downloader is available");
    EnsureDir(file.parent_path());
    fs::path tmp = file;
    tmp += ".part";
    RemoveQuiet(tmp);
    std::string err;
    if (!dl_->Fetch(pin.url, tmp, &err)) {
        RemoveQuiet(tmp);
        if (dl_->WasCancelled()) Throw("E_CANCELLED", "the download of " + pin.file + " was cancelled");
        Throw("E_IO", "could not download " + pin.url + ": " + err);
    }
    if (!Sha256File(tmp, &h) || !HashAccepted(pin.sha256, h)) {
        RemoveQuiet(tmp);
        Throw("E_HASH", "the file downloaded from " + pin.url + " is not the " + pin.id + " " + pin.version + " archive that was reviewed (SHA-256 " +
                            (h.empty() ? std::string("unreadable") : h) + "); nothing was installed");
    }
    std::error_code ec;
    fs::rename(tmp, file, ec);
    if (ec) Throw("E_IO", "cannot place " + U(file) + ": " + ec.message());
    if (log_) log_->Line("deps: " + pin.file + " downloaded and verified");
    return file;
}

std::vector<RequirementResult> CheckRequirements(const Manifest& m, const fs::path& game) {
    std::vector<RequirementResult> out;
    for (const Requirement& r : m.requires_) {
        RequirementResult res;
        res.id = r.id;
        res.optional = r.optional;
        for (const RequiredFile& f : r.files) {
            const std::string rel = GameRel(f.path);
            const fs::path file = game / P(rel);
            if (!IsFile(file)) {
                res.ok = false;
                res.problems.push_back(f.path + " is missing");
                continue;
            }
            if (f.sha256_any_of.empty()) continue;
            std::string h;
            Sha256File(file, &h);
            if (!h.empty()) res.sha256[rel] = h;
            if (!HashAccepted(f.sha256_any_of, h)) {
                res.ok = false;
                res.problems.push_back(f.path + " is not the file " + m.name + " needs (SHA-256 " + h + ")");
            }
        }
        out.push_back(res);
    }
    return out;
}

}  // namespace vrml
