#include <TFT_eSPI.h>
#include <SPI.h> // Required for TFT_eSPI (sometimes implicitly included, but good practice)

// Invoke custom library (should be configured in User_Setup.h for ESP32 and display type)
TFT_eSPI tft = TFT_eSPI(); 

// --- Helper to convert 24-bit HEX to 16-bit 565 color format ---
// TFT_eSPI color565() is normally used for R, G, B components (0-255).
// This custom hexTo565 directly converts a 24-bit hex (0xRRGGBB) to 16-bit 565.
uint16_t hexTo565(uint32_t hexColor) {
  uint8_t r = (hexColor >> 16) & 0xFF;
  uint8_t g = (hexColor >> 8) & 0xFF;
  uint8_t b = hexColor & 0xFF;
  return tft.color565(r, g, b); // Use TFT_eSPI's internal conversion for accuracy
}

// --- Color Definitions (converted to 16-bit 565) ---
#define BG_COLOR_565                hexTo565(0x0F1A2A) // Azul Oscuro casi Negro
#define BORDER_COLOR_565            hexTo565(0x2A3B4D) // Gris Azulado Oscuro

#define HEADER_BG_COLOR_565         hexTo565(0x3E5C76) // Azul-Gris Medio
#define HEADER_TEXT_COLOR_565       hexTo565(0xE0FBFC) // Cian Claro
#define COLUMN_HEADER_COLOR_565     hexTo565(0x9CAEB7) // Gris Claro Desaturado

#define SCORE_TEXT_COLOR_565        hexTo565(0xF0F0F0) // Blanco Puro

#define TEAM1_COLOR_565             hexTo565(0xA3FF9B) // Verde Vibrante
#define TEAM2_COLOR_565             hexTo565(0xFFD066) // Naranja/Dorado Vibrante
#define TEAM0_COLOR_565             hexTo565(0x889AA0) // Gris Muteado

#define HP_EMPTY_COLOR_565          hexTo565(0x444444) // Gris Oscuro
#define HP_HIGH_COLOR_555           hexTo565(0x00FF00) // Verde Lima
#define HP_MID_COLOR_565            hexTo565(0xFFFF00) // Amarillo Brillante
#define HP_LOW_COLOR_565            hexTo565(0xFF4444) // Rojo Suave

#define STATUS_DEAD_COLOR_565       hexTo565(0xD00000) // Rojo Intenso
#define STATUS_RESPAWN_COLOR_565    hexTo565(0xFF8000) // Naranja Brillante
#define STATUS_DISCONNECTED_COLOR_565 hexTo565(0x7A7A7A) // Gris Medio

// --- Player Data Structure ---
struct Player {
  int id;
  String name;
  int score;
  int health;
  int max_health;
  String status;
  int team;
  // Other fields from JSON (pos, dir, weapon_id) are not used in this UI directly,
  // so they are omitted to keep the struct concise for the current task.
};

// --- Player Data (Hardcoded from JSON) ---
Player players[] = {
  {0, "PlayerAlpha", 1500, 95, 100, "active", 1},
  {1, "PlayerBeta", 1200, 70, 100, "active", 2},
  {2, "PlayerGamma", 800, 0, 100, "dead", 1},
  {3, "PlayerDelta", 2500, 100, 100, "active", 2},
  {4, "PlayerEpsilon", 500, 50, 100, "respawning", 1},
  {5, "PlayerZeta", 1800, 80, 100, "active", 2},
  {6, "PlayerEta", 0, 0, 100, "disconnected", 0},
  {7, "PlayerTheta", 1000, 60, 100, "active", 1},
  {8, "PlayerIota", 1100, 100, 100, "active", 2},
  {9, "PlayerKappa", 750, 25, 100, "active", 1}
};
const int NUM_PLAYERS = sizeof(players) / sizeof(players[0]);

// --- Function Prototypes ---
void sortPlayersByScore(Player arr[], int n);
void drawPlayerList();

// --- Setup Function ---
void setup() {
  tft.init();
  tft.setRotation(1); // Set to landscape mode (adjust as per your display mounting)
  tft.fillScreen(BG_COLOR_565); // Fill the entire screen with the background color

  // Optional: Serial for debugging on ESP32
  // Serial.begin(115200); 

  sortPlayersByScore(players, NUM_PLAYERS); // Sort players once on startup
}

// --- Loop Function ---
void loop() {
  drawPlayerList(); // Draw the UI
  delay(5000);      // Update every 5 seconds (for demonstration)
                    // In a real application, redraw on data change or user input
}

// --- Bubble Sort (simple for small N) for Player Scores (descending) ---
void sortPlayersByScore(Player arr[], int n) {
  for (int i = 0; i < n - 1; i++) {
    for (int j = 0; j < n - i - 1; j++) {
      if (arr[j].score < arr[j + 1].score) {
        // Swap players
        Player temp = arr[j];
        arr[j] = arr[j + 1];
        arr[j + 1] = temp;
      }
    }
  }
}

// --- Draw Player List UI ---
void drawPlayerList() {
  // Clear the screen or just the content area before redrawing
  tft.fillScreen(BG_COLOR_565); 

  int x_padding = 5;       // Left/Right padding for elements
  int y_start = 5;         // Starting Y position for the UI content
  int row_height = 20;     // Height allocated for each player row

  int current_y = y_start;

  // --- Header Section ---
  tft.fillRect(0, current_y, tft.width(), row_height + 5, HEADER_BG_COLOR_565); // Header background bar
  tft.setTextColor(HEADER_TEXT_COLOR_565);
  tft.setTextSize(2); // Larger text for the main header
  tft.setTextDatum(MC_DATUM); // Middle-Center alignment for header text
  tft.drawString("PLAYERS ROSTER", tft.width() / 2, current_y + (row_height + 5) / 2);
  current_y += row_height + 10; // Move Y down, with extra space after header

  // --- Column Headers Section ---
  tft.fillRect(0, current_y, tft.width(), row_height, BORDER_COLOR_565); // Subtle separator background for column headers
  tft.setTextColor(COLUMN_HEADER_COLOR_565);
  tft.setTextSize(1); // Smaller text for column headers
  tft.setTextDatum(TL_DATUM); // Top-Left alignment for column header text

  // Define X positions for columns - adjusted for screen width and readability
  int name_col_x = x_padding;
  int pts_col_x = name_col_x + 90;   // Score column starts after Name
  int hp_col_x = pts_col_x + 60;     // HP column starts after Score
  int status_col_x = hp_col_x + 60;  // Status column starts after HP

  tft.drawString("NOMBRE", name_col_x, current_y + 4);
  tft.drawString("PTS", pts_col_x, current_y + 4);
  tft.drawString("HP", hp_col_x, current_y + 4);
  tft.drawString("ESTADO", status_col_x, current_y + 4);
  current_y += row_height + 5; // Move Y down, with space after column headers

  // --- Player List Section ---
  tft.setTextSize(1); // Reset text size for player data
  tft.setTextDatum(TL_DATUM); // Reset text alignment

  // Calculate how many players can fit on screen (approximate for 4" TFT)
  // The UI design suggested 5-7 rows comfortably. We'll display 6 rows.
  int max_players_to_display = 6;
  if (NUM_PLAYERS < max_players_to_display) {
    max_players_to_display = NUM_PLAYERS; // Display fewer if less players are available
  }

  for (int i = 0; i < max_players_to_display; i++) {
    Player p = players[i];

    // 1. Player Name
    uint16_t name_display_color = TEAM0_COLOR_565; // Default for team 0 (disconnected)
    if (p.team == 1) {
      name_display_color = TEAM1_COLOR_565;
    } else if (p.team == 2) {
      name_display_color = TEAM2_COLOR_565;
    }
    tft.setTextColor(name_display_color);

    String displayName = p.name;
    // Truncate name if too long (max 12 characters, including "...")
    if (displayName.length() > 12) {
      displayName = displayName.substring(0, 9) + "..."; // 9 chars + "..." = 12 total characters
    }
    tft.drawString(displayName, name_col_x, current_y + 4);

    // 2. Score
    tft.setTextColor(SCORE_TEXT_COLOR_565);
    tft.drawString(String(p.score), pts_col_x, current_y + 4);

    // 3. Health Bar
    int hp_bar_total_segments = 5;
    int hp_segment_width = 8; // Width of each visual segment in pixels
    int hp_segment_gap = 1;   // Gap between segments for visual separation
    int hp_bar_draw_x = hp_col_x;
    int hp_bar_draw_y = current_y + 5;
    int hp_bar_draw_height = 10;

    int health_percent = (p.health * 100) / p.max_health;
    int segments_to_fill = 0;
    uint16_t filled_segment_color = HP_EMPTY_COLOR_565; // Placeholder, will be set based on health range

    if (p.health == 0) {
      segments_to_fill = 0; // No segments filled
    } else if (health_percent > 80) { // 81-100%
      segments_to_fill = 5;
      filled_segment_color = HP_HIGH_COLOR_555;
    } else if (health_percent > 60) { // 61-80%
      segments_to_fill = 4;
      filled_segment_color = HP_MID_COLOR_565;
    } else if (health_percent > 40) { // 41-60%
      segments_to_fill = 3;
      filled_segment_color = HP_MID_COLOR_565;
    } else if (health_percent > 20) { // 21-40%
      segments_to_fill = 2;
      filled_segment_color = HP_LOW_COLOR_565;
    } else if (health_percent > 0) { // 1-20%
      segments_to_fill = 1;
      filled_segment_color = HP_LOW_COLOR_565;
    }
    
    // Draw health bar segments
    for (int s = 0; s < hp_bar_total_segments; s++) {
      uint16_t segment_display_color;
      if (s < segments_to_fill) {
        segment_display_color = filled_segment_color;
      } else {
        segment_display_color = HP_EMPTY_COLOR_565; // Draw empty segments with gray
      }
      tft.fillRect(hp_bar_draw_x + (s * (hp_segment_width + hp_segment_gap)), 
                   hp_bar_draw_y, 
                   hp_segment_width, 
                   hp_bar_draw_height, 
                   segment_display_color);
    }
    
    // Special visual for 0 health: "-----" text inside the bar area
    if (p.health == 0) {
      tft.setTextColor(COLUMN_HEADER_COLOR_565); // Neutral color for the text
      tft.setTextDatum(MC_DATUM); // Center text within the bar region
      tft.drawString("-----", hp_bar_draw_x + (hp_bar_total_segments * (hp_segment_width + hp_segment_gap) - hp_segment_gap) / 2, 
                               hp_bar_draw_y + hp_bar_draw_height / 2);
      tft.setTextDatum(TL_DATUM); // Reset datum
    }

    // 4. Status
    String status_text_short = "";
    uint16_t status_display_color = name_display_color; // Default to player's team color

    if (p.status == "active" && p.health > 0) {
      status_text_short = "ACT";
      // Color remains player's team color
    } else if (p.status == "dead" || p.health == 0) {
      status_text_short = "DEAD";
      status_display_color = STATUS_DEAD_COLOR_565;
    } else if (p.status == "respawning") {
      status_text_short = "RSP";
      status_display_color = STATUS_RESPAWN_COLOR_565;
    } else if (p.status == "disconnected") {
      status_text_short = "DC";
      status_display_color = STATUS_DISCONNECTED_COLOR_565;
    }
    
    tft.setTextColor(status_display_color);
    tft.drawString(status_text_short, status_col_x, current_y + 4);

    current_y += row_height; // Move to the next row
  }

  // --- Scroll Indicators/Footer ---
  current_y += 10; // Add some vertical spacing before the footer
  tft.fillRect(0, current_y, tft.width(), row_height + 5, BORDER_COLOR_565); // Footer background bar
  tft.setTextColor(COLUMN_HEADER_COLOR_565); // Neutral color for scroll indicators
  tft.setTextDatum(MC_DATUM); // Middle-Center alignment for indicators

  // Place scroll indicators (simple text placeholders)
  tft.drawString("^", tft.width() / 4, current_y + (row_height + 5) / 2); // Up arrow
  tft.drawString("v", tft.width() * 3 / 4, current_y + (row_height + 5) / 2); // Down arrow
  
  tft.setTextDatum(TL_DATUM); // Reset text alignment for future drawings
}
