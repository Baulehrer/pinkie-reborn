// Imported world-2 boss map patches and hit animation.
struct Boss2Patch {uint32_t resource;int w,h;OriginalBytes ids;};
constexpr Boss2Patch patches[]={
    {0x91f60,11,8,{0x91f62,88}},
    {0x91fba,11,8,{0x91fbc,88}},
    {0x92014,11,8,{0x92016,88}},
    {0x9206e,11,8,{0x92070,88}},
    {0x920c8,11,7,{0x920ca,77}},
    {0x92118,11,3,{0x9211a,33}},
    {0x9213c,3,3,{0x9213e,9}},
    {0x92148,4,3,{0x9214a,12}},
    {0x92156,3,3,{0x92158,9}},
    {0x92162,4,3,{0x92164,12}},
    {0x92170,11,8,{0x92172,88}},
};
constexpr OriginalBytes hit_animation{0x69452,42};
constexpr int platform_positions[17][2]={{256,304},{160,384},{256,464},{160,544},{256,624},{160,704},{256,784},{160,864},{800,304},{896,384},{800,464},{896,544},{800,624},{896,704},{800,784},{896,864},{13388,-2815}};
