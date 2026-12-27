// Reuse the existing host-side Peppy mocks; no console services or network.
#define main peppyPreviewMain
#include "preview-ui.cpp"
#undef main
#include <cassert>

int main(int argc, char** argv) {
    resetController();
    int selected = 2;
    bool details = false;
    auto key = [&](uint32_t b) { return handleCatalogController(b,selected,details); };
    assert(key(CATALOG_L2 | CATALOG_CROSS) && fiveOpen && !details && !fiveZoom);
    assert(key(CATALOG_UP) && fiveIndex == fiveCount - 1);
    assert(key(CATALOG_DOWN) && fiveIndex == 0);
    uint32_t* frame = new uint32_t[W*H];
    for (int i=0; i<fiveCount; ++i) {
        assert(i==fiveIndex);
        assert(strlen(peppyFive[i].bits)==(size_t)(peppyFive[i].width*peppyFive[i].width));
        for (int zoom=0;zoom<2;++zoom) {
            if (zoom) assert(key(CATALOG_CROSS) && fiveZoom);
            drawStore(frame,selected,2);
            if (argc==2) {
                char out[64];
                snprintf(out,sizeof(out),"ps5-%d-%d",i,zoom);
                assert(saveState(argv[1],out,frame));
            }
        }
        assert(key(CATALOG_RIGHT) && fiveIndex==i);
        assert(key(CATALOG_CIRCLE) && !fiveZoom && fiveOpen);
        assert(key(CATALOG_RIGHT));
    }
    assert(key(CATALOG_CIRCLE | CATALOG_CROSS) && !fiveOpen);
    assert(selected==2 && !details && !downloadCalls && !installCalls);
    assert(key(CATALOG_R3) && catalogSearch.open);
    key(CATALOG_L2);
    assert(!fiveOpen && catalogSearch.open);
    key(CATALOG_CIRCLE);
    delete[] frame;
    puts("Catálogo PS5 no PS4: OK");
}
