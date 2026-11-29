// Original movement/projectile descriptors, 0x6a664..0x6ab8f.
constexpr OriginalBytes scripts{0x6a664,1324};
struct Boss3Patch {uint32_t resource;int w,h;OriginalBytes ids;};
constexpr Boss3Patch patches[]={
    {0x921ca,3,4,{0x921cc,12}},
    {0x921d8,3,4,{0x921da,12}},
    {0x921e6,3,4,{0x921e8,12}},
    {0x921f4,3,4,{0x921f6,12}},
    {0x92202,3,4,{0x92204,12}},
    {0x92210,3,4,{0x92212,12}},
    {0x9221e,3,4,{0x92220,12}},
    {0x9222c,3,4,{0x9222e,12}},
    {0x9223a,3,4,{0x9223c,12}},
    {0x92248,5,5,{0x9224a,25}},
    {0x92264,5,5,{0x92266,25}},
};
