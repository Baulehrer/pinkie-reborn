// Original brain boss poses and platform positions.
struct Boss4Patch {uint32_t resource;int w,h;OriginalBytes ids;};
constexpr Boss4Patch patches[]={
    {0x92280,14,12,{0x92282,168}},
    {0x9232a,14,12,{0x9232c,168}},
    {0x923d4,14,12,{0x923d6,168}},
};
constexpr int platform_positions[8][2]={{192,864},{256,784},{336,720},{464,736},{592,736},{720,720},{800,784},{864,864}};
