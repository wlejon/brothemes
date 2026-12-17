// bro.themes.load / save under the host's access gate (embed/embed_access.h;
// src/api/api.h, "Access"): load asks Read and save Write about the path, a
// refusal is an Error carrying the gate's sentence, code EACCES and the absolute
// path, nothing is read or written, and with the gate removed everything
// behaves as before. Run from test_themes_api.cpp's main.

#include "embed/embed.h"
#include "embed/embed_access.h"
#include "eval/eval.h"

#include <atomic>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

namespace {

namespace fs = std::filesystem;
namespace ev = bronze::embed;

#define GCHECK(cond, msg)                                                      \
    do {                                                                       \
        if (!(cond)) {                                                         \
            std::cerr << "CHECK failed: " #cond " (" << __FILE__ << ":"        \
                      << __LINE__ << "): " << (msg) << std::endl;              \
            std::exit(1);                                                      \
        }                                                                      \
    } while (0)

std::string utf8(const fs::path& p) {
    const std::u8string u = p.u8string();
    return std::string(u.begin(), u.end());
}

// The path as the gate is handed it.
std::string gatePath(const fs::path& p) {
    return utf8(fs::absolute(p).lexically_normal());
}

std::string jsStr(const fs::path& p) {
    std::string out = "'";
    for (char c : utf8(p)) {
        if (c == '\\' || c == '\'') out += '\\';
        out += c;
    }
    return out + "'";
}

std::string evalString(const std::string& src) {
    auto r = bronze::eval::evalScript(src);
    if (r.thrown) return "<thrown>";
    return ev::isString(r.value) ? ev::toUtf8(r.value) : "<not a string>";
}

// Runs `stmt`; "ok" or the refusal as one comparable string.
std::string syncJs(const std::string& stmt) {
    return evalString("(function() { try { " + stmt + "; return 'ok'; } catch (e) {\n"
                      "  return 'denied|' + e.message + '|' + e.code + '|' + e.path; } })()");
}

std::string refusal(const fs::path& p) {
    const std::string path = gatePath(p);
    return "denied|no files access: " + path + "|EACCES|" + path;
}

const char* kTheme =
    "{name: 'Gate', ui: {background: '#101010', foreground: '#f0f0f0'}, ansi: new Array(16).fill('#808080')}";

} // namespace

void testAccessGate() {
    // Rooted at the canonical temp directory: the gate is asked link-resolved
    // paths (macOS's temp is under /var, a link to /private/var).
    const fs::path root = fs::weakly_canonical(fs::temp_directory_path()) / "brothemes_gate";
    const fs::path ok = root / "ok";
    const fs::path hidden = root / "hidden";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(ok);
    fs::create_directories(hidden);

    // Fixtures, saved before any gate is installed.
    std::string r = syncJs(std::string("bro.themes.save(") + kTheme + ", " + jsStr(ok / "t.json") +
                           ", {format: 'windows-terminal'}); bro.themes.save(" + kTheme + ", " +
                           jsStr(hidden / "t.json") + ", {format: 'windows-terminal'})");
    GCHECK(r == "ok", r);

    const std::string hiddenPrefix = gatePath(hidden);
    std::atomic<int> calls{0};
    ev::setAccessGate([&](const ev::AccessRequest& q) -> std::string {
        if (q.kind != ev::AccessKind::Read && q.kind != ev::AccessKind::Write) return "";
        ++calls;
        const std::string path(q.subject);
        return path.compare(0, hiddenPrefix.size(), hiddenPrefix) == 0 ? "no files access: " + path : "";
    });

    r = syncJs("bro.themes.load(" + jsStr(hidden / "t.json") + ", {format: 'windows-terminal'})");
    GCHECK(r == refusal(hidden / "t.json"), r);
    r = syncJs("if (bro.themes.load(" + jsStr(ok / "t.json") + ", {format: 'windows-terminal'}).name !== 'Gate') "
               "throw new Error('load')");
    GCHECK(r == "ok", r);
    r = syncJs(std::string("bro.themes.save(") + kTheme + ", " + jsStr(hidden / "out.json") + ")");
    GCHECK(r == refusal(hidden / "out.json"), r);
    GCHECK(!fs::exists(hidden / "out.json"), "a refused save wrote");
    r = syncJs(std::string("if (!bro.themes.save(") + kTheme + ", " + jsStr(ok / "out.json") +
               ", {format: 'windows-terminal'})) throw new Error('save')");
    GCHECK(r == "ok", r);
    GCHECK(fs::exists(ok / "out.json"), "an allowed save did not write");

    // `..` after a link is the link target's parent: ok/lnk -> hidden/inner, so
    // ok/lnk/../t.json is hidden/t.json.
    fs::create_directories(hidden / "inner");
    std::error_code lec;
    fs::create_directory_symlink(hidden / "inner", ok / "lnk", lec);
    if (!lec) {
        r = syncJs("bro.themes.load(" + jsStr(ok / "lnk" / ".." / "t.json") + ", {format: 'windows-terminal'})");
        GCHECK(r == refusal(hidden / "t.json"), r);
        fs::remove(ok / "lnk", lec);
    }

    // With the gate removed, nothing asks and everything works as before.
    ev::setAccessGate(nullptr);
    const int before = calls.load();
    r = syncJs("bro.themes.load(" + jsStr(hidden / "t.json") + ", {format: 'windows-terminal'})");
    GCHECK(r == "ok", r);
    r = syncJs(std::string("bro.themes.save(") + kTheme + ", " + jsStr(hidden / "out.json") +
               ", {format: 'windows-terminal'})");
    GCHECK(r == "ok", r);
    GCHECK(fs::exists(hidden / "out.json"), "an ungated save did not write");
    GCHECK(calls.load() == before, "a removed gate was still asked");

    fs::remove_all(root, ec);
    std::cout << "  access gate passed" << std::endl;
}
