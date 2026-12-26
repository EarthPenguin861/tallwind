#include "assets.h"
template <class T> static void put(FILE* f, const std::vector<T>& v) { uint32_t n = uint32_t(v.size()); fwrite(&n, 4, 1, f); fwrite(v.data(), sizeof(T), n, f); }
template <class T> static bool get(FILE* f, std::vector<T>& v) { uint32_t n = 0; if (fread(&n, 4, 1, f) != 1 || n > 40000000u / sizeof(T)) return false; v.resize(n); return fread(v.data(), sizeof(T), n, f) == n; }
static const uint32_t MARK = 0x344D4742 + sizeof(BodyVtx) * 7 + BODY_COUNT * 31; // changes with the layout, so an old file is refused
void Assets::write(const std::string& path) const { FILE* f = fopen(path.c_str(), "wb"); if (!f) return; fwrite(&MARK, 4, 1, f); for (auto& k : model) for (const Model& m : k) { put(f, m.v); put(f, m.idx); } put(f, grain); put(f, surf); put(f, nrm); fclose(f); }
bool Assets::read(const std::string& path) {
    FILE* f = fopen(path.c_str(), "rb"); if (!f) return false; uint32_t m = 0; bool ok = fread(&m, 4, 1, f) == 1 && m == MARK;
    for (auto& k : model) for (Model& q : k) ok = ok && get(f, q.v) && get(f, q.idx); ok = ok && get(f, grain) && get(f, surf) && get(f, nrm); fclose(f); return ok;
}
