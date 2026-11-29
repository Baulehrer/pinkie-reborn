// Original snowman animation streams and firing descriptors.
constexpr OriginalBytes animation_data{0x6beaa,568};
constexpr OriginalBytes firing_data{0x6bd52,170};
constexpr OriginalBytes bob{0x6baf0,32};
struct Boss5Patch {uint32_t resource;int w,h;OriginalBytes ids;};
constexpr Boss5Patch patches[]={
    {0x9247e,18,11,{0x92480,198}},
    {0x92546,18,11,{0x92548,198}},
    {0x9260e,18,11,{0x92610,198}},
    {0x926d6,18,11,{0x926d8,198}},
    {0x9279e,18,11,{0x927a0,198}},
    {0x92866,18,11,{0x92868,198}},
    {0x9292e,18,11,{0x92930,198}},
    {0x929f6,18,11,{0x929f8,198}},
    {0x92abe,8,8,{0x92ac0,64}},
    {0x92b00,8,8,{0x92b02,64}},
    {0x92b42,8,8,{0x92b44,64}},
    {0x92b84,8,8,{0x92b86,64}},
    {0x92bc6,6,4,{0x92bc8,24}},
    {0x92be0,6,4,{0x92be2,24}},
    {0x92bfa,6,4,{0x92bfc,24}},
    {0x92c14,6,4,{0x92c16,24}},
    {0x92c2e,6,4,{0x92c30,24}},
    {0x92c48,1,1,{0x92c4a,1}},
    {0x92c4c,1,1,{0x92c4e,1}},
    {0x92c50,1,1,{0x92c52,1}},
    {0x92c54,1,1,{0x92c56,1}},
};
constexpr int platform_positions[8][2]={{112,864},{112,784},{240,784},{368,784},{688,784},{816,784},{944,784},{944,864}};
