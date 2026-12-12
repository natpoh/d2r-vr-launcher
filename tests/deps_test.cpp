// D2RLoader's pin and the checks around it: hash acceptance, the cache, requirement checks. No network: a stand-in downloader.
#include <cctype>
#include <fstream>
#include <regex>

#include "deps.h"
#include "mods.h"
#include "sandbox.h"
#include "sha256.h"
#include "test.h"

using namespace vrml;

namespace {

class FakeDownloader : public Downloader {
public:
    std::string content = "the archive";
    bool fail = false;
    int calls = 0;
    std::string last_url;
    bool Fetch(const std::string& url, const fs::path& dest, std::string* error) override {
        ++calls;
        last_url = url;
        if (fail) { *error = "no network (pretend)"; return false; }
        tt::Write(dest, content);
        return true;
    }
};

Pin TestPin() {
    Pin p;
    p.id = "thing";
    p.version = "1.0";
    p.url = "https://example.invalid/thing.zip";
    p.file = "thing.zip";
    p.sha256 = {Sha256Hex("the archive"), Sha256Hex("the repacked archive")};   // current + historical, as D2RLoader 1.3.1-beta's pin had
    return p;
}

const char* k141[] = {"d8d59687b0a10a477764362e76f14f417bbce6d837bdbbcf51d5488c2fb98330", "2d6a9b406ebc3d10f8e7e07e248406274c2fce5a04a0118a0e97f4ed14fd3ec9",
                      "899d6cec1791a97d94997203b4c20afb7b94194a9dc0f2c4540914710668e882"};
const char* k140[] = {"ebca4731f2a9e0115b50efe397b0c4028c40d1f0da9f4d75905c0350ce2d12a5", "ee2ad5b74b4c2bd2bb76b7dbcf3a6c24e7bb5bad005987995655ccd8e4517d2a",
                      "7051907880932fb9dd88a40ee094ed05902bb378fc472cfb785f6da59584b121"};
const char* k131[] = {"93021dad48533bcfca8a95c69a0cc00cdb9008a3ce6ceba1d04c7aca71985a10", "2a868d013d2e0830bd2d9e04b918b19e46a73cf726c833e70d089b948fdeb5a2",
                      "1f02aa4e3179cb8a8417125160aa3ef18003ea81ee1a4f54e0a76fd3f22d933b"};
const char* kLoaderFiles[] = {"D2RLoader.exe", "D2RCore.dll", "d2rloader.mpq"};

std::map<std::string, std::string> Hashes(const char* const* h) {
    std::map<std::string, std::string> m;
    for (int i = 0; i < 3; ++i) m[kLoaderFiles[i]] = h[i];
    return m;
}

std::string Slurp(const fs::path& p) {
    std::string s;
    ReadFile(p, &s);
    return s;
}

}  // namespace

TEST(the_reviewed_d2rloader_archive) {
    const Pin& pin = D2RLoaderPin();
    CHECK_EQ(pin.version, std::string("1.4.1-beta"));
    CHECK_EQ(pin.sha256.size(), size_t(1));
    CHECK(HashAccepted(pin.sha256, "7c7bae39ca2be7a24afe8e968bbf6166c0e6c9152c9d68d8718988d9e4a3b03b"));
    CHECK(HashAccepted(pin.sha256, "7C7BAE39CA2BE7A24AFE8E968BBF6166C0E6C9152C9D68D8718988D9E4A3B03B"));     // case does not matter
    CHECK(!HashAccepted(pin.sha256, "7c7bae39ca2be7a24afe8e968bbf6166c0e6c9152c9d68d8718988d9e4a3b03c"));    // one digit off
    CHECK(!HashAccepted(pin.sha256, "a4f45cbf28b597874e802019162bb19b1a6d40336761a4c3bf6b0ce9d64c0c95"));    // 1.4.0-beta's ZIP is not this pin's
    CHECK(!HashAccepted(pin.sha256, "f7bf0287398890b09bcc68b576327e727304bd88f7be80160f9676e8bd6871e2"));    // 1.3.1-beta's ZIPs are not this pin's
    CHECK(!HashAccepted(pin.sha256, "9286c6b5bff7f1043658411dbea305faa9698b6a455e6441668fc6d02c22aad7"));
    CHECK(!HashAccepted(pin.sha256, ""));
    CHECK(!HashAccepted(pin.sha256, "7c7b"));
    CHECK(!HashAccepted(pin.sha256, std::string(64, '0')));
    // the GitHub release itself (d2rloader.net's names follow whatever release is current), and the servers its redirect goes through
    CHECK_EQ(pin.url, std::string("https://github.com/D2RLoader/D2RLoader/releases/download/v1.4.1-beta/D2RLoader-1.4.1-beta.zip"));
    CHECK_EQ(pin.file, std::string("D2RLoader-1.4.1-beta.zip"));
    CHECK(pin.hosts == std::vector<std::string>({"github.com", "*.githubusercontent.com"}));
    for (const std::string& h : pin.sha256) CHECK(IsSha256Hex(h));
}

TEST(the_reviewed_releases_are_1_4_1_1_4_0_and_1_3_1) {
    const std::vector<LoaderRelease>& r = ReviewedLoaders();
    REQUIRE(r.size() == 3);
    CHECK_EQ(r[0].version, D2RLoaderPin().version);                  // the pin's own first
    CHECK_EQ(r[1].version, std::string("1.4.0-beta"));
    CHECK_EQ(r[2].version, std::string("1.3.1-beta"));
    CHECK(r[0].sha256 == Hashes(k141));
    CHECK(r[1].sha256 == Hashes(k140));
    CHECK(r[2].sha256 == Hashes(k131));
    CHECK_EQ(ReviewedLoaderVersions(), std::string("1.4.1-beta or 1.4.0-beta or 1.3.1-beta"));
}

TEST(a_release_is_named_only_by_all_of_its_files) {
    const LoaderRelease* r = ReviewedLoaderOf(Hashes(k141));
    REQUIRE(r != nullptr);
    CHECK_EQ(r->version, std::string("1.4.1-beta"));
    r = ReviewedLoaderOf(Hashes(k140));
    REQUIRE(r != nullptr);
    CHECK_EQ(r->version, std::string("1.4.0-beta"));
    r = ReviewedLoaderOf(Hashes(k131));
    REQUIRE(r != nullptr);
    CHECK_EQ(r->version, std::string("1.3.1-beta"));
    std::map<std::string, std::string> upper = Hashes(k131);
    for (auto& kv : upper)
        for (char& c : kv.second) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    CHECK(ReviewedLoaderOf(upper) == &ReviewedLoaders()[2]);          // case does not matter
    std::map<std::string, std::string> mixed = Hashes(k140);
    mixed["D2RCore.dll"] = k131[1];
    CHECK(ReviewedLoaderOf(mixed) == nullptr);                       // two releases mixed: neither
    std::map<std::string, std::string> missing = Hashes(k140);
    missing.erase("d2rloader.mpq");
    CHECK(ReviewedLoaderOf(missing) == nullptr);
    CHECK(ReviewedLoaderOf({}) == nullptr);
}

TEST(the_built_in_manifests_accept_exactly_the_reviewed_releases) {
    // CheckLoader and the installer read requires[d2rloader] of the built-in profiles: each file, one hash per reviewed release, newest first
    REQUIRE(BuiltinMods().size() == 2);
    for (const Manifest& m : BuiltinMods()) {
        const Requirement* loader = nullptr;
        for (const Requirement& r : m.requires_)
            if (r.id == "d2rloader") loader = &r;
        REQUIRE(loader != nullptr);
        CHECK_EQ(loader->version, D2RLoaderPin().version);
        REQUIRE(loader->files.size() == 3);
        for (size_t i = 0; i < 3; ++i) {
            CHECK_EQ(GameRel(loader->files[i].path), std::string(kLoaderFiles[i]));
            REQUIRE(loader->files[i].sha256_any_of.size() == ReviewedLoaders().size());
            for (size_t k = 0; k < ReviewedLoaders().size(); ++k)
                CHECK_EQ(loader->files[i].sha256_any_of[k], ReviewedLoaders()[k].sha256.at(kLoaderFiles[i]));
        }
    }
}

TEST(the_pin_is_the_one_the_installers_carry) {
    // read the real sources when they are next to this folder (the launcher lives in the mod's repository for now)
    const fs::path repo = fs::path(VRML_SOURCE_DIR).parent_path();
    const Pin& pin = D2RLoaderPin();
    int checked = 0;
    for (const char* rel : {"installer/D2R_VR_Setup.iss", "tools/settings/settings.cpp"}) {
        std::string text;
        if (!ReadFile(repo / rel, &text)) continue;
        ++checked;
        for (const std::string& h : pin.sha256) CHECK(text.find(h) != std::string::npos);
        std::smatch m;
        // no other 64-digit hash on the D2RLoader pin lines
        std::regex line(R"((D2RLoaderSha256\w*|kD2RLoaderSha256\w*)[^\n]*?([0-9a-f]{64}))");
        for (auto it = std::sregex_iterator(text.begin(), text.end(), line); it != std::sregex_iterator(); ++it)
            CHECK(HashAccepted(pin.sha256, (*it)[2].str()));
    }
    if (!checked) std::cerr << "    (the installer sources are not next to the launcher: skipped)\n";
}

TEST(a_good_download_is_kept_and_reused_by_every_mod) {
    tt::Sandbox sb;
    FakeDownloader dl;
    DepsCache cache(sb.home, &dl, &sb.log);
    const Pin pin = TestPin();
    fs::path f = cache.Ensure(pin);
    CHECK(IsFile(f));
    CHECK_EQ(dl.calls, 1);
    CHECK_EQ(dl.last_url, pin.url);
    DepsCache again(sb.home, &dl, &sb.log);       // another mod, another run
    CHECK_EQ(again.Ensure(pin).string(), f.string());
    CHECK_EQ(dl.calls, 1);                          // no second download
}

TEST(a_download_with_another_hash_is_deleted_and_stops_everything) {
    tt::Sandbox sb;
    FakeDownloader dl;
    dl.content = "something else";                  // what a changed or tampered file looks like
    DepsCache cache(sb.home, &dl, &sb.log);
    const Pin pin = TestPin();
    CHECK_ERROR("E_HASH", cache.Ensure(pin));
    CHECK(!Exists(cache.PathOf(pin)));
    fs::path part = cache.PathOf(pin);
    part += ".part";
    CHECK(!Exists(part));
}

TEST(a_cached_file_with_another_hash_is_refetched) {
    tt::Sandbox sb;
    FakeDownloader dl;
    DepsCache cache(sb.home, &dl, &sb.log);
    const Pin pin = TestPin();
    tt::Write(cache.PathOf(pin), "damaged on disk");
    fs::path f = cache.Ensure(pin);
    CHECK_EQ(dl.calls, 1);
    CHECK_EQ(Slurp(f), std::string("the archive"));
}

TEST(the_historical_archive_is_accepted_too) {
    tt::Sandbox sb;
    FakeDownloader dl;
    dl.content = "the repacked archive";
    DepsCache cache(sb.home, &dl, &sb.log);
    CHECK(IsFile(cache.Ensure(TestPin())));
}

TEST(no_network_and_no_cache) {
    tt::Sandbox sb;
    FakeDownloader dl;
    dl.fail = true;
    DepsCache cache(sb.home, &dl, &sb.log);
    CHECK_ERROR("E_IO", cache.Ensure(TestPin()));
    DepsCache offline(sb.home, nullptr, &sb.log);
    CHECK_ERROR("E_NOT_FOUND", offline.Ensure(TestPin()));
    // with a good cache the missing network does not matter
    tt::Write(offline.PathOf(TestPin()), "the archive");
    CHECK(IsFile(offline.Ensure(TestPin())));
}

TEST(requirements_are_checked_against_what_the_selected_mod_needs) {
    tt::Sandbox sb;
    tt::ModSpec s = tt::AlphaSpec();
    const std::string good = Sha256Hex("fake D2RLoader");
    Json req = Json::Array();
    Json r = Json::Object();
    r.set("id", Json::String("d2rloader"));
    Json files = Json::Array();
    Json f1 = Json::Object();
    f1.set("path", Json::String("{game}/D2RLoader.exe"));
    Json h = Json::Array();
    h.push(Json::String(good));
    f1.set("sha256_any_of", h);
    files.push(f1);
    Json f2 = Json::Object();
    f2.set("path", Json::String("{game}/D2RCore.dll"));      // not in the fake game
    files.push(f2);
    r.set("files", files);
    req.push(r);
    Json opt = Json::Object();
    opt.set("id", Json::String("bodywalk"));
    opt.set("optional", Json::Bool(true));
    Json bf = Json::Array();
    Json bf1 = Json::Object();
    bf1.set("path", Json::String("{game}/BodyWalkVR/BodyWalkVR.exe"));
    bf.push(bf1);
    opt.set("files", bf);
    req.push(opt);
    s.extra.set("requires", req);
    tt::Install(sb, s);
    Manifest m = Registry(sb.home, &sb.log).Load("alpha");

    auto res = CheckRequirements(m, sb.game);
    REQUIRE(res.size() == 2);
    CHECK(!res[0].ok);                                         // D2RCore.dll is missing
    CHECK(res[0].problems.size() == 1);
    CHECK(!res[1].ok);
    CHECK(res[1].optional);

    tt::Write(sb.game / "D2RCore.dll", "core");
    const RequirementResult good_res = CheckRequirements(m, sb.game)[0];
    CHECK(good_res.ok);
    CHECK_EQ(good_res.sha256.at("D2RLoader.exe"), good);      // the hash of each file with a list, by its game-relative name
    CHECK(good_res.sha256.count("D2RCore.dll") == 0);         // no list: only its presence is checked
    tt::Write(sb.game / "D2RLoader.exe", "a different D2RLoader");
    res = CheckRequirements(m, sb.game);
    CHECK(!res[0].ok);
    CHECK(res[0].problems[0].find("is not the file") != std::string::npos);
}

TEST_MAIN()
