#include "api.h"
#include "native_themes.h"
#include "object_builder.h"
#include "embed/embed_access.h"

#include <filesystem>

namespace bro::themes::api {

namespace ev = bronze::embed;
using Value = bronze::Value;

namespace {

std::function<std::string(const std::string&)>& pathResolverSlot() {
    static std::function<std::string(const std::string&)> resolver;
    return resolver;
}

} // namespace

std::string resolvePath(const std::string& path) {
    auto& r = pathResolverSlot();
    return r ? r(path) : path;
}

void setPathResolver(std::function<std::string(const std::string&)> resolver) {
    pathResolverSlot() = std::move(resolver);
}

std::string gatedPath(const std::string& path, bool write) {
    std::string resolved = resolvePath(path);
    if (!ev::accessGateActive()) return resolved;
    namespace fs = std::filesystem;
    fs::path p(std::u8string(resolved.begin(), resolved.end()));
    std::error_code ec;
    fs::path cur = fs::absolute(p, ec);
    if (ec) cur = p;
    cur = cur.lexically_normal();

    constexpr int kMaxSymlinkHops = 40;
    int hops = 0;
    bool changed = true;
    while (changed && hops < kMaxSymlinkHops) {
        changed = false;
        fs::path acc = cur.root_path();
        fs::path rel = cur.relative_path();
        for (auto it = rel.begin(); it != rel.end(); ++it) {
            acc /= *it;
            ec.clear();
            fs::file_status st = fs::symlink_status(acc, ec);
            if (ec) {
                for (++it; it != rel.end(); ++it) acc /= *it;
                cur = acc.lexically_normal();
                break;
            }
            if (fs::is_symlink(st)) {
                ec.clear();
                fs::path target = fs::read_symlink(acc, ec);
                if (ec) {
                    for (++it; it != rel.end(); ++it) acc /= *it;
                    cur = acc.lexically_normal();
                    break;
                }
                fs::path next = target.is_absolute() ? target : (acc.parent_path() / target);
                for (++it; it != rel.end(); ++it) next /= *it;
                ec.clear();
                fs::path absNext = fs::absolute(next, ec);
                cur = (ec ? next : absNext).lexically_normal();
                ++hops;
                changed = true;
                break;
            }
        }
        if (!changed) {
            cur = acc.lexically_normal();
        }
    }

    const std::u8string u8 = cur.u8string();
    const std::string subject(u8.begin(), u8.end());
    if (changed && hops >= kMaxSymlinkHops) {
        ev::throwAccessError("Too many levels of symbolic links", "ELOOP", subject);
    }
    if (std::string refused = ev::checkAccess(write ? ev::AccessKind::Write : ev::AccessKind::Read, subject);
        !refused.empty()) {
        ev::throwAccessError(refused, "EACCES", subject);
    }
    return subject;
}

void installThemes() {
    ev::Persistent globalThisVal;
    auto gt = ev::globalValue("globalThis");
    if (gt.found && ev::isObject(gt.value)) {
        globalThisVal.set(gt.value);
    }

    ev::Persistent broP;
    auto bro = ev::globalValue("bro");
    if (bro.found && ev::isObject(bro.value)) broP.set(bro.value);
    if (!ev::isObject(broP.get()) && ev::isObject(globalThisVal.get())) {
        Value candidate = ev::getProperty(globalThisVal.get(), "bro");
        if (ev::isObject(candidate)) broP.set(candidate);
    }
    if (!ev::isObject(broP.get())) {
        broP.set(ev::createObject());
        ev::registerGlobal("bro", broP.get());
        if (ev::isObject(globalThisVal.get())) {
            globalThisVal.set(ev::setProperty(globalThisVal.get(), "bro", broP.get()));
        }
    }

    ObjectBuilder themes;
    installThemesOnto(themes);

    ev::Persistent themesP(themes.build());
    broP.set(ev::setProperty(broP.get(), "themes", themesP.get()));
    if (ev::isObject(globalThisVal.get())) {
        globalThisVal.set(ev::setProperty(globalThisVal.get(), "bro", broP.get()));
    }
}

} // namespace bro::themes::api
