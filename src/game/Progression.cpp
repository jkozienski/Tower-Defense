#include "game/Progression.h"
#include <charconv>
#include <fstream>
#include <limits>
#include <string>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace meta {
namespace fs = std::filesystem;
namespace {
constexpr unsigned version = 1;

template<class T>
bool readNumber(std::istream& in, T& result) {
    std::string text;
    if (!(in >> text) || text.front()=='-') return false;
    const auto end = text.data()+text.size();
    const auto parsed = std::from_chars(text.data(),end,result);
    return parsed.ec==std::errc{} && parsed.ptr==end;
}

bool readBody(std::istream& in, Profile& p) {
    int highest = 0;
    if (!readNumber(in,p.balance) || !readNumber(in,p.earned) || !readNumber(in,p.spent)
        || !readNumber(in,p.games) || !readNumber(in,highest)) return false;
    for (auto& wave : p.best) if (!readNumber(in,wave)) return false;
    for (std::size_t i=0;i<powers.size();++i)
        if (!readNumber(in,p.levels.values[i]) || p.levels.values[i]>powers[i].limit) return false;
    const auto invested = p.levels.invested();
    std::string end;
    if (!(in >> end) || end!="END" || !(in >> std::ws).eof()) return false;
    if (highest!=p.highestWave() || p.spent<invested || p.earned<invested ||
        p.earned-invested!=p.balance || (!p.games && (highest || p.earned))) return false;
    // Leave room for arithmetic even on a malformed hand-edited save.
    constexpr auto limit = std::numeric_limits<Points>::max()/2;
    if (p.earned>limit || p.spent>limit || p.games>limit) return false;
    Points minimum = 0;
    for (std::size_t i=0;i<p.best.size();++i)
        minimum += totalFor(p.best[i],static_cast<Difficulty>(i));
    return p.earned>=minimum;
}

bool replace(const fs::path& tmp,const fs::path& path) {
#ifdef _WIN32
    return MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)!=0;
#else
    std::error_code error;
    fs::rename(tmp,path,error);
    return !error;
#endif
}
}

Profile::Profile(fs::path file) : path(std::move(file)) {
    if (path.empty()) return;
    std::error_code error;
    if (!fs::exists(path,error)) {
        locked = bool(error);
        return;
    }
    locked = true;
    if (!fs::is_regular_file(path,error) || error || fs::file_size(path,error)>4096 || error) return;
    std::ifstream input(path);
    if (!input) return;
    Profile candidate;
    std::string tag;
    unsigned format = 0;
    if (input >> tag && tag=="TDCP" && readNumber(input,format)) {
        if (format!=version) return; // Never replace an unknown format.
        if (readBody(input,candidate)) {
            candidate.path = path;
            *this = std::move(candidate);
            return;
        }
    }
    if (input.bad()) return;
    input.close();
    auto backup = path;
    backup += ".corrupt";
    // Preserve the original before permitting a fresh profile.
    for (int n=1;n<=99 && fs::exists(backup,error) && !error;++n) {
        backup = path;
        backup += ".corrupt."+std::to_string(n);
    }
    locked = !fs::copy_file(path,backup,fs::copy_options::none,error);
}

bool Profile::save() {
    if (locked) return false;
    if (path.empty()) return true; // Isolated simulations and tests.
    auto tmp = path;
    tmp += ".tmp";
    saveFailed = true;
    std::ofstream out(tmp,std::ios::trunc);
    if (!out) return false;
    out << "TDCP " << version << '\n' << balance << ' ' << earned << ' ' << spent
        << ' ' << games << ' ' << highestWave() << '\n';
    for (auto wave : best) out << wave << ' ';
    out << '\n';
    for (auto level : levels.values) out << level << ' ';
    out << "\nEND\n";
    out.close();
    if (!out || !replace(tmp,path)) return false;
    saveFailed = false;
    return true;
}
}
