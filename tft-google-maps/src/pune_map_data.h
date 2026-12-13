#pragma once
#include <Arduino.h>

// ============================================================================
// Offline Vector Map Data: Shivajinagar -> Deccan Gymkhana, Pune
// Coordinate system: Local meters relative to origin (0, 0) at
//   Shivajinagar Simla Office Chowk (approx 18.5308 N, 73.8475 E)
//   +X = East, +Y = South (screen-friendly orientation: North is Up / -Y)
// ============================================================================

struct Vec2 {
  float x;
  float y;
};

struct RoadSegment {
  const Vec2* pts;
  uint8_t count;
  uint8_t width;      // 1 = local street, 2 = main road, 3 = arterial/highway
  bool isArterial;    // Yellow/orange arterial styling in Google Maps
};

struct PolyArea {
  const Vec2* pts;
  uint8_t count;
  uint8_t type;       // 0 = park/green, 1 = water/river, 2 = landmark building
};

struct MapLabel {
  float x;
  float y;
  const char* text;
  uint8_t importance; // 1 = major area, 2 = road/landmark
};

// Maneuver types for Turn-by-Turn banner
enum ManeuverType : uint8_t {
  MANEUVER_STRAIGHT = 0,
  MANEUVER_SLIGHT_LEFT,
  MANEUVER_LEFT,
  MANEUVER_SLIGHT_RIGHT,
  MANEUVER_RIGHT,
  MANEUVER_ARRIVE
};

struct RoutePoint {
  float x;
  float y;
  float speedKmh;       // Simulated realistic Pune traffic speed
  uint8_t traffic;      // 0 = clear (blue), 1 = moderate (amber), 2 = heavy (red)
  ManeuverType maneuver;
  const char* street;   // Current/next street name for top banner
};

// ---------- ROUTE POLYLINE: SHIVAJINAGAR -> JM RD -> FC RD -> DECCAN ----------
// Total distance ~ 2.45 km
static const RoutePoint ROUTE_PTS[] = {
  // 0: Shivajinagar Start (Simla Office Chowk / Sancheti)
  {   0.0f,    0.0f, 22.0f, 0, MANEUVER_STRAIGHT,     "Shivajinagar" },
  // 1: Entering JM Road Southbound past Sancheti
  { -45.0f,  110.0f, 34.0f, 0, MANEUVER_STRAIGHT,     "JM Road" },
  // 2: JM Road near Modern College
  { -85.0f,  260.0f, 38.0f, 0, MANEUVER_STRAIGHT,     "JM Road" },
  // 3: JM Road near Jangli Maharaj Temple
  { -120.0f, 430.0f, 28.0f, 1, MANEUVER_STRAIGHT,     "JM Road" },
  // 4: JM Road approaching Bal Gandharva Chowk
  { -155.0f, 610.0f, 24.0f, 1, MANEUVER_SLIGHT_RIGHT, "Bal Gandharva" },
  // 5: Jhansi Rani Laxmibai Chowk (turn right toward FC Rd)
  { -195.0f, 760.0f, 18.0f, 2, MANEUVER_RIGHT,        "Jhansi Rani Sq" },
  // 6: Ghole Road / Connector toward FC Road
  { -340.0f, 795.0f, 26.0f, 0, MANEUVER_LEFT,         "Ghole Road" },
  // 7: Joining Fergusson College (FC) Road Southbound
  { -445.0f, 835.0f, 32.0f, 0, MANEUVER_STRAIGHT,     "FC Road" },
  // 8: FC Road past Fergusson College Gate
  { -485.0f, 990.0f, 35.0f, 0, MANEUVER_STRAIGHT,     "FC Road" },
  // 9: Goodluck Chowk (Gokhale Chowk)
  { -515.0f, 1140.0f, 20.0f, 1, MANEUVER_SLIGHT_LEFT, "Goodluck Chowk" },
  // 10: Deccan Gymkhana / Bhandarkar Rd approach
  { -475.0f, 1290.0f, 26.0f, 0, MANEUVER_LEFT,        "Deccan Rd" },
  // 11: Deccan Corner (Garware Bridge / Sambhaji Park)
  { -380.0f, 1410.0f, 18.0f, 1, MANEUVER_ARRIVE,      "Deccan Gymkhana" }
};
static const uint8_t ROUTE_COUNT = sizeof(ROUTE_PTS) / sizeof(ROUTE_PTS[0]);

// ---------- BACKGROUND ROADS & ARTERIES ----------
// Ganeshkhind Road (North-West to Shivajinagar)
static const Vec2 RD_GANESHKHIND[] = {
  {-480.0f, -280.0f}, {-220.0f, -130.0f}, {0.0f, 0.0f}, {220.0f, 110.0f}
};
// Shivajinagar Station / Wakdewadi Road
static const Vec2 RD_STATION[] = {
  {0.0f, 0.0f}, {160.0f, -160.0f}, {310.0f, -260.0f}
};
// JM Road full extension (North -> South-West)
static const Vec2 RD_JM_FULL[] = {
  {40.0f, -140.0f}, {0.0f, 0.0f}, {-45.0f, 110.0f}, {-85.0f, 260.0f},
  {-120.0f, 430.0f}, {-155.0f, 610.0f}, {-195.0f, 760.0f},
  {-260.0f, 1020.0f}, {-320.0f, 1260.0f}, {-380.0f, 1410.0f}
};
// FC Road full extension
static const Vec2 RD_FC_FULL[] = {
  {-380.0f, 350.0f}, {-415.0f, 610.0f}, {-445.0f, 835.0f},
  {-485.0f, 990.0f}, {-515.0f, 1140.0f}, {-545.0f, 1360.0f}
};
// Senapati Bapat (SB) Road (West parallel)
static const Vec2 RD_SB[] = {
  {-780.0f, 100.0f}, {-790.0f, 520.0f}, {-810.0f, 950.0f}, {-830.0f, 1380.0f}
};
// Ghole Road (East-West connector)
static const Vec2 RD_GHOLE[] = {
  {-790.0f, 690.0f}, {-445.0f, 835.0f}, {-340.0f, 795.0f}, {-195.0f, 760.0f}, {40.0f, 710.0f}
};
// Apte Road (between JM and FC)
static const Vec2 RD_APTE[] = {
  {-290.0f, 520.0f}, {-315.0f, 785.0f}, {-345.0f, 1060.0f}, {-380.0f, 1280.0f}
};
// Bhandarkar Road & Law College Road
static const Vec2 RD_BHANDARKAR[] = {
  {-820.0f, 1180.0f}, {-515.0f, 1140.0f}, {-475.0f, 1290.0f}, {-380.0f, 1410.0f}
};
// Karve Road (South-West from Deccan)
static const Vec2 RD_KARVE[] = {
  {-850.0f, 1680.0f}, {-600.0f, 1530.0f}, {-380.0f, 1410.0f}, {-140.0f, 1450.0f}, {180.0f, 1490.0f}
};
// Tilak Road / Kelkar Road (East across Mutha river)
static const Vec2 RD_TILAK[] = {
  {-380.0f, 1410.0f}, {-210.0f, 1560.0f}, {80.0f, 1690.0f}
};
// Modern College Road
static const Vec2 RD_MODERN[] = {
  {-410.0f, 290.0f}, {-85.0f, 260.0f}, {160.0f, 240.0f}
};
// Jangli Maharaj Cross Lane
static const Vec2 RD_CROSS1[] = {
  {-415.0f, 520.0f}, {-120.0f, 430.0f}, {120.0f, 410.0f}
};
// Prabhat Road
static const Vec2 RD_PRABHAT[] = {
  {-780.0f, 1340.0f}, {-545.0f, 1360.0f}, {-475.0f, 1290.0f}
};

static const RoadSegment ROADS[] = {
  { RD_GANESHKHIND, 4, 3, true  },
  { RD_STATION,     3, 2, false },
  { RD_JM_FULL,    10, 3, true  },
  { RD_FC_FULL,     6, 3, true  },
  { RD_SB,          4, 3, true  },
  { RD_GHOLE,       5, 2, false },
  { RD_APTE,        4, 1, false },
  { RD_BHANDARKAR,  4, 2, false },
  { RD_KARVE,       5, 3, true  },
  { RD_TILAK,       3, 2, false },
  { RD_MODERN,      3, 1, false },
  { RD_CROSS1,      3, 1, false },
  { RD_PRABHAT,     3, 1, false }
};
static const uint8_t ROAD_COUNT = sizeof(ROADS) / sizeof(ROADS[0]);

// ---------- PARKS, WATER & LANDMARKS ----------
// Mutha River (flows NE along east side of Shivajinagar & Deccan)
static const Vec2 POLY_RIVER[] = {
  { 180.0f, -260.0f }, { 260.0f, -260.0f },
  { 170.0f,  260.0f }, {  90.0f,  720.0f },
  {  20.0f, 1220.0f }, { -90.0f, 1680.0f },
  {-210.0f, 1680.0f }, {-100.0f, 1200.0f },
  { -10.0f,  700.0f }, {  80.0f,  250.0f }
};
// Sambhaji Park (between JM Rd & Mutha River near Bal Gandharva / Deccan)
static const Vec2 POLY_SAMBHAJI_PARK[] = {
  {-260.0f, 1080.0f}, {-110.0f, 1060.0f}, {-95.0f, 1260.0f}, {-245.0f, 1280.0f}
};
// Fergusson College Hill / Green Campus
static const Vec2 POLY_FC_HILL[] = {
  {-740.0f, 760.0f}, {-500.0f, 760.0f}, {-520.0f, 1040.0f}, {-760.0f, 1040.0f}
};
// Chhatrapati Sambhaji / Bal Gandharva Garden
static const Vec2 POLY_BALGANDHARVA_PK[] = {
  {-130.0f, 620.0f}, {-30.0f, 610.0f}, {-35.0f, 730.0f}, {-135.0f, 740.0f}
};
// Kamala Nehru Park (West of Bhandarkar Rd)
static const Vec2 POLY_KAMALA_PK[] = {
  {-720.0f, 1190.0f}, {-580.0f, 1180.0f}, {-585.0f, 1310.0f}, {-725.0f, 1320.0f}
};
// Shivajinagar / Modern College Ground
static const Vec2 POLY_MODERN_GROUND[] = {
  {-260.0f, 130.0f}, {-120.0f, 120.0f}, {-135.0f, 240.0f}, {-270.0f, 245.0f}
};

// Notable Landmarks (small building footprints)
static const Vec2 BLDG_SANCHETI[] = {
  {25.0f, 20.0f}, {80.0f, 20.0f}, {80.0f, 70.0f}, {25.0f, 70.0f}
};
static const Vec2 BLDG_BALGANDHARVA[] = {
  {-145.0f, 550.0f}, {-75.0f, 550.0f}, {-75.0f, 605.0f}, {-145.0f, 605.0f}
};
static const Vec2 BLDG_GOODLUCK[] = {
  {-575.0f, 1110.0f}, {-530.0f, 1110.0f}, {-530.0f, 1155.0f}, {-575.0f, 1155.0f}
};
static const Vec2 BLDG_DECCAN_BUS[] = {
  {-355.0f, 1340.0f}, {-295.0f, 1340.0f}, {-295.0f, 1395.0f}, {-355.0f, 1395.0f}
};

static const PolyArea AREAS[] = {
  { POLY_RIVER,           10, 1 },
  { POLY_SAMBHAJI_PARK,    4, 0 },
  { POLY_FC_HILL,          4, 0 },
  { POLY_BALGANDHARVA_PK,  4, 0 },
  { POLY_KAMALA_PK,        4, 0 },
  { POLY_MODERN_GROUND,    4, 0 },
  { BLDG_SANCHETI,         4, 2 },
  { BLDG_BALGANDHARVA,     4, 2 },
  { BLDG_GOODLUCK,         4, 2 },
  { BLDG_DECCAN_BUS,       4, 2 }
};
static const uint8_t AREA_COUNT = sizeof(AREAS) / sizeof(AREAS[0]);

// ---------- MAP LABELS ----------
static const MapLabel LABELS[] = {
  {   15.0f,  -45.0f, "SHIVAJINAGAR", 1 },
  {  -40.0f,  310.0f, "JM ROAD",      2 },
  { -100.0f,  580.0f, "BALGANDHARVA", 2 },
  { -630.0f,  890.0f, "FERGUSSON",    2 },
  { -445.0f,  970.0f, "FC ROAD",      2 },
  { -590.0f, 1135.0f, "GOODLUCK",     2 },
  { -195.0f, 1170.0f, "SAMBHAJI PK",  2 },
  {   40.0f,  680.0f, "MUTHA RIVER",  2 },
  { -365.0f, 1455.0f, "DECCAN",       1 }
};
static const uint8_t LABEL_COUNT = sizeof(LABELS) / sizeof(LABELS[0]);
