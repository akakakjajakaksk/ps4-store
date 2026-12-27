"""Connect Peppy's RGBA output to the pinned template's tiled display buffers."""
from pathlib import Path
import sys
p=Path(sys.argv[1])/'src/demo_renderer.cpp'
text=p.read_text().replace('#include "demo_renderer.hpp"', '''#include "demo_renderer.hpp"
extern bool peppy_tick() noexcept;
extern const std::uint32_t *peppy_pixels() noexcept;''')
start=text.index('    draw(first);')
text=text[:start]+'''    auto present = [](std::uint32_t *out) {
        auto *pixels = peppy_pixels();
        for(unsigned y=0; y<frame_height; ++y) {
            for(unsigned x=0; x<frame_width; ++x) {
                auto c=pixels[y*frame_width+x];
                auto rgba = 0xff000000u | (c&0x00ff00u) | ((c>>16)&255u) | ((c&255u)<<16);
                put_pixel_unchecked(out,x,y,static_cast<Color>(rgba));
            }
        }
        flush_range(out,frame_bytes);
    };
    (void)first; (void)second;
    present(static_cast<std::uint32_t *>(mapped));

'''+text[text.index('    std::array<VideoBuffer, 2> buffers'):]
start=text.index('    notify(ready_message);')
text=text[:start]+'''    (void)ready_message;
    unsigned active=0;
    std::int64_t number=1;
    for (;;) {
        if (peppy_tick()) {
            const unsigned next=1-active;
            auto *dst=next ? reinterpret_cast<std::uint32_t *>(second_frame)
                           : static_cast<std::uint32_t *>(mapped);
            present(dst);
            if(sceVideoOutSubmitFlip(video,next,1,++number)>=0) active=next;
            (void)sceVideoOutWaitVblank(video);
        }
        (void)sceVideoOutWaitVblank(video);
    }
}
} // namespace ps5::demo
'''
p.write_text(text.replace('Hello World:', 'Peppy Store:'))
