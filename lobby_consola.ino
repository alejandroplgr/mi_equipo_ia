#include <TFT_eSPI.h>
#include <SPI.h>
#include <ArduinoJson.h>
#include <vector>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>

// TFT_eSPI object
TFT_eSPI tft = TFT_eSPI();

// Define Colors (16-bit)
#define BG_GENERAL_INTERFACE  tft.color565(0x1A, 0x1A, 0x2E)
#define TEXT_PRINCIPAL        tft.color565(0xE0, 0xE0, 0xE0)
#define TEXT_SECUNDARIO_INACTIVO tft.color565(0x80, 0x80, 0x80)
#define HEADER_TEAM_RED       tft.color565(0xB0, 0x30, 0x60)
#define HEADER_TEAM_BLUE      tft.color565(0x41, 0x69, 0xE1)
#define ROW_PLAYER_ODD_BG     tft.color565(0x2C, 0x2C, 0x4A)
#define ROW_PLAYER_EVEN_BG    tft.color565(0x3A, 0x3A, 0x5A)
#define STATUS_ACTIVE         tft.color565(0x32, 0xCD, 0x32)
#define STATUS_DISCONNECTED   tft.color565(0xDC, 0x14, 0x3C)
#define STATUS_WAITING_RESPAWN tft.color565(0xFF, 0xD7, 0x00)
#define STATUS_ELIMINATED     tft.color565(0xDC, 0x14, 0x3C)
#define TEXT_HEADER_TEAM      tft.color565(0xFF, 0xFF, 0xFF)

// Screen dimensions (ESP32-S3 default for 4 inch TFT is 480x320)
const int SCREEN_WIDTH = 480;
const int SCREEN_HEIGHT = 320;

// Layout dimensions
const int HEADER_GLOBAL_HEIGHT = 30;
const int TEAM_HEADER_HEIGHT = 25;
const int PLAYER_ROW_HEIGHT = 44;

// Player data structure
struct Player {
  String id;
  String name;
  String status;
  int score;
  int health;
  String team;
  bool is_connected;
};

std::vector<Player> players; // Global vector to store parsed players

// JSON data (from prompt, using raw string literal R"()")
const char* json_data = R"({"game_state": {"players": [{"id": "p001","name": "PlayerOne","status": "active","score": 1250,"health": 100,"position": {"x": 10,"y": 15,"z": 0},"team": "red","equipped_items": ["sword_of_light", "shield_of_aegis"],"inventory": ["healing_potion_minor", "mana_potion"],"last_action_timestamp": 1678886400,"is_connected": true},{"id": "p002","name": "PlayerTwo","status": "active","score": 1800,"health": 90,"position": {"x": 25,"y": 30,"z": 0},"team": "blue","equipped_items": ["bow_of_forest", "quiver_of_arrows"],"inventory": ["explosive_arrow", "speed_boost_potion"],"last_action_timestamp": 1678886415,"is_connected": true},{"id": "p003","name": "PlayerThree","status": "disconnected","score": 700,"health": 0,"position": {"x": 0,"y": 0,"z": 0},"team": "red","equipped_items": [],"inventory": [],"last_action_timestamp": 1678886300,"is_connected": false},{"id": "p004","name": "PlayerFour","status": "waiting_respawn","score": 950,"health": 0,"position": {"x": 50,"y": 50,"z": 0},"team": "blue","equipped_items": [],"inventory": ["revive_token"],"last_action_timestamp": 1678886380,"is_connected": true},{"id": "p005","name": "PlayerFive","status": "active","score": 2100,"health": 75,"position": {"x": 40,"y": 10,"z": 0},"team": "red","equipped_items": ["battle_axe", "heavy_armor"],"inventory": ["strength_elixir"],"last_action_timestamp": 1678886420,"is_connected": true},{"id": "p006","name": "PlayerSix","status": "eliminated","score": 400,"health": 0,"position": {"x": 100,"y": 100,"z": 0},"team": "blue","equipped_items": [],"inventory": [],"last_action_timestamp": 1678886350,"is_connected": true},{"id": "p007","name": "PlayerSeven","status": "active","score": 1500,"health": 100,"position": {"x": 12,"y": 28,"z": 0},"team": "red","equipped_items": ["magic_staff", "wisdom_tome"],"inventory": ["fire_spell_scroll", "teleport_orb"],"last_action_timestamp": 1678886430,"is_connected": true},{"id": "p008","name": "PlayerEight","status": "active","score": 1000,"health": 80,"position": {"x": 35,"y": 5,"z": 0},"team": "blue","equipped_items": ["dagger_of_stealth"],"inventory": ["smoke_bomb", "invisibility_cloak"],"last_action_timestamp": 1678886440,"is_connected": true},{"id": "p009","name": "PlayerNine","status": "active","score": 1700,"health": 95,"position": {"x": 60,"y": 70,"z": 0},"team": "red","equipped_items": ["shield_wall"],"inventory": ["healing_potion_major"],"last_action_timestamp": 1678886450,"is_connected": true},{"id": "p010","name": "PlayerTen","status": "active","score": 1300,"health": 100,"position": {"x": 85,"y": 20,"z": 0},"team": "blue","equipped_items": ["greatsword"],"inventory": ["berserk_elixir"],"last_action_timestamp": 1678886460,"is_connected": true},{"id": "p011","name": "PlayerEleven","status": "eliminated","score": 600,"health": 0,"position": {"x": 110,"y": 110,"z": 0},"team": "red","equipped_items": [],"inventory": [],"last_action_timestamp": 1678886390,"is_connected": true},{"id": "p012","name": "PlayerTwelve","status": "active","score": 2000,"health": 100,"position": {"x": 5,"y": 90,"z": 0},"team": "blue","equipped_items": ["legendary_staff", "ancient_ring"],"inventory": ["ultimate_spell_scroll"],"last_action_timestamp": 1678886470,"is_connected": true}]})";

// Function to parse JSON data
void parsePlayers(const char* json) {
  // Use a fixed-size buffer if memory is critical, or DynamicJsonDocument.
  // Estimating capacity: JSON_OBJECT_SIZE(1) for game_state,
  // JSON_OBJECT_SIZE(1) for players, JSON_ARRAY_SIZE(12) for array,
  // 12 * JSON_OBJECT_SIZE(fields_per_player)
  // Plus some extra for strings.
  const size_t capacity = JSON_OBJECT_SIZE(1) +
                          JSON_OBJECT_SIZE(1) +
                          JSON_ARRAY_SIZE(12) +
                          12 * (JSON_OBJECT_SIZE(7) + // Approx 7 fields per player we care about
                                2 * JSON_ARRAY_SIZE(2) + // for equipped_items, inventory (max 2 items)
                                3 * JSON_OBJECT_SIZE(1) + // for position
                                120 // A generous estimate for string data
                               );
  DynamicJsonDocument doc(capacity);

  DeserializationError error = deserializeJson(doc, json);

  if (error) {
    // In an embedded system, you might want to display this on the screen
    // or log it over serial for debugging.
    Serial.print(F("deserializeJson() failed: "));
    Serial.println(error.f_str());
    return;
  }

  JsonArray playersArray = doc["game_state"]["players"].as<JsonArray>();

  for (JsonObject playerJson : playersArray) {
    Player p;
    p.id = playerJson["id"].as<String>();
    p.name = playerJson["name"].as<String>();
    p.status = playerJson["status"].as<String>();
    p.score = playerJson["score"].as<int>();
    p.health = playerJson["health"].as<int>();
    p.team = playerJson["team"].as<String>();
    p.is_connected = playerJson["is_connected"].as<bool>();
    players.push_back(p);
  }
}

// Function to draw the global header
void drawGlobalHeader() {
  tft.fillRect(0, 0, SCREEN_WIDTH, HEADER_GLOBAL_HEIGHT, BG_GENERAL_INTERFACE);
  tft.setTextDatum(MC_DATUM); // Middle-Centre
  tft.setTextColor(TEXT_PRINCIPAL);
  tft.setFreeFont(&FreeSansBold12pt7b); // Approx 18px high
  tft.drawString("MARCADOR GENERAL", SCREEN_WIDTH / 2, HEADER_GLOBAL_HEIGHT / 2);
}

// Function to draw a team header
void drawTeamHeader(const char* teamName, int x, int y, uint16_t bgColor) {
  tft.fillRect(x, y, SCREEN_WIDTH / 2, TEAM_HEADER_HEIGHT, bgColor);
  tft.setTextDatum(MC_DATUM); // Middle-Centre
  tft.setTextColor(TEXT_HEADER_TEAM);
  tft.setFreeFont(&FreeSans9pt7b); // Approx 14px high
  tft.drawString(teamName, x + (SCREEN_WIDTH / 4), y + (TEAM_HEADER_HEIGHT / 2));
}

// Function to draw a single player row
void drawPlayerRow(const Player& player, int xOffset, int yOffset, int rowNum) {
  uint16_t rowBgColor = (rowNum % 2 != 0) ? ROW_PLAYER_ODD_BG : ROW_PLAYER_EVEN_BG;
  tft.fillRect(xOffset, yOffset, SCREEN_WIDTH / 2, PLAYER_ROW_HEIGHT, rowBgColor);

  // Player Name
  String playerName = player.name;
  uint16_t nameTextColor = (player.status == "active" || player.status == "waiting_respawn") ? TEXT_PRINCIPAL : TEXT_SECUNDARIO_INACTIVO;
  tft.setTextColor(nameTextColor);
  tft.setTextDatum(ML_DATUM); // Middle-Left
  tft.setFreeFont(&FreeSansBold9pt7b); // Approx 16px high

  // Truncate player name if too long
  int maxNameWidth = 150; // Max width for player name
  String display_name = playerName;
  int currentTextWidth = tft.textWidth(display_name);

  // Check if truncation is needed and apply
  if (currentTextWidth > maxNameWidth) {
    int charCount = display_name.length();
    while (currentTextWidth > (maxNameWidth - tft.textWidth("...")) && charCount > 0) {
      charCount--;
      display_name = playerName.substring(0, charCount);
      currentTextWidth = tft.textWidth(display_name);
    }
    display_name += "...";
  }

  tft.drawString(display_name, xOffset + 5, yOffset + (PLAYER_ROW_HEIGHT / 2));

  // Status Indicator (Circle)
  uint16_t statusColor;
  if (player.status == "active") {
    statusColor = STATUS_ACTIVE;
  } else if (player.status == "disconnected" || player.status == "eliminated") {
    statusColor = STATUS_DISCONNECTED;
  } else if (player.status == "waiting_respawn") {
    statusColor = STATUS_WAITING_RESPAWN;
  } else {
    statusColor = TEXT_SECUNDARIO_INACTIVO; // Default if unknown status
  }
  // Calculate status circle X position based on truncated name's width
  int statusCircleX = xOffset + 5 + tft.textWidth(display_name) + 5; // 5px right of name
  int statusCircleY = yOffset + (PLAYER_ROW_HEIGHT / 2);
  tft.fillCircle(statusCircleX, statusCircleY, 4, statusColor); // 8px diameter -> 4px radius

  // Score
  tft.setTextColor(TEXT_PRINCIPAL);
  tft.setTextDatum(MR_DATUM); // Middle-Right
  tft.setFreeFont(&FreeSans9pt7b); // Approx 14px high
  tft.drawString(String(player.score), xOffset + (SCREEN_WIDTH / 2) - 5, yOffset + (PLAYER_ROW_HEIGHT / 2));
}

void setup() {
  Serial.begin(115200);
  tft.init();
  tft.setRotation(1); // Landscape mode (480x320)

  // Clear background
  tft.fillScreen(BG_GENERAL_INTERFACE);

  parsePlayers(json_data);

  // Draw Global Header
  drawGlobalHeader();

  // Draw Team Headers
  int teamContentY = HEADER_GLOBAL_HEIGHT;
  drawTeamHeader("EQUIPO ROJO", 0, teamContentY, HEADER_TEAM_RED);
  drawTeamHeader("EQUIPO AZUL", SCREEN_WIDTH / 2, teamContentY, HEADER_TEAM_BLUE);

  // Draw Player Rows
  int redPlayerCount = 0;
  int bluePlayerCount = 0;
  int redPlayerStartY = HEADER_GLOBAL_HEIGHT + TEAM_HEADER_HEIGHT;
  int bluePlayerStartY = HEADER_GLOBAL_HEIGHT + TEAM_HEADER_HEIGHT;

  for (const auto& player : players) {
    if (player.team == "red") {
      drawPlayerRow(player, 0, redPlayerStartY + (redPlayerCount * PLAYER_ROW_HEIGHT), redPlayerCount + 1);
      redPlayerCount++;
    } else if (player.team == "blue") {
      drawPlayerRow(player, SCREEN_WIDTH / 2, bluePlayerStartY + (bluePlayerCount * PLAYER_ROW_HEIGHT), bluePlayerCount + 1);
      bluePlayerCount++;
    }
  }
}

void loop() {
  // Nothing to do in loop for a static display in this initial version.
  // Future updates could re-parse JSON and redraw changed elements here.
}
