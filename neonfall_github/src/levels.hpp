#pragma once
// Datos de cada zona. Se incluye desde game.hpp.
constexpr int LEVELS = 5;
static int g_level = 0;

static const Block WORLD[] = {
    {-6, 6, 1.5f, 1.5f, 5, 0xFF303A70}, {6, 8, 2, 1.5f, 7, 0xFF4A2A70},
    {-5, 15, 2, 2, 8, 0xFF203A60},      {3, 5, .6f, .6f, .8f, 0xFFB07000},
    {1, 11, 2.5f, .4f, 1.2f, 0xFF00A0B0}, {-2, 4, .5f, .5f, .5f, 0xFFB07000},
};

static const Block EXTRA[] = {
    {-7.5f, 26, 5.5f, .4f, 4, 0xFF343A60}, {7.5f, 26, 5.5f, .4f, 4, 0xFF343A60},  // muro
    {-8, 20, 2, 2, 6, 0xFF503060},        {8, 19, 2.5f, 2, 9, 0xFF203A60},
    {6, 33, 2, 2, 5, 0xFF303A70},         {-9, 22.8f, .4f, 1.6f, 2, 0xFF404858},
};
// Metro 09: andenes, vagones y pilares
static const Block METRO[] = {
    {-12, 9, 1, 13, 4, 0xFF303038},  {12, 9, 1, 13, 4, 0xFF303038},
    {-4, 8, 1.4f, 4, 2.4f, 0xFF506878},  {4, 17, 1.4f, 4, 2.4f, 0xFF785048},
    {2, 6, .4f, .4f, 5, 0xFF585860},     {-2, 16, .4f, .4f, 5, 0xFF585860},
    {7, 9, 2.5f, .5f, 1.1f, 0xFF707040}, {-8, 18, 2, .5f, 1.1f, 0xFF707040},
    {-7.5f, 26, 5.5f, .4f, 4, 0xFF383840}, {7.5f, 26, 5.5f, .4f, 4, 0xFF383840},
    {-6, 32, 1, 3, 2.4f, 0xFF506878},
};
static const Block LAB[] = {
    {-6, 7, .4f, 3, 3, 0xFFB0C0C8},  {6, 7, .4f, 3, 3, 0xFFB0C0C8},
    {0, 10, 2.5f, .4f, 3, 0xFFB0C0C8}, {-5, 18, 3, .4f, 3, 0xFFB0C0C8},
    {5, 18, 3, .4f, 3, 0xFFB0C0C8},    {-2, 6, .7f, .7f, 1, 0xFF30C080},
    {3, 21, .7f, .7f, 1, 0xFF30C080},  {0, 33, 1, 1, 4, 0xFF30C080},
    {-7.5f, 26, 5.5f, .4f, 4, 0xFF8090A0}, {7.5f, 26, 5.5f, .4f, 4, 0xFF8090A0},
};
static const Block FACTORY[] = {
    {-7, 8, 2, 2, 3, 0xFF806020},     {3, 8, 3, .5f, 1.1f, 0xFF585858},
    {-3, 13, 3, .5f, 1.1f, 0xFF585858}, {7, 15, 1.5f, 3, 4, 0xFF705030},
    {-7, 18, 1.5f, 1.5f, 2, 0xFF806020}, {1, 19, 2, 2, 5, 0xFF484848},
    {5, 33, 2, 1, 3, 0xFF705030},
    {-7.5f, 26, 5.5f, .4f, 4, 0xFF806020}, {7.5f, 26, 5.5f, .4f, 4, 0xFF806020},
};
static const Block CORE[] = {
    {-6, 6, .6f, .6f, 8, 0xFF901860},  {6, 6, .6f, .6f, 8, 0xFF901860},
    {-6, 14, .6f, .6f, 8, 0xFF901860}, {6, 14, .6f, .6f, 8, 0xFF901860},
    {-4, 20, .6f, .6f, 8, 0xFF901860}, {4, 20, .6f, .6f, 8, 0xFF901860},
    {0, 36, 2, 1, 9, 0xFFC02050},
    {-7.5f, 26, 5.5f, .4f, 4, 0xFF601848}, {7.5f, 26, 5.5f, .4f, 4, 0xFF601848},
};
static const Block DOOR = {0, 26, 2, .3f, 3.5f, 0xFFB03040};

// Objetos: 0-1 fusibles, 2-3 grabaciones secretas, 4 terminal
struct Item { float x, z; uint32_t col; };
static const Item ITEMS[LEVELS][8] = {
    {
    {9, 3, 0xFFFFE000}, {-10.5f, 23, 0xFFFFE000},
    {-9, 9, 0xFF00FF88}, {10, 23, 0xFF00FF88}, {3, 24, 0xFF00E5FF},
    {-3, 7, 0xFFFF8000}, {7, 23, 0xFFFF8000}, {-6, 24, 0xFFFF4060},  // balas, balas, botiquin
    },
    {{-9, 14, 0xFFFFE000}, {9, 22, 0xFFFFE000}, {8, 3, 0xFF00FF88}, {-9, 23, 0xFF00FF88}, {0, 23, 0xFF00E5FF},
     {2, 11, 0xFFFF8000}, {-6, 3, 0xFFFF8000}, {9, 13, 0xFFFF4060}},
    {{-9, 8, 0xFFFFE000}, {9, 20, 0xFFFFE000}, {3, 4, 0xFF00FF88}, {-10, 23, 0xFF00FF88}, {0, 23, 0xFF00E5FF},
     {2, 14, 0xFFFF8000}, {-3, 21, 0xFFFF8000}, {9, 3, 0xFFFF4060}},
    {{-10, 13, 0xFFFFE000}, {10, 22, 0xFFFFE000}, {10, 4, 0xFF00FF88}, {-10, 23, 0xFF00FF88}, {0, 23, 0xFF00E5FF},
     {0, 11, 0xFFFF8000}, {4, 22, 0xFFFF8000}, {-3, 21, 0xFFFF4060}},
    {{-10, 10, 0xFFFFE000}, {10, 18, 0xFFFFE000}, {-9, 22, 0xFF00FF88}, {9, 3, 0xFF00FF88}, {0, 23, 0xFF00E5FF},
     {0, 8, 0xFFFF8000}, {3, 16, 0xFFFF8000}, {-3, 16, 0xFFFF4060}},
};
