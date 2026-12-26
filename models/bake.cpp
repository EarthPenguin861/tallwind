// Sculpts every model and paints every surface texture once, at build time: bake OUT.bin [only these bodies]
#include "sculpt.h"
#include <thread>
#include <atomic>
int main(int argc, char** argv) {
    if (argc < 2) return 1; static Assets a; std::vector<int> only; for (int i = 2; i < argc; i++) only.push_back(atoi(argv[i])); if (!only.empty()) a.read(argv[1]); std::atomic<int> next{0}; std::vector<std::thread> t; const int n = BODY_COUNT + 3;
    auto work = [&] { for (int i; (i = next++) < n;) { if (i == n - 1) bakeGrain(a.grain); else if (i == n - 3) bakeNormals(a.nrm); else if (i == n - 2) bakeSurfaces(a.surf); else if (only.empty() || std::find(only.begin(), only.end(), i) != only.end()) sculptBody(BodyKind(i), a.model[i]); } };
    for (unsigned i = 0; i < std::max(2u, std::thread::hardware_concurrency()); i++) t.emplace_back(work); for (auto& k : t) k.join();
    for (int k = 0; k < BODY_COUNT; k++) printf("body %d: %zu / %zu / %zu triangles, %zu / %zu / %zu vertices\n", k, a.model[k][0].idx.size() / 3, a.model[k][1].idx.size() / 3, a.model[k][2].idx.size() / 3, a.model[k][0].v.size(), a.model[k][1].v.size(), a.model[k][2].v.size()); a.write(argv[1]);
}
