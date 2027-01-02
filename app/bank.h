// SPDX-License-Identifier: GPL-3.0-only
// One acoustic vocabulary, with independent colours for each part.
const Patch bank[]={
    {"lace & air",FLUTE,52,22,24,17},{"cut glass",ORGAN,72,5,12,23},
    {"trem arm",GLIDER,81,12,68,64},{"headless",BASS,52,12,7,48},
    {"amp sleep",DUST,27,64,28,12},{"sighs",CHOIR,44,28,41,20},
    {"iceblink",BELL,79,8,7,25},{"rewound",TAPE,37,22,56,30},
    {"reed bed",FLUTE,74,9,15,62},{"sunday",ORGAN,35,3,36,8},
    {"pool blue",GLIDER,54,4,36,19},{"low light",BASS,24,2,3,12},
    {"rail dust",DUST,83,94,80,74},{"veil",CHOIR,27,38,28,5},
    {"hairpins",BELL,51,3,30,51},{"peel 93",TAPE,58,44,74,54},
    {"pure white",FLUTE,21,4,9,6},{"fairground",ORGAN,86,22,64,75},
    {"six wires",GLIDER,94,21,91,92},{"the stairs",BASS,78,25,15,87},
    {"floor hum",DUST,12,28,12,63},{"faded red",CHOIR,69,14,57,51},
    {"chimes",BELL,93,15,64,67},{"walkman",TAPE,21,6,35,10},
    {"whistle",FLUTE,90,35,41,82},{"oxford",ORGAN,55,9,24,49},
    {"thin sun",GLIDER,38,9,17,26},{"fuzz DI",BASS,41,5,19,97},
    {"raincoat",DUST,52,98,59,15},{"aura",CHOIR,85,4,82,39},
    {"porcelain",BELL,31,2,18,14},{"tracking",TAPE,87,68,92,81},
    // Four related starting points per influence. No recorded instruments.
    {"rushes",ORGAN,86,4,13,38},{"twelve",JANGLE,95,12,22,44},{"chrome DI",BASS,89,13,8,57},{"red wire",SURF,68,14,21,49},
    {"salt veil",WASH,48,13,45,20},{"slow arc",CHOIR,54,24,52,21},{"estuary",HARM,27,9,38,12},{"winter sun",BELL,49,12,25,48},
    {"tracer",PULSE,83,27,25,77},{"carbon",CRUSH,62,47,19,89},{"teeth",BASS,75,31,24,94},{"carbon air",DUST,97,88,43,66},
    {"jellyfish",JANGLE,91,19,48,34},{"petal twin",HARM,72,17,28,21},{"opal",CHOIR,66,21,26,17},{"pink flex",SURF,71,13,49,16},
    {"hot alloy",CRUSH,88,11,14,63},{"wing tip",GLIDER,56,19,37,77},{"heat sink",HARM,68,12,22,63},{"oil slick",BASS,54,2,19,76},
    {"concrete",CRUSH,39,23,22,99},{"sinkhole",BASS,21,7,32,89},{"ashen",WASH,24,36,64,61},{"slow burn",GLIDER,47,18,47,94},
    {"underpass",SURF,90,14,49,29},{"beach wire",JANGLE,69,11,39,22},{"tin roof",BASS,63,5,14,41},{"night bus",PULSE,28,4,13,11},
    {"blindfold",FLUTE,77,18,44,47},{"dive arm",GLIDER,86,26,88,78},{"throat",HARM,46,16,84,66},{"red mist",DUST,46,78,94,58},
    {"iris",CHOIR,75,24,33,12},{"ice ring",HARM,87,7,29,21},{"glass sea",SURF,78,23,68,29},{"carnival",BELL,87,4,31,15},
    {"raincoat II",TAPE,35,39,61,23},{"moth",DUST,22,72,39,37},{"stain",CRUSH,48,26,56,64},{"felt twin",JANGLE,33,12,41,20},
    {"papercut",CRUSH,97,29,14,95},{"small amp",SURF,94,18,21,85},{"chainlink",PULSE,73,45,25,94},{"scuff",DUST,88,94,38,91},
    {"ash tree",WASH,52,19,27,17},{"long lens",HARM,31,4,52,13},{"meadow",FLUTE,24,48,27,18},{"last coach",TAPE,41,31,29,22},
    {"shiver",JANGLE,75,9,38,67},{"lido",SURF,48,9,67,49},{"bus stop",ORGAN,66,5,29,35},{"hollow",BASS,46,4,11,41},
    {"white tape",CRUSH,83,27,53,71},{"vertigo",GLIDER,93,15,79,66},{"camera",HARM,88,6,54,65},{"flashbulb",PULSE,66,17,54,41},
    {"soft focus",TAPE,68,35,79,28},{"motor oil",PULSE,47,14,24,63},{"kiosk",ORGAN,39,3,17,52},{"dust road",WASH,43,22,17,39},
    {"low tide",BASS,34,10,9,42},{"sandbar",HARM,45,5,29,14},{"dusk",WASH,31,26,38,17},{"undertow",SURF,38,21,45,14},
    {"sea cable",SURF,54,13,78,29},{"ferry",GLIDER,38,8,71,19},{"currents",CHOIR,45,27,52,16},{"bent light",BELL,61,9,76,41},
    {"head rush",PULSE,86,41,14,66},{"neon tube",CRUSH,86,20,43,59},{"motorway",JANGLE,76,13,36,63},{"wake",WASH,74,9,53,32},
    {"violet",WASH,41,42,38,32},{"zinc",CRUSH,56,24,67,76},{"cold room",DUST,41,74,51,42},{"slate",BASS,30,18,29,81},
    {"honeycomb",JANGLE,63,19,37,41},{"dandelion",CHOIR,59,32,54,34},{"warm film",TAPE,45,34,64,21},{"bedroom",GLIDER,45,12,53,44},
    {"foxglove",BOW,29,25,48,31},{"rainbow",SHIMMER,68,17,28,37},{"soft reed",REED,36,21,32,17},{"foam",HARM,65,21,24,17},
    {"conduit",RING,91,36,28,74},{"arc lamp",FEEDBACK,79,22,25,93},{"heavy DI",OCTAVE,65,9,13,91},{"stutter",PULSE,89,16,15,71},
    {"winter bow",BOW,57,38,47,19},{"paper halo",SHIMMER,73,28,69,32},{"tin breath",REED,55,33,19,22},{"drizzle",WASH,55,31,42,45},
    {"salt flat",SURF,79,12,33,55},{"brake dust",OCTAVE,72,17,23,69},{"pinwheel",RING,46,19,61,28},{"chrome",JANGLE,92,16,25,48},
    {"earth wire",FEEDBACK,34,65,74,79},{"coil",RING,66,21,82,60},{"amp wall",OCTAVE,88,9,63,96},{"strata",BOW,57,34,66,79},
    {"slow orbit",SHIMMER,64,7,92,61},{"far field",BOW,40,47,83,34},{"toy horn",REED,67,13,50,59},{"red eye",RING,61,33,68,21},
    {"valve",REED,94,12,17,66},{"siren",FEEDBACK,73,15,64,67},{"tiny star",SHIMMER,92,13,24,79},{"back seat",OCTAVE,28,17,27,42},
    {"strobe",RING,77,5,21,86},{"wire rain",JANGLE,80,8,66,28},{"wallpaper",BOW,33,59,68,47},{"backwash",FEEDBACK,62,47,76,45},
    {"pink moon",SHIMMER,43,9,46,36},{"wool",REED,33,25,19,19},{"room tone",BOW,25,32,46,12},{"cedar",OCTAVE,23,7,12,19},
    {"loud bloom",FEEDBACK,86,35,60,99},{"dust devil",OCTAVE,81,27,31,86},{"neon rain",RING,84,8,33,62},{"driftwood",CRUSH,49,39,67,83},
    {"fibreglass",BOW,78,23,24,67},{"split pea",REED,58,14,25,71},{"tea light",SHIMMER,62,23,45,27},{"spool",RING,47,41,38,27},
    {"wet asphalt",OCTAVE,47,3,20,58},{"blowback",FEEDBACK,75,31,56,71},{"flint",RING,59,9,19,62},{"burnt sun",SHIMMER,76,21,42,47},
    // Instrument crates. Append after the family bank to preserve old project IDs.
    {"offset 62",OFFSET_GTR,71,22,44,28},{"bridge JM",OFFSET_GTR,98,36,17,46},{"neck velvet",OFFSET_GTR,24,12,24,7},
    {"palm mute",OFFSET_GTR,8,66,2,57},{"red pawn",OFFSET_GTR,53,43,76,91},{"open coil",OFFSET_GTR,83,4,36,13},
    {"glide bar",GLIDER,81,8,98,55},{"rake",JANGLE,85,54,23,85},{"twin tank",SURF,47,38,28,12},
    {"fuzz stack",CRUSH,66,18,55,92},{"jag bite",OFFSET_GTR,79,59,36,73},{"12 string",JANGLE,99,10,26,38},
    {"deep stack",BASS,37,8,7,39},{"flat neck",FLATWOUND,17,8,9,11},{"foam mute",FLATWOUND,5,21,3,16},
    {"post punk",FLATWOUND,91,61,24,48},{"p bass",FLATWOUND,46,16,6,36},{"wool fuzz",FLATWOUND,29,25,11,88},
    {"low B",BASS,12,3,3,9},{"black pick",BASS,87,41,12,69},{"torn cone",OCTAVE,73,3,9,91},
    {"round sub",OCTAVE,19,1,6,14},{"burnt DI",FLATWOUND,74,25,3,96},{"slide bass",FLATWOUND,53,14,66,29},
    {"velour",CLOUD,32,14,42,22},{"skyline",CLOUD,84,21,64,61},{"quiet pool",CLOUD,23,5,14,10},
    {"starlit",SHIMMER,93,12,34,41},{"violet air",WASH,48,53,63,38},{"rain choir",CHOIR,44,73,39,12},
    {"sea glass",CLOUD,97,5,11,19},{"swans",BOW,52,19,77,18},{"tape drift",TAPE,33,26,93,21},
    {"rush pad",ORGAN,57,4,31,43},{"clouded",CLOUD,49,37,85,41},{"mesh pad",CLOUD,71,66,56,88},
    {"fifth haze",PEDAL_TONE,77,7,22,40},{"drone amp",PEDAL_TONE,26,24,42,93},{"rain line",PEDAL_TONE,53,85,83,38},
    {"dark core",PEDAL_TONE,9,3,8,15},{"buzz wire",FEEDBACK,53,25,14,83},{"tanpura",PEDAL_TONE,88,21,78,66},
    {"sun flare",HARM,86,8,68,31},{"dust bed",DUST,19,48,34,36},{"suspended",PEDAL_TONE,63,4,97,18},
    {"organ ice",BOW,24,28,57,54},{"radio sun",RING,39,12,61,45},{"low mist",PEDAL_TONE,32,41,18,27},
    {"pink hiss",STATIC_FM,38,98,11,11},{"storm",STATIC_FM,7,87,68,33},{"shortwave",STATIC_FM,74,62,81,89},
    {"antenna",FEEDBACK,92,81,32,79},{"sea foam",STATIC_FM,48,81,39,6},{"dust gate",PULSE,89,99,27,64},
    {"rust",STATIC_FM,28,74,19,85},{"arc weld",STATIC_FM,91,90,58,77},{"low radio",DUST,23,73,55,26},
    {"wire snow",STATIC_FM,79,97,25,29},{"flicker",RING,58,72,74,96},{"train hum",STATIC_FM,12,49,41,54},
    {"soft solo",SOLO,28,9,37,18},{"hot lead",SOLO,83,19,24,83},{"flute mist",FLUTE,68,25,37,15},
    {"torn reed",REED,74,36,45,65},{"halo lead",SOLO,56,24,75,43},{"sine line",SOLO,2,1,8,3},
    {"glass FM",BELL,83,11,14,75},{"vox lead",CHOIR,93,8,41,51},{"laser pen",SOLO,96,11,51,65},
    {"honey fuzz",SOLO,41,28,28,96},{"ribbon",SOLO,61,17,93,21},{"split reed",REED,61,23,38,53},
    // Ride, Slowdive, Curve, MBV, Lush and DIIV: ordinary patches 233–256.
    {"leave organ",TONEWHEEL,78,6,9,92},{"OX4 rotor",TONEWHEEL,46,12,34,41},{"vapour twin",JANGLE,74,13,44,28},{"chrome four",BASS,45,11,6,47},
    {"soft focus",CLOUD,64,7,48,37},{"lush strings",SHEET,57,9,51,14},{"shanty mist",MODULAR,65,21,34,63},{"space sea",PEDAL_TONE,66,19,64,28},
    {"horror DI",IRON_DI,76,15,12,78},{"fait wah",WAH_STACK,94,23,21,92},{"ice siren",AIR_LIBRARY,36,33,26,37},{"split loop",MODULAR,85,54,9,97},
    {"only air",AIR_LIBRARY,61,17,37,52},{"glide EQ",WAH_STACK,48,11,96,59},{"soon haze",SHEET,84,38,77,64},{"hollow VOX",AIR_LIBRARY,23,19,65,88},
    {"sweetness",JANGLE,95,11,41,21},{"breeze",SHEET,77,14,24,29},{"prism lead",SOLO,62,7,49,32},{"split silk",HARM,61,15,58,27},
    {"doused",OFFSET_GTR,93,41,34,42},{"under blue",SURF,61,33,62,38},{"bass line",IRON_DI,52,16,12,31},{"mirror pad",SHEET,36,18,44,27}
};
// Matching inserts are applied only on explicit SEL. Path is in signal order;
// wet levels are indexed by identity: reverse, drive, chorus, gate, echo, room.
const Rig rigs[]={
    {{{3,1,2,4,0,5},{0,13,23,0,15,14},0,0},2,3,96,3,24},
    {{{2,4,5,1,3,0},{0,14,52,0,29,21},0,0},5,2,62,3,31},
    {{{2,4,1,3,0,5},{8,17,35,0,27,24},0,0},7,3,55,5,28},
    {{{1,2,4,5,3,0},{0,28,36,0,12,8},0,0},2,3,56,2,19},
    {{{1,0,5,4,2,3},{0,6,8,0,13,65},0,0},6,3,52,5,28},
    {{{1,4,5,2,0,3},{0,9,16,0,23,57},0,0},7,3,45,4,36},
    {{{3,4,2,5,0,1},{0,11,21,12,45,39},0,0},6,4,67,5,59},
    {{{4,5,2,0,3,1},{12,6,27,0,55,49},0,0},2,1,55,6,63},
    {{{1,3,4,2,0,5},{0,57,19,14,19,11},0,2},1,5,76,2,23},
    {{{1,4,3,0,2,5},{29,69,14,27,14,18},0,3},3,3,82,1,30},
    {{{2,5,4,0,1,3},{16,23,32,0,24,37},0,0},5,3,56,4,32},
    {{{3,1,4,0,2,5},{19,52,17,51,33,15},0,3},0,5,78,2,31},
    {{{2,0,1,4,5,3},{21,22,23,0,13,22},0,0},2,3,46,3,21},
    {{{0,1,2,3,4,5},{93,66,16,0,11,34},0,0},ABYSS,3,51,2,25},
    {{{0,1,3,2,4,5},{68,57,24,0,19,42},0,0},ABYSS,3,54,3,22},
    {{{0,2,5,1,4,3},{49,24,32,0,17,36},0,0},5,2,62,4,30},
    {{{2,4,5,0,1,3},{7,12,43,0,24,21},0,0},7,3,45,4,33},
    {{{2,5,4,3,0,1},{0,5,32,8,35,34},0,0},6,2,65,3,29},
    {{{1,2,4,5,0,3},{9,22,36,0,26,19},0,0},2,3,59,5,51},
    {{{2,4,0,5,3,1},{31,9,38,13,18,38},0,2},7,2,57,3,37},
    {{{2,1,4,3,0,5},{6,26,51,9,28,16},0,0},1,3,55,3,31},
    {{{4,2,1,5,3,0},{9,18,43,8,39,26},0,0},7,2,67,4,33},
    {{{1,2,3,0,4,5},{0,38,27,0,17,8},0,0},2,3,65,2,22},
    {{{2,5,4,1,0,3},{11,12,32,0,35,36},0,0},6,3,46,4,38}
};
// The first two lanes determine the initial colour. Parallel boards leave a
// separate articulation path around the densest effects.
const Family families[]={
    {"Ride",{{3,2,4,1,0,5},{10,24,38,31,29,19},0,0},{34,18,37,31}},
    {"Slowdive",{{2,4,0,5,1,3},{39,12,43,11,39,56},0,0},{67,38,58,14}},
    {"Curve",{{1,3,4,0,2,5},{27,57,14,39,28,21},0,3},{47,11,36,73}},
    {"Lush",{{2,4,5,3,0,1},{11,12,47,8,23,33},0,0},{42,31,42,11}},
    {"Catherine Wheel",{{0,1,4,2,3,5},{25,51,21,0,19,16},0,2},{40,26,41,64}},
    {"Nothing",{{5,1,0,2,4,3},{36,72,12,5,9,32},0,0},{58,30,39,81}},
    {"DIIV",{{2,1,4,3,0,5},{12,26,46,17,27,17},0,0},{36,43,37,26}},
    {"MBV",{{0,1,2,3,4,5},{82,67,17,0,13,38},0,0},{73,74,68,65}},
    {"Cocteau Twins",{{2,4,5,0,1,3},{21,7,52,9,36,40},0,0},{54,32,52,17}},
    {"Swirlies",{{4,1,2,3,0,5},{32,49,31,15,23,31},0,3},{54,59,34,51}},
    {"JAMC",{{1,0,4,5,3,2},{13,86,8,4,29,14},0,0},{32,12,24,86}},
    {"Mojave 3",{{2,3,4,0,5,1},{11,7,16,14,26,26},0,0},{28,18,34,10}},
    {"Chapterhouse",{{4,3,2,0,1,5},{26,34,24,26,28,23},0,0},{43,21,34,33}},
    {"Swervedriver",{{1,2,4,3,0,5},{18,53,23,19,26,22},0,3},{47,46,39,57}},
    {"Stereolab",{{3,1,4,2,0,5},{7,36,17,56,21,9},0,0},{34,22,23,42}},
    {"Low",{{1,4,5,0,2,3},{12,15,12,4,14,42},0,0},{27,15,57,21}},
    {"Seefeel",{{4,2,3,0,5,1},{43,18,39,36,54,48},0,3},{61,46,54,17}},
    {"M83",{{3,2,1,4,0,5},{27,30,38,29,43,44},0,0},{59,22,50,37}},
    {"Whirr",{{0,5,1,2,3,4},{48,68,21,4,17,51},0,0},{64,43,58,68}},
    {"Drop Nineteens",{{2,0,1,4,3,5},{21,32,36,9,27,29},0,2},{41,38,41,38}},
    {"Pale Saints",{{2,4,0,5,3,1},{18,11,45,8,34,47},0,0},{52,28,50,19}},
    {"A Place to Bury",{{3,1,4,0,5,2},{34,75,8,42,20,29},0,2},{44,37,29,87}},
    {"Alison's Halo",{{0,2,5,1,4,3},{53,16,39,9,27,49},0,0},{59,46,57,25}},
    {"The Verve",{{1,4,2,5,0,3},{14,34,37,8,49,31},0,0},{39,38,47,42}},
    {"Boris",{{5,0,1,3,2,4},{57,83,16,0,12,38},0,3},{67,49,55,92}},
    {"Spacemen 3",{{3,4,2,1,0,5},{27,34,37,61,44,37},0,0},{50,47,55,38}},
    {"Medicine",{{4,1,0,2,3,5},{29,69,28,24,26,32},0,0},{47,36,39,71}},
    {"Kitchens",{{2,4,3,0,1,5},{25,28,45,26,49,41},0,3},{47,34,45,39}},
    {"Grouper",{{0,5,2,4,1,3},{62,11,24,0,32,61},0,0},{74,31,69,13}},
    {"Deafheaven",{{1,5,2,0,4,3},{44,59,20,6,26,55},0,2},{67,42,55,82}},
    {"The Boo Radleys",{{1,2,0,4,3,5},{31,38,42,13,19,23},0,0},{39,36,37,45}},
    {"Hum",{{2,1,5,0,3,4},{23,63,34,8,11,29},0,2},{37,24,42,73}}
};
typedef char bank_count[(sizeof bank/sizeof *bank==EXTENDED+sizeof rigs/sizeof *rigs && sizeof bank/sizeof *bank<=256)?1:-1];
const int patches=sizeof bank/sizeof *bank;
const Kit kits[]={
    {"Elephant",57,184,81,87,77,39},{"Baggy",64,207,67,61,46,16},
    {"Break dust",71,244,79,92,39,65},{"Bristol",43,142,54,39,71,56},
    {"Oxford",61,191,85,88,92,27},{"Creation",59,174,70,62,54,49},
    {"Club 89",54,229,92,37,65,21},{"Last bus",48,159,68,48,42,37},
    {"Photocopy",78,237,39,95,34,94},{"Jungle",68,251,73,71,31,52},
    {"Satin",52,184,52,42,55,9},{"Pillow",45,131,37,26,38,8},
    {"Glasshouse",81,222,89,82,87,18},{"Radio",73,159,47,63,59,83},
    {"Subway",39,168,91,52,97,46},{"Steel",84,254,96,98,74,96},
    {"Tea towel",49,158,78,32,49,10},{"Brushwork",61,168,53,78,68,6},
    {"Pirate FM",63,226,79,94,43,78},{"B-boy room",54,195,82,80,62,54},
    {"Tin chapel",74,243,92,55,85,42},{"Factory 6",69,191,67,81,39,89},
    {"Dub cellar",38,149,94,28,95,21},{"Tape ghost",47,163,75,56,71,62},
    {"Akai dust",77,211,74,87,56,93},{"Minidisc",62,189,63,61,72,61},
    {"Boiler",67,193,85,48,87,37},{"Wire cage",81,251,93,82,51,63},
    {"Soundcheck",58,177,89,82,82,51},{"Brick hall",51,166,77,89,98,27},
    {"Big coat",45,135,94,53,89,72},{"Wheatfield",61,181,64,76,77,18},
    {"Overload",51,215,95,88,41,96},{"Cold steel",65,239,88,83,37,82},
    {"Black box",46,172,87,59,45,89},{"Razor tape",73,227,71,94,29,77}
};
typedef char kit_count[(sizeof kits/sizeof *kits==KITS)?1:-1];
const char *const modelName[]={"auto","skin","felt","chop","alloy","dub","crush","spring","room"};
int pad_model(int kit,int lane,int override){
    if(override)return override;
    // Kick / snare and rim / cymbals and shakers / shells and odd percussion.
    static const uint8_t models[KITS][4]={
        {ROOM,ROOM,CLASSIC,ROOM},{CLASSIC,CLASSIC,CLASSIC,ROOM},{BREAK,BREAK,CLASSIC,BREAK},{DUB,FELT,FELT,ROOM},
        {CLASSIC,ROOM,ROOM,ROOM},{ROOM,CLASSIC,ROOM,CLASSIC},{CLASSIC,SPRING,METAL,DUB},{DUB,CLASSIC,FELT,CLASSIC},
        {BREAK,GRAIN,BREAK,GRAIN},{CLASSIC,BREAK,CLASSIC,BREAK},{FELT,CLASSIC,FELT,FELT},{FELT,FELT,FELT,CLASSIC},
        {ROOM,SPRING,ROOM,SPRING},{BREAK,ROOM,BREAK,CLASSIC},{DUB,ROOM,CLASSIC,DUB},{METAL,METAL,METAL,SPRING},
        {FELT,FELT,FELT,ROOM},{FELT,ROOM,FELT,FELT},{BREAK,BREAK,GRAIN,SPRING},{DUB,BREAK,ROOM,BREAK},
        {ROOM,METAL,METAL,SPRING},{GRAIN,METAL,BREAK,METAL},{DUB,SPRING,FELT,DUB},{DUB,GRAIN,ROOM,SPRING},
        {BREAK,GRAIN,GRAIN,BREAK},{GRAIN,ROOM,GRAIN,FELT},{DUB,SPRING,METAL,SPRING},{METAL,SPRING,BREAK,METAL},
        {ROOM,ROOM,BREAK,ROOM},{ROOM,ROOM,ROOM,SPRING},{DUB,FELT,GRAIN,ROOM},{FELT,BREAK,FELT,SPRING},
        {DUB,BREAK,METAL,GRAIN},{BREAK,METAL,GRAIN,SPRING},{DUB,GRAIN,BREAK,METAL},{GRAIN,BREAK,SPRING,GRAIN}};
    int group=lane==0||lane==13?0:lane==1||lane==4||lane==12?1:((0x872cu>>lane)&1)?2:3;
    return models[kit][group];
}
const char *const beats[]={"Madchester","Bristol","Break cut","Oxford","Trip hop","Motorik","Slow dance","Baggy dub",
    "Rush hour","Ghost cut","Waltz out","Black cab","Rollers","Pale room","Warehouse","Daybreak",
    "Mad lift","Bristol B","Cut up","Rushes","Dust hop","Motor B","Sway","Tamb dub",
    "Fast lift","Ghost B","Last waltz","Cab ride","Break fill","Room fill","Rave up","Sunset",
    "Rave bell","Belt drive","Air lock","Hush room","Six storey","Rewind","Low rider","Tape cut",
    "Floodlit","Wire dub","Downpour","In waves","Bad signal","Basement","Dead air","Black ice",
    "Rush bell","Sidecar","Spring FM","Soft floor","Peak hour","Flip side","Deep cut","Roll out",
    "Spillway","Live wire","Backlit","Wake up","Red road","No roof","Air pocket","Frozen",
    "Anxious","Press iron","Night shift","Hydraulics","Blue steel","Latch cut","Short fuse","Hiss gate"};
const char *const chordName[]={"5","m7","add9","maj7","sus2","m9","sus4","6"};
static const int harmony[8][4]={{0,7,12,19},{0,7,10,15},{0,7,14,16},{0,7,11,16},{0,7,12,14},{0,3,10,14},{0,5,7,12},{0,7,9,16}};
const char *const fxName[]={"Reverse","Fuzz","Chorus","Tremolo","Tape","Bloom"};
const char *const roomName[]={"40 / 400","42 / 250","45 / air","46 / 500","47 / reg","49 / silk","focus","strings","abyss","Prism","Mist"};
#include "performance.h"

void pattern(Scene *s,int n){
    // Kick, backbeat, hats, extra percussion and grace notes; lift versions change orchestration and ending.
    static const uint16_t rows[32][5]={
        {0x4521,0x1010,0x55dd,0x2222,0x4080},{0x0489,0x1040,0x5515,0x8002,0x0200},
        {0x2245,0x1090,0x5755,0x4104,0x4820},{0x4541,0x1010,0x5555,0x0101,0x0a00},
        {0x0861,0x0100,0x4515,0x4010,0x8040},{0x1111,0x1010,0x5555,0x4444,0},
        {0x0401,0x1010,0x1111,0x0140,0x0800},{0x4125,0x1010,0x5d55,0x8888,0x0040},
        {0x4949,0x1010,0xffff,0x4040,0x0420},{0x4a09,0x1210,0x5d77,0x2240,0x8044},
        {0x1249,0x0410,0x9249,0x2082,0x0820},{0x8109,0x1040,0x5155,0x0004,0x0200},
        {0x6581,0x1090,0x7575,0x4440,0x8220},{0x1041,0x0108,0x1145,0x0001,0x2000},
        {0x1111,0x1010,0xdddd,0x0444,0x8080},{0x0241,0x1010,0x1555,0x0100,0x8040},
        {0x1145,0x1010,0x7d57,0x4492,0x0828},{0x5151,0x1040,0x5d5d,0x0282,0x2020},
        {0x0425,0x0810,0x4a55,0x8081,0x0240},{0x2001,0x0100,0x1141,0x8008,0x0400},
        {0x9141,0x1010,0xdddd,0x0442,0x0088},{0x2509,0x1080,0xa557,0x4824,0x0230},
        {0x4085,0x0410,0x5151,0x0202,0x0820},{0x1205,0x2090,0x7557,0x1048,0x0c02},
        {0x0945,0x1050,0x5557,0x4001,0x8100},{0x2041,0x0108,0x8855,0x0024,0x2080},
        {0x8821,0x1410,0xdddd,0x0201,0x4140},{0x0481,0x2010,0x4925,0x8042,0x0120},
        {0x4915,0x0840,0xed53,0x2042,0x1280},{0x0149,0x1010,0x7755,0x2022,0x0480},
        {0x0101,0x1000,0x1101,0x0080,0x0400},{0x1085,0x0240,0x55ab,0x4204,0x2020}};
    s->beat=n;
    int take=n/32;n&=31;
    for(int k=0;k<64;k++)s->locks[k]=0;
    for(int k=0;k<16;k++)for(int j=0;j<32;j++)s->hit[k][j]=0;
    if(take==6){
        // Industrial: alternate machine and room attacks against one another.
        static const uint16_t factoryFloor[8][4]={
            {0x4525,0x1010,0x5d77,0x1224},{0x1391,0x1010,0x555f,0x4848},
            {0x0981,0x0100,0x5d51,0x8424},{0x5169,0x1090,0xd5d5,0x2822},
            {0x2145,0x1210,0x4955,0x8442},{0x0885,0x2100,0x7771,0x1012},
            {0x4551,0x1050,0xffff,0x2228},{0x44a1,0x0810,0x3333,0x8542}};
        for(int i=0;i<64;i++){
            const uint16_t *r=factoryFloor[n];unsigned bit=1u<<(i&15);
            if(r[0]&bit){punch(s,0,i,14);if(!(i&7))punch(s,13,i,9);}
            if(r[1]&bit){punch(s,1,i,14);punch(s,12,i,7);}
            if(r[2]&bit)punch(s,2,i,(i&1)?5:9);
            if(r[3]&bit)punch(s,(i&16)?14:15,i,7);
        }
        punch(s,1,29,6);s->locks[29]=0x11;
        punch(s,6,57,9);punch(s,7,59,12);punch(s,1,62,11);s->locks[62]=0x21;
        return;
    }
    for(int i=0;i<16;i++){
        const uint16_t *r=rows[n%16+(take>=4?16:0)]; int b=1<<i;
        if(r[0]&b)punch(s,0,i,i%4?11:14);
        if(r[1]&b)punch(s,1,i,13);
        if(r[2]&b)punch(s,n>=16?9:2,i,i%4?6+i%3:10);
        if(r[3]&b)punch(s,(int[]){5,3,10,8}[n%4],i,7);
        if(r[4]&b)punch(s,1,i,4);
        if(n>=16&&i>=12)punch(s,6+(i+n)%2,i,6+(i-12)*2);
    }
    if(n>=16)punch(s,8,0,10);
    // Alternate hat accents, a kick pickup, a little space, then a different turnaround.
    for(int j=0;j<16;j++)for(int i=16;i<64;i++)punch(s,j,i,hit(s,j,i%16));
    punch(s,2,23,4);punch(s,0,30,9);punch(s,2,38,0);punch(s,1,43,5);
    punch(s,1,58,4);punch(s,6,61,9);punch(s,7,63,12);
    for(int i=0;i<64;i++){
        int j=i&15;
        if(take==1){ // dub cut: strip the top, move the backbeats, leave space on bar three
            if((i&3)!=2){punch(s,2,i,0);punch(s,9,i,0);}
            if(j==4||j==12)punch(s,1,i,0);
            if(j==8)punch(s,12,i,13);
            if(i>=32&&i<44)punch(s,0,i,0);
            if(j==13)punch(s,4,i,5);
        }else if(take==2){ // sticks: cross-rhythm against a straight quarter pulse
            if(!(j&3))punch(s,0,i,12);
            if((i&7)==3||(i&7)==6||!(i&7))punch(s,11,i,8+(i&3));
            if(j==1||j==9)punch(s,5,i,6);
            if(j==14)punch(s,3,i,9);
            if(i==46)s->locks[i]=0x13;
        }else if(take==4){ // delayed tambourines answer the rim; shutter on the fourth bar
            if((i&7)==5)punch(s,10,i,i&16?9:5);
            if(j==6||j==13)punch(s,4,i,7);
            if(i==52||i==54){punch(s,1,i,10);s->locks[i]=0x11;}
            if(i>=60)for(int lane=0;lane<16;lane++)punch(s,lane,i,0);
        }else if(take==5){ // two-bar low tom response, late crash, scattered tape cuts
            if(j==3||j==11)punch(s,7,i,10);
            if(j==14){punch(s,6,i,9);s->locks[i]=0x16;}
            if((i&31)==24)punch(s,8,i,9);
            if(i&16){punch(s,2,i,0);if(j==5||j==10)punch(s,15,i,7);}
        }else if(take==3){ // blown-out fills: snare drags, falling toms and late crashes
            if(j==7||j==15){punch(s,1,i,7);s->locks[i]=(i&16)?0x21:0x11;}
            if(i>=56){punch(s,6+((i>>1)&1),i,8+(i&3));punch(s,2,i,0);}
            if(i==0||i==33)punch(s,8,i,11);
        }
    }
}
// Print the balance into editable tape settings at load time.
typedef struct {
    uint8_t gain[TRACKS]; // lead, chords, guitar, bass, drone, kit
    uint8_t mix,hall;     // pedal blend and independent drum return
} SongMix;
static void song_mix(Tape *t,const SongMix *m){
    for(int j=0;j<TRACKS;j++)t->gain[j]=m->gain[j];
    t->mix=m->mix;
    t->pad[0].level=87;t->pad[1].level=85;
    t->drumSend=0;t->drumSpace=DRUM_HALL;t->drumDecay=53;t->drumTone=52;t->drumRoom=m->hall;
}
void factory_base(Tape *t,int song){
    // Clear the destination directly instead of keeping a mostly empty Tape in flash.
    static const uint8_t gain[]={64,52,61,68,24,76},tone[]={66,53,64,69,38};
    static const uint8_t attack[]={7,32,5,1,46},release[]={42,46,34,11,52};
    __builtin_memset(t,0,sizeof *t);
    t->version=EDITION;t->count=12;t->bpm=110;t->swing=12;t->song=t->loop=1;
    __builtin_memcpy(t->gain,gain,sizeof gain);__builtin_memcpy(t->tone,tone,sizeof tone);
    __builtin_memcpy(t->attack,attack,sizeof attack);__builtin_memcpy(t->release,release,sizeof release);
    t->shared=(Board){{0,1,2,3,4,5},{32,27,30,0,25,33},0,0};
    t->room=2;t->reverse=65;t->rate=t->echo=3;t->regen=36;t->gate=65;t->drumRoom=30;t->mix=85;
    t->drumSpace=DRUM_PLATE;t->drumDecay=DEFAULT_DECAY;t->drumTone=DEFAULT_TONE;
    default_pads(t);default_sends(t);
    if(!song){
        t->room=ABYSS;t->mix=91;t->reverse=57;
        t->shared=(Board){{0,1,2,3,4,5},{61,56,24,0,17,41},0,0};
        t->attack[0]=18;t->attack[1]=24;t->attack[2]=11;
        t->release[0]=52;t->release[1]=49;t->release[2]=45;
        t->gain[0]=76;t->gain[1]=61;t->gain[2]=76;t->gain[3]=62;t->gain[4]=41;
    }
    static const uint8_t roots[4][8]={{50,55,59,52,57,54,55,50},{48,51,53,46,55,50,53,48},{52,45,50,55,47,50,45,52},{53,50,48,46,55,53,50,48}};
    static const uint8_t path[]={0,1,2,3,1,2,4,5,6,4,5,7};
    t->bpm=(int[]){110,78,146,94}[song];
    t->swing=(int[]){28,39,9,3}[song];
    for(int i=0;i<16;i++)t->drumTune[i]=t->decay[i]=50;
    for(int k=0;k<SCENES;k++){
        Scene *s=&t->reel[k]; int r=roots[song][k];
        s->root=r;s->shape=(int[]){4,3,1,5,2,1,6,2}[k];
        s->kit=(int[]){1,3,2,4}[song];
        pattern(s,song+(k==3||k==6?16:0));
        for(int j=0;j<TRACKS;j++)s->length[j]=j==DRUMS?64:16;
        // Picked strings, two-course chimes, deep bass and slow pads replace
        // the old consecutive patch IDs (including the always-on hiss bed).
        static const uint8_t ensembles[4][5]={
            {244,246,160,172,203},{242,237,162,173,201},
            {220,243,241,240,204},{236,249,234,176,199}};
        for(int j=0;j<PARTS;j++)s->patch[j]=ensembles[song][j];
        if(k==4||k==5)s->patch[2]=(uint8_t[]){245,165,48,166}[song];
        s->macro[0]=42+k*5;s->macro[1]=34;s->macro[2]=56;s->macro[3]=k>=4?55:29;
        if(!song){s->macro[HAZE]=66+k*3;s->macro[GLIDE]=62;s->macro[SWELL]=68;s->macro[BURN]=k>=4?68:54;}
        s->seq[1][0]=(Event){r,16};s->seq[4][0]=(Event){r+12,16};
        s->seq[2][2]=(Event){r+7,7};s->seq[2][10]=(Event){r+14,6};
        s->seq[3][0]=(Event){r-12,6};s->seq[3][6]=(Event){r-5,2};s->seq[3][9]=(Event){r-12,6};
        s->seq[0][(int[]){3,5,4,3,6,3,7,5}[k]]=(Event){r+14,4};s->seq[0][11]=(Event){r+(k%2?19:12),5};
        s->length[0]=64;s->length[3]=32;
        s->seq[0][19]=(Event){r+19,7};s->seq[0][31]=(Event){r+12,9};
        s->seq[0][49+k%4]=(Event){r+7,5};s->seq[0][57]=(Event){r+12,6};
        s->seq[3][16]=(Event){r-12,9};s->seq[3][26]=(Event){r-5,3};s->seq[3][30]=(Event){r,2};
    }
    for(int i=0;i<t->count;i++)t->order[i]=(Order){path[i],i==0?2:4,0,i==0?0:i<3?1:i==11?37:0};
}
void factory(Tape *t,int song){
    static const SongMix mixes[]={
        {{80,56,89,74,34,76},91,45},
        {{89,78,94,93,35,82},75,48},
        {{78,71,68,85,32,74},85,36},
        {{91,66,79,86,33,76},80,43}
    };
    factory_base(t,song);song_mix(t,&mixes[song]);
}
int valid(const Tape *t){
    if(t->savedSends>1)return 0;
    for(int j=0;j<TRACKS;j++)if(t->priorSend[j]>100)return 0;
    for(int i=0;i<16;i++)if(t->priorPad[i]>100)return 0;
    for(int j=0;j<PARTS;j++)if(t->send[j]>100)return 0;
    if(t->version!=EDITION||!t->count||t->count>ORDERS||t->bpm<45||t->bpm>210||t->swing>60||t->room>=ROOMS||t->rate>7||t->echo>7||t->theme>3||t->boot>3||t->input>100||t->mix>100||t->regen>94||t->drumSend>100||t->gate>100||t->reverse>100)return 0;
    if(!board_ok(&t->shared)||t->drumRoom>100||t->drumSpace>=DRUM_SPACES||t->drumDecay>100||t->drumTone>100)return 0;
    for(int sc=0;sc<=SCENES;sc++)for(int i=0;i<FXN;i++)if(t->type[sc][i]>BLOOM+ROOMS)return 0;
    for(int j=0;j<TRACKS;j++)if(t->gain[j]>100)return 0;
    for(int i=0;i<ORDERS;i++)if(t->order[i].scene>=SCENES||t->order[i].bars>64||t->order[i].shift < -12||t->order[i].shift>12)return 0;
    for(int i=0;i<16;i++){
        const Pad *p=t->pad+i;
        if(t->decay[i]>100||t->drumTune[i]>100||p->model>=MODELS||p->level>100||p->noise>100||
           p->snap>100||p->pan>100||p->send>100||p->colour>100||p->grit>100)return 0;
    }
    for(int i=0;i<SCENES;i++){
        const Scene *s=t->reel+i;
        if((t->local>>i&1)&&!board_ok(t->boards+i))return 0;
        for(int j=0;j<PARTS;j++){
            const Shape *p=&t->shape[i][j];
            if(p->colour < -50||p->colour>50||p->air < -50||p->air>50||p->edge < -50||p->edge>50||p->drift < -50||p->drift>50)return 0;
        }
        if(s->kit>=KITS||s->beat>=BEATS||s->shape>=8||s->root>72||s->root<36)return 0;
        for(int j=0;j<TRACKS;j++)if(!s->length[j]||s->length[j]>64)return 0;
        for(int j=0;j<PARTS;j++)for(int k=0;k<64;k++)if(s->seq[j][k].note>127||s->seq[j][k].len>64)return 0;
        for(int j=0;j<4;j++)if(s->macro[j]>100)return 0;
        for(int j=0;j<PARTS;j++)if(s->patch[j]>=patches||t->tone[j]>100||t->attack[j]>100||t->release[j]>100)return 0;
    }
    return 1;
}
