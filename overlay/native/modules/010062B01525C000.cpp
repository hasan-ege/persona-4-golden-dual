// SPDX-License-Identifier: GPL-3.0-or-later
// Persona 4 Golden companion (update v0.2.0). It reads the game; what it shows itself, the
// load plan's hooks stop drawing on the top screen (Hide). Affinities stay "?" until the player has discovered them in the game.
#include "p4g_reader.h"
#include "p4g_art.h"
#include "core/mods/dsmod_module_extensions.h"
#include <utility>

namespace {
using namespace p4g;
constexpr char Build[] = "66B2B6D53549A6364A43F69E282E3882F4D7028E000000000000000000000000";
constexpr u64 Title = UINT64_C(0x010062B01525C000);
enum Page { Wait, Home, Forecast, Personas, Fight, Choose, Map, Title_, Start, Film, Loading, Camp, Talking, Idle, Calendar, AllOut, Falling, Result, Saves, Velvet, Cards, Camping, Town, Learn, Trading }; // the manifest's page order, Trading and on: the shops by kind
constexpr int ForecastDays = 14;
enum Hidden : u32 { HideDate = 1, HidePlace = 2, HideMap = 4, HideCommands = 8, HideChoice = 16, HideTitle = 32, HideCamp = 64, HideTalk = 128, HideShop = 256, HideSaves = 512, HideTown = 1024, HideVelvet = 2048, HideSystem = 4096 }; // bits tested by the load plan's hooks

// Sprites of the game's menu sheet (c_main01x2.spr).
int WeatherIcon(int w) { static constexpr int icon[8]{260, 262, 261, 264, 261, 263, 263, 258}; return icon[w]; }
const char* WeatherName(int w) {
    static constexpr const char* name[8]{"Sunny", "Rain", "Cloudy", "Snow", "Fog", "Storm", "Storm", "Thunder"};
    return name[w];
}
int SkillIcon(int element) {
    static constexpr int icon[8]{67, 68, 69, 70, 71, 72, 73, 74};
    return element >= 0 && element < 8 ? icon[element] : element == 255 ? 78 : 75; // passive, else support
}
// shortcut: weekday public holidays read "Afternoon" where the game says "Daytime"; use the
// game's holiday table if that bothers anyone.
int SlotSprite(int slot, bool sunday) {
    static constexpr int sprite[7]{209, 208, 211, 210, 213, 212, 212};
    return slot == 3 && sunday ? 214 : sprite[slot];
}
std::string Digits(std::string_view text, int zero, int comma) {
    std::string out;
    for (char c : text) out += (out.empty() ? "" : ".") + std::to_string(c == '/' ? 237 : c == ',' ? comma : zero + (c - '0'));
    return out;
}
std::string Two(int n) { return {char('0' + n / 10 % 10), char('0' + n % 10)}; }

struct Module {
    EdenDsmodHostApi host;
    const EdenDsmodHostApi font_host; // the create-time copy the font is read through
    p4g_art::Library art;
    Reader reader;
    struct Output { std::string key, text; int64_t value{}; bool is_text{}; };
    std::vector<Output> last; // outputs last until the next publish, so they are repeated every sample
    unsigned ticks{}, failures{};
    EdenDsmodHostExtensions ext{};
    int page{Home}, picked{-1}; // picked: Persona row, -1 = the one in use
    Spoils spoils;             // what the last battle brought, kept while the game adds it up
    int view{Wait};             // the page the last Build() filled
    std::vector<Ally> friends;
    bool misread{}; // the menus could not be read: they stay the game's
    std::vector<Enemy> foes;    // battle rows as last built: a tap means the row the player saw
    int usable{}, stock{}, at{-1};
    uint32_t purse{};          // the money, as last read
    Menu menu;
    bool unread{}; // a choice is open that could not be read: the top screen must show it
    Choice choice;
    Drive drive;
    int slotted{-1};           // the saved game pointed at while their list is up
    Shop shop;                 // the one being visited
    Study study;               // the Persona the Velvet Room's list or a won card points at
    int reach{-1}, amount{-1}, tab{-1}; // a tap in it: the row to put the cursor on, the number to buy, the kind of goods to turn to
    unsigned turned_to{};      // when L or R was last pressed for that
    Button once{Button::None}; // a button drawn here: Back, Rush, go on, Skip
    int scene{-1};             // the page for what goes on outside of play, -1 = none
    int waited{};              // samples of loading or black so far
    Fade fade; bool bright{};
    bool plain{};              // the page came without a transition
    std::array<Fade, 2> ahead{}; // the last two readings of the game's fade
    bool held{};               // the page of an answer stays while the screen goes dark
    float cover{};             // how much of this screen is blacked out along with the top one
    bool soft{};               // the calendar is on, or this screen still darkens behind it
    int aged{};                // samples the list of saved games has been in its present state
    Strip strip;               // the order of turns
    Dash dash;                 // the way into a battle
    Spill spill;               // and the results after it
    float past{1};             // how far the title's outlines have run on after the top screen's have gone
    bool left{};               // the title menu has gone behind the game's black
    int entry{};               // the entry it was left by
    int linger{};              // samples left of the loading page, so that it never just flashes
    int gone{};                // samples since the floor went away
    int lost{};                // samples in no known place
    Reader::Stripes stripes, nearly, coming; // the pause menu's
    float raised = 1; // the columns at the foot of the page
    int inner{};      // the page of the pause menu that is open or picked
    Inside inside;    // and what its cursor points at
    int line{}, gap{};         // where its cursor is; samples since it was last seen
    std::vector<Line> lines;   // the menu of the Velvet Room that waits
    Learning learn;   // a skill to forget for a new one
    int quiet{600};            // samples since the last message window closed
    unsigned clock{};
    int shown{-1};             // the page on screen, and the samples since it came up
    unsigned entered{};
    struct When { int day{}, slot{-1}; } today; // as last seen in play
    unsigned turned{};         // when the calendar page went on to the new one
    bool started{};
    Scene stage;
    int unfold{}, folding{}, frame{-1}, ring{-1}; // of the message window: frames since it began to open and to close, its picture and its ring's
    std::map<std::string, int> feet; // how far down each portrait goes
    Face leaving, arriving;  // the portrait the open window has; the one of the next frame
    u64 writing{}; int written{}; // the page whose words show and its frames so far
    Talk talk;                // the page being said (the last one stays for a moment)
    Face face;
    Choice asked;              // the choice on show: it stays while it fades
    int answered{};            // samples since that choice closed
    int fallen{};              // samples since the battle was lost
    bool lost_battle{};
    int rush{};                // how many fight in the All-Out Attack that is on
    unsigned charged{};        // when its cut-in was last seen
    std::vector<int> fighters; // who would
    std::map<u64, float> places; // where the enemies stand, by unit: they run about while they attack
    explicit Module(const EdenDsmodHostApi& h) : host(h), font_host(h), reader(h) {}

    /// Whether a shop's own page is up.
    bool Counter() const { return shown >= Trading; }
    /// How many of the ware at the cursor can be bought or sold at once.
    int Most() const {
        if (size_t(shop.cursor) >= shop.wares.size()) return 1;
        const Ware& w = shop.wares[size_t(shop.cursor)];
        return std::max(1, shop.selling || !w.price ? w.left : std::min(w.left, int(purse / w.price)));
    }
    /// The row of the page a place of the town map stands in: the sixth and on are above the others, as in the game.
    static int Row(int i, int count) { return (8 - count) / 2 + (i > 4 ? i - 5 : i + std::max(0, count - 5)); }
    static bool Rows(Mode m) { return m == Mode::Items || m == Mode::Tactics || m == Mode::Orders; } // shown as one long list
    bool Action(std::string_view action, int64_t arg) {
        ticks = 0;
        const auto walk = [&](Mode mode, int count) {
            if (menu.mode != mode || arg < 0 || arg >= count) return false;
            // A Persona shows what it can do first; a tap on the one shown changes to it.
            drive.Start(mode, menu.all ? menu.cursor : int(arg), mode != Mode::Personas || arg == menu.cursor);
            return true;
        };
        if (action == "town") { // the rows are counted from the top
            for (int i = 0; i < menu.count; ++i) if (menu.mode == Mode::Town && menu.ready && Row(i, menu.count) == arg) { arg = i; return walk(Mode::Town, menu.count); }
            return false;
        }
        if (action == "choice") return walk(Mode::Choice, menu.count);
        if (action == "command") return arg >= 0 && arg < 8 && !(menu.shut >> arg & 1) && walk(Mode::Ring, menu.count); // not what the game refuses
        if (action == "camp") return menu.ready && walk(Mode::Camp, menu.count);
        if (action == "attack") return walk(Mode::Skills, menu.count);
        if (action == "switch") return walk(Mode::Personas, menu.count);
        if (action == "target") return walk(Mode::Target, menu.count);
        if (action == "ally") return walk(Mode::Ally, menu.count);
        if (action == "row" && Rows(menu.mode)) return walk(menu.mode, menu.count);
        if (action == "quest") { if (menu.mode != Mode::Quests || arg < 0 || size_t(arg) >= inside.quests.size()) return false; drive.Start(Mode::Quests, inside.quests[size_t(arg)].row, false); return true; }
        if (action == "forget") { if (menu.mode != Mode::Learn || arg < 0 || arg > 8) return false; drive.Start(Mode::Learn, int(arg), arg == menu.cursor); return true; } // the first tap tells what it does
        if (action == "option") return menu.mode == Mode::System && arg >= 0 && walk(Mode::System, menu.count);
        if (action == "room") return arg >= 0 && size_t(arg) < lines.size() && lines[size_t(arg)].open && menu.ready && walk(Mode::Velvet, menu.count);
        if (action == "slot") return walk(Mode::Slots, menu.count);
        if (action == "back" && shown == Saves) { drive = {}; once = Button::B; return true; }
        if (action == "shop") return walk(Mode::ShopMenu, menu.count);
        if (action == "member") return walk(Mode::ShopWho, menu.count);
        if (action == "ware" && menu.mode == Mode::ShopList && arg >= 0 && arg < menu.count) { // the first tap shows it, the second takes it
            if (arg != menu.cursor) reach = int(arg);
            else if (shop.wares[size_t(arg)].left) once = Button::A;
            return true;
        }
        if (action == "amount" && menu.mode == Mode::ShopCount) { amount = std::clamp(shop.amount + int(arg), 1, Most()); return true; }
        if (action == "tab" && menu.mode == Mode::ShopList && shop.selling && arg >= 0 && arg < 5) { tab = int(arg); return true; }
        if (action == "turn" && menu.mode == Mode::ShopList && !shop.selling && (shop.kind == Shop::Armory || shop.kind == Shop::Tailor)) { once = arg < 0 ? Button::L : Button::R; return true; }
        if (action == "fine" && Counter() && (menu.mode == Mode::ShopCount || shop.step == Shop::Confirm || shop.News())) { once = Button::A; return true; }
        if (action == "back" && Counter() && menu.mode != Mode::None && menu.mode != Mode::Choice) { drive = {}; once = Button::B; return true; }
        if (action == "back" && view == Fight && menu.mode != Mode::None) {
            drive = {};
            once = Button::B;
            return true;
        }
        if (action == "answer" && view == Fight && reader.Asked()) { once = arg ? Button::B : Button::A; return true; }
        if (action == "title") return walk(Mode::Title, 5);
        if (action == "key" && scene >= Title_ && !drive.Active()) {
            static constexpr Button keys[]{Button::A, Button::Y}; // go on, licences
            if (arg < 0 || size_t(arg) >= std::size(keys)) return false;
            once = keys[arg];
            return true;
        }
        if (action == "page" && arg >= Home && arg <= Personas) { page = int(arg); picked = -1; return true; }
        if (action == "persona" && arg >= 0 && arg < 12) { picked = int(arg); return true; }
        return false;
    }
    /// Mailbox: +0 frames left to hide for, +4 what to hide, +16 rows in a column of the battle list
    /// shown here, so that Left and Right change columns. The game counts the frames down, so
    /// its own HUD returns by itself once this screen stops.
    void Hide(u32 what) {
        if (!ext.store_u32 || !ext.mailbox_address) return;
        const bool shown = !host.get_i64 || host.get_i64(host.userdata, "__aux_present", 0);
        ext.store_u32(ext.userdata, 4, what);
        const Mode m = what & HideCommands ? menu.mode : Mode::None;
        ext.store_u32(ext.userdata, 16, m == Mode::Ring || m == Mode::Skills ? 4 : m == Mode::Personas ? stock > 8 ? 6 : 4 : Rows(m) ? 5 : 0);
        ext.store_u32(ext.userdata, 0, shown && what ? 30 : 0);
    }
    /// The moving backdrop. Widgets stand still; only what the game itself moves behind its menus does here.
    void Animate(int now) {
        const auto live = [&](const char* key, int64_t v) { host.publish_i64(host.userdata, key, v); };
        if (now != shown) { shown = now; entered = clock; }
        const unsigned in = clock - entered;
        // Keeps a hidden group of the page sliding: only then is every sample drawn, not every other one. From the page's
        // first moments on, and a little further out than back: it stands still for a frame whenever it arrives.
        live("hz", in >= 4 && (in - 4) % 239 < 120);
        // Positions are whole pixels, so the last quarters are in the picture: slow as they are, the lines move every sample.
        const auto quarters = std::lround(160 * std::sin(clock * 0.022));
        live("sway", (quarters + 400) / 4 - 100);
        host.publish_text(host.userdata, "lines", ("module:p4g:lines/" + std::to_string((quarters + 400) % 4)).c_str());
        live("wave", -std::lround(std::fmod(clock * 0.0205 / 6.2831853, 1.0) * 360 * p4g_art::Zoom)); // the wave in the pause menu's stripe
        // They are down while one page of the pause menu makes way for the next.
        raised += std::clamp((stripes.Over().empty() && !(stripes.move == 2 && stripes.chosen) && stripes.Exit() < 0 ? 1.0f : 0.0f) - raised, -0.12f, 0.04f);
        // Two waves over twelve columns, like an equaliser; each slides up from behind what it stands on.
        const double at = clock / 60.0;
        const bool low = now == Forecast || now == Personas || (now == Fight && menu.mode != Mode::None) || now == Map; // little room there
        for (int i = 0; i < 12; ++i) {
            const double wave = 0.5 + 0.3 * std::sin(at * 1.9 + i * 0.75) + 0.2 * std::sin(at * 3.1 - i * 1.3);
            const auto down = std::lround(37 * (6 - wave * (low ? 3 : 6) * raised));
            const std::string column = "eq." + std::to_string(i);
            live(column.c_str(), down);
            for (int k = 0; k < 7 && down + k * 37 < 259; ++k) live((column + "." + std::to_string(k)).c_str(), 1); // the blocks not behind what it stands on
        }
        // The Velvet Room's ornaments, 6 degrees a second: each moves every third frame, one of them in every frame.
        for (int i = 0; now == Velvet && i < 3; ++i) host.publish_f64(host.userdata, ("turn." + std::to_string(i)).c_str(), (i ? -1 : 1) * std::fmod((clock + i) / 3 * 0.3, 360.0));
        live("eq.behind", now == Fight && menu.mode != Mode::None && menu.mode != Mode::Other); // the commands lie over the lower ones
        live("run.x", 1280 - int64_t(in * 11 % 1600)); // facing left, he runs to the left
        live("run.y", -std::lround(16 * std::abs(std::sin(float(in) * 0.26f))));
    }
    /// Blacks this screen out as the game does the top one, unless something is on show over the black there.
    void Curtain(int now) {
        const auto live = [&](const char* key, int64_t v) { host.publish_i64(host.userdata, key, v); };
        const Fade& f = fade;
        if (spill.edge > 0) cover = spill.edge >= Spill::Ends ? 1.0f : 0.0f; // the results' own way into the black
        // The calendar comes and goes in the middle of the game's darkness: a plain fade of its own, once its many pictures are there.
        if (stage.calendar) soft = true; else if (f.amount <= 0 || cover >= 1) soft = false;
        const float pace = soft ? 0.06f : 0.12f;
        // The list of saved games lies over the game's black, and draws its own way in (ShowSaves) and out.
        const bool list = stage.panel > 0 && stage.panel < 10;
        if (stage.panel == 10) { soft = false; cover = ShutAt(aged); }
        else if (list && stage.panel < 5) cover = 0;
        const bool lit = (stage.calendar && now == Calendar && clock - entered > 24) || stage.movie || list || stage.naming || talk.key || (now == Choose && !held) || (now == Loading && waited && !f.white);
        if (stage.panel != 10) cover += std::clamp((lit ? 0.0f : f.amount) - cover, -pace, pace);
        const double shut = std::sin(cover * 1.5707963);
        const bool flat = (soft || stage.panel || f.shape == Fade::Flat) && cover > 0, wipe = !flat && !soft && f.shape == Fade::Wipe && cover > 0, iris = !flat && !soft && f.shape == Fade::Iris && cover > 0;
        live("fade.white", f.white);
        // Black has a plain rectangle for every step: at half the cost of a tinted picture over the whole page.
        const int64_t level = std::lround(cover * 32);
        const bool steps = !f.white && level < 32;
        live("fade.flat", flat && !steps); live("fade.level", level + (f.white ? 33 : 0));
        if (flat && steps && level > 0) live(("fade.step." + std::to_string(level)).c_str(), 1);
        live("fade.wipe", wipe); live("fade.at", std::lround(1240 * (f.opening ? 1 - shut : shut - 1)));
        // The game's circle around the middle of the top screen, carried on down here: this screen goes dark from its
        // lower edge up before the circle closes there. A line of the game's 544 is 2.264 px here at the Thor's screen sizes.
        const int64_t radius = std::lround((1 - shut) * ((1 - shut) * 400 + 600) * 2.264);
        live("fade.iris", iris); live("fade.size", radius * 1000 / 1200); live("fade.edge", radius);
    }
    bool Turning() const { return stage.title >= 0 && stage.turn > 0 && stage.turn < 1; }
    /// Between the title's two pages: its ground turns from yellow to blue and the outlines of its logo grow out of the top screen into this one.
    void ShowTurn() {
        const auto live = [&](const std::string& key, int64_t v) { host.publish_i64(host.userdata, key.c_str(), v); };
        live("turn.on", Turning()); live("turn.at", std::lround(stage.turn * 20));
        const float turn = stage.turn + (past < 1 ? past : 0);
        const int faint = stage.title == Scene::PressAny ? std::clamp(int(std::lround((1 - stage.turn) * 20)), 0, 4) : 4; // on the way back they would come out of nowhere
        for (int i = 0; i < 6; ++i) {
            const auto p = "ring." + std::to_string(i); const float size = Outline(i, turn);
            live(p + ".on", (Turning() || (stage.turn >= 1 && past < 1)) && faint && size > 2.7f); // smaller ones do not reach this screen
            live(p + ".size", std::lround(size * 2.264f / 5 * 1000)); live(p + ".hue", (stage.hue + i) % 6 * 4 + std::max(0, faint - 1));
        }
    }
    /// The game's way into its list of saved games: black, a yellow disc that grows, then the list.
    void ShowSaves() {
        const auto live = [&](const char* key, int64_t v) { host.publish_i64(host.userdata, key, v); };
        const bool opening = stage.panel && stage.panel < 5;
        const int radius = stage.panel == 2 ? DiscAt(aged - 1) : opening && stage.panel > 2 ? DiscAt(20) : 0;
        live("save.open", opening && radius < 2100); live("save.disc", radius * 1000 / 600);
        if (const int glow = opening && radius >= 2100 ? std::clamp(32 - (aged - 20) * 3, 0, 32) : 0) live(("save.glow." + std::to_string(glow)).c_str(), 1);
        live("save.list", !opening);
    }
    /// The page that a page of the pause menu brings with it or takes away, and what comes next made ready.
    void Turn(int now) {
        const auto live = [&](const std::string& key, int64_t v) { host.publish_i64(host.userdata, key.c_str(), v); };
        const auto text = [&](const std::string& key, const std::string& v) { host.publish_text(host.userdata, key.c_str(), v.c_str()); };
        const bool first = menu.mode == Mode::Camp && menu.ready;
        if (first && menu.cursor >= 0 && menu.cursor < int(menu.entries.size())) inner = menu.entries[size_t(menu.cursor)];
        else if (coming.Entry() >= 0) inner = coming.Entry();
        const std::string over = now == Camp ? std::string{} : stripes.Between() ? Reader::Stripes::Over(Reader::Stripes::In[inner], 0) : stripes.Over();
        live("way.on", !over.empty());
        if (!over.empty()) text("way", over);
        const bool open = stripes.move != 0 || coming.move != 0;
        live("way.near", open);
        if (!open) return;
        const int next = first || stripes.move == 2 || stripes.Entry() >= 0 && !over.empty() ? Reader::Stripes::In[inner] : Reader::Stripes::Out[inner];
        for (int i = 0; i < 20; ++i) text("way." + std::to_string(i), Reader::Stripes::Over(next, i));
        const auto front = art.Ahead(Reader::Stripes::In[inner], stripes.Entry() >= 0 ? stripes.at : 0);
        const bool flying = front.arrow && stripes.Entry() >= 0 && !over.empty();
        live("arrow.x", std::lround(front.way < 0 ? front.x - p4g_art::Moves::ArrowWide : front.x));
        for (int i = 1; i < 5; ++i) {
            live("arrow." + std::to_string(i) + ".on", flying && i != stripes.gap);
            if (front.arrow) text("arrow." + std::to_string(i), "module:p4g:arrow/" + std::to_string(front.arrow * 100 + i * 10 + (front.way > 0)));
        }
    }
    /// The rewinding tape the top screen turns into while a scene is skipped.
    void Static() {
        const auto live = [&](const std::string& key, int64_t v) { host.publish_i64(host.userdata, key.c_str(), v); };
        live("skip.on", stage.noise > 0); live("skip.level", stage.noise);
        live("skip.x", int64_t(clock * 197 % 256)); live("skip.y", int64_t(clock * 131 % 256)); // a new grain every sample
        for (size_t i = 0; i < stage.bands.size(); ++i) live("skip." + std::to_string(i), std::isfinite(stage.bands[i]) ? std::lround(std::clamp(stage.bands[i], -200.0f, 600.0f) * 1080 / 544) : 0);
    }
    /// How wide the font's letters are; about right until the font has been read.
    std::mutex letters_lock;
    std::array<float, 96> letters = [] { std::array<float, 96> a; a.fill(3.3f); return a; }();
    std::array<float, 96> Letters() { std::scoped_lock guard{letters_lock}; return letters; }
    void ShowTalk() {
        const auto live = [&](const std::string& key, int64_t v) { host.publish_i64(host.userdata, key.c_str(), v); };
        const auto text = [&](const std::string& key, const std::string& v) { host.publish_text(host.userdata, key.c_str(), v.c_str()); };
        const auto lines = [&](const std::string& prefix, const std::string& all, int alpha = 255) { // returns how many
            int n = 0;
            for (size_t at = 0; at <= all.size() && n < 3; ++n) {
                const size_t end = std::min(all.find('\n', at), all.size());
                text(prefix + std::to_string(n), Appearing(all.substr(at, end - at), alpha));
                at = end + 1;
            }
            return n;
        };
        live("face.on", face.level > 0); live("face.level", face.level); live("face.x", face.slide);
        const int top = std::max(290, 1080 - (feet.contains(face.id) ? feet.at(face.id) : 0)); // it stands on the screen's edge, below the window
        live("face.y", top);
        if (face.level) text("face", "module:p4g:face/" + face.id);
        if (face.level && face.lids) { // always there, just clear: the first blink must not wait for its picture
            text("lids", "module:p4g:face/" + face.id + ".lids");
            live("lids.on", 1); live("lids.y", top + face.lids_y); live("lids.level", face.shut ? face.level : 0);
        }
        if (frame >= 0) { live("say.on", 1); text("say.frame", "module:p4g:say/" + std::to_string(frame)); }
        if (ring >= 0) { live("say.ringing", 1); text("say.ring", "module:p4g:next/" + std::to_string(ring)); }
        if (!Said() || !written) return;
        const int count = lines("say.", talk.text, choice.options.empty() ? FadeIn(written) : 150); // the question steps back behind its answers
        const std::string size = ".s" + std::to_string(TextSize(talk.text, Letters(), 1120, 7, 4));
        for (int i = 0; i < count; ++i) live("say." + std::to_string(i) + size, 1);
        live("say.named", !talk.speaker.empty());
        if (!talk.speaker.empty()) text("say.name", Appearing(talk.speaker, FadeIn(unfold - 17), "4B2A14")); // only as the window opens
    }
    /// The way into a dungeon, carried on from the top screen: its frames grow past the edge between the two.
    void ShowTunnel() {
        const auto part = [&](const std::string& p, const Tunnel::Part& v) {
            host.publish_i64(host.userdata, p.c_str(), v.on);
            host.publish_i64(host.userdata, (p + ".size").c_str(), std::lround(v.size * 1132)); // 4.528 pixels here to a unit, four in the picture
            host.publish_f64(host.userdata, (p + ".angle").c_str(), v.angle);
        };
        host.publish_i64(host.userdata, "fall.ground", stage.tunnel.Ground());
        part("fall.light", stage.tunnel.Light());
        for (int i = 0; i < Tunnel::Frames; ++i) part("fall." + std::to_string(i), stage.tunnel.Frame(i));
    }
    static std::string Panel(size_t slot, size_t n, int id, bool summer) {
        return "module:p4g:rush/" + std::to_string(slot) + "of" + std::to_string(n) + "/" + std::to_string(id) + (summer ? "S" : "W");
    }
    /// The All-Out Attack: a panel for everyone in it shoots in, from above and below in turn, and shakes while they strike.
    void ShowRush() {
        const auto live = [&](const std::string& key, int64_t v) { host.publish_i64(host.userdata, key.c_str(), v); };
        const int in = int(clock - entered);
        const size_t n = size_t(rush);
        live("rush.n" + std::to_string(n), 1);
        for (size_t i = 0; i < n; ++i) {
            const auto p = "rush." + std::to_string(i);
            const float left = 1 - std::clamp(float(in - 4 * int(i)) / 9, 0.0f, 1.0f), away = left * left * left; // of the way still to go
            const bool there = in > 4 * int(n) + 9;
            host.publish_text(host.userdata, p.c_str(), Panel(i, n, fighters[i], summer).c_str());
            live(p + ".x", there ? std::lround(7 * std::sin(clock * 1.9 + double(i) * 2.1)) : 0);
            live(p + ".y", std::lround((i % 2 ? 1100 : -1100) * away) + (there ? std::lround(9 * std::sin(clock * 2.3 + double(i) * 1.3)) : 0));
        }
    }
    bool summer{};
    /// The month around the change of day: the mark moves from the day that ends to the one that begins.
    void ShowCalendar() {
        const auto I = [&](const std::string& key, int64_t v) { host.publish_i64(host.userdata, key.c_str(), v); };
        const auto T = [&](const std::string& key, const std::string& v) { host.publish_text(host.userdata, key.c_str(), v.c_str()); };
        const auto row = [](const char* box, const std::string& sprites) { return "module:p4g:row/" + std::string(box) + "/" + sprites; };
        const unsigned in = clock - entered;
        if (in == 0) turned = 0;
        Snapshot s;
        try { s = reader.Read(); } catch (const std::exception&) { return; }
        if (today.slot < 0) today = {s.day, s.slot};
        if (!turned && in >= 50 && (s.day != today.day || s.slot != today.slot)) turned = clock; // the top screen turns about now
        const bool month = MonthOf(s.day).first != MonthOf(today.day).first;
        const float t = !turned ? 0.0f : month ? 1.0f : std::min(1.0f, float(clock - turned) / 24), ease = t * t * (3 - 2 * t);
        const When now = turned ? When{s.day, s.slot} : today, mark = t < 1 ? today : now;
        const MonthGrid g = MonthOf(now.day);
        const auto cell = [&](int day) { return day - g.first + g.column; };
        const auto at = [&](int a, int b, int step) { return std::lround((float(a) + float(b - a) * ease) * float(step)); };
        I("cal.x", at(cell(mark.day) % 7, cell(now.day) % 7, 124)); I("cal.y", at(cell(mark.day) / 7, cell(now.day) / 7, 155));
        for (int d = 0; d < g.days; ++d) {
            const int day = g.first + d, c = cell(day);
            const auto p = "cal." + std::to_string(c % 7) + "." + std::to_string(c / 7);
            const bool on = day == now.day && (t >= 1 || !turned || now.day == today.day);
            I(p + ".on", 1); I(p + ".now", on); T(p + ".num", row("116x36/c", Digits(std::to_string(d + 1), 2, 12)));
            if (day <= now.day + ForecastDays) T(p + ".sky", Sky(day, on)); // no further than the forecast goes
        }
        const Date date = ToDate(now.day);
        T("cal.slot", row("270x80/c", std::to_string(SlotSprite(now.slot, date.weekday == 0))));
        T("cal.wday", row("200x54/c", std::to_string(170 + date.weekday))); T("cal.day", row("240x110/c", Digits(std::to_string(date.day), 2, 12)));
        T("cal.sky", Sky(now.day, true)); T("cal.month", "module:p4g:month/" + std::to_string(date.month));
        T("cal.year", row("240x50/c", date.month > 3 ? "204" : "205"));
    }
    std::string Sky(int day, bool lit) const {
        return "module:p4g:sky/" + std::to_string(WeatherIcon(reader.Weather(day, 1))) + "." + std::to_string(WeatherIcon(reader.Weather(day, 4))) + (lit ? ".1" : ".0");
    }
    /// Words in the usual message window, and readable.
    bool Said() const { return talk.key && talk.window && !talk.text.empty(); }
    /// Whether the message window is this screen's. Armed before one opens, or it would flash; but in a dungeon, where
    /// notes nobody says stay on the top screen, and in battle only for a conversation.
    bool Told() const {
        if (stage.saves || stage.naming) return false;
        if (talk.key && talk.window) return Said() && (scene == Talking || !asked.options.empty());
        if (talk.key && !folding) return false; // a help box is the top screen's
        return (view != Fight && view != Map && view != Result) || scene == Talking; // also while the last one folds away under a help box
    }
    /// The words of a page fade in as one, in frames of this screen.
    void Write(const Talk& now) {
        if (!now.key || !now.window) { writing = 0; return; } // the same words fade in anew next time
        if (now.key != writing) { writing = now.key; written = 0; }
        if (written < 30) written = now.open ? written + 1 : 0;
    }
    /// The window and its ring, frame by frame as the game moves them: it is seen from the eighth frame of its opening on, or at once without a portrait to load.
    void Unfold(const Talk& now) {
        const bool up = now.key && now.window && !now.text.empty();
        if (up) {
            if (unfold == 2 && !reader.Portrayed()) unfold = 7;
            unfold = std::max(unfold + 1, now.open ? 17 : 0); folding = 0;
        }
        else if (unfold) { folding = unfold > 8; unfold = 0; }
        else if (folding && ++folding > 9) folding = 0; // the text goes first
        frame = up ? std::clamp(unfold - 8, -1, 9) : folding > 2 ? 8 + folding : folding ? 9 : -1;
        if (up && !now.done && written > 3) ring = std::min(written - 4, 5);
        else if (ring >= 0) ring = ring < 6 ? 6 : ring < 8 ? ring + 1 : -1;
    }
    /// Picks the page for everything that is not play: title, films, loading, conversations.
    void ReadStage() {
        ++clock;
        Scene& s = stage;
        const int was = s.panel;
        try { const Talk now = reader.ReadTalk(); s = reader.ReadScene(); talk = now; }
        catch (const std::exception&) { return; } // torn by a scene change: keep the last answer
        aged = s.panel == was ? aged + 1 : 0;
        Write(talk);
        try { Unfold(talk); } catch (const std::exception&) {}
        quiet = Said() ? 0 : quiet + 1;
        try {
            face = std::exchange(arriving, reader.ReadFace()); // the game's screen shows it a frame after its memory
            if (const Face& face = arriving; face.level && !art.Has(face.id)) {
                p4g_art::Image copy{face.w, face.h, reader.Pixels(face.pixels, face.w, face.h)};
                if (face.lids) art.Keep(face.id + ".lids", {face.lids_w, face.lids_h, reader.Pixels(face.lids, face.lids_w, face.lids_h)});
                feet[face.id] = p4g_art::Feet(copy);
                art.Keep(face.id, std::move(copy)); // last: Has() stands for both
            }
        } catch (const std::exception&) { face = arriving = {}; }
        // Its slot is emptied sooner than the game's screen shows: it goes along with the window.
        static constexpr int Leaving[7]{0, 15, 15, 12, 8, 3, 1};
        if (!folding) leaving = face;
        else if (const int level = folding < 7 && leaving.level ? Leaving[folding] : 0; level > face.level) { face = leaving; face.level = level; }
        if (s.title >= 0) started = true;
        past = s.title < 0 ? 1 : s.turn < 1 ? 0 : std::min(1.0f, past + 0.05f);
        if (!started && view == Wait && !s.field && !s.event && !s.saves && !s.naming && !talk.key) s.movie = true; // the short gaps before, between and after them
        fade = {};
        try { fade = reader.ReadFade(); } catch (const std::exception&) {} // before the game has set it up
        // A lost battle turns white by itself, before that fade: the game's steps, counted from the battle's last state on.
        try { fallen = lost_battle && view == Fight && reader.Over() ? fallen + 1 : 0; } catch (const std::exception&) {}
        if (const float white = WhiteOut(fallen); white > 0 && fade.amount <= 0) { fade = {Fade::Flat, white}; fade.white = true; }
        // The game's screen shows a plain fade two frames after its memory.
        const Fade late = std::exchange(ahead[0], std::exchange(ahead[1], fade));
        if (fade.shape == Fade::Flat && late.shape == Fade::Flat && !fade.white && !late.white) fade = late;
        // The tunnel ends in white, which the game's record calls black until it opens again.
        bright = s.tunnel.state >= 0 || (bright && fade.amount > 0 && !fade.opening);
        if (bright) fade.white = true;
        if (s.tunnel.state >= 0) { scene = Falling; lost = 0; return; }
        if (fade.amount > 0 && fade.amount < 1 && !fade.opening && shown >= Title_ && scene >= 0) return; // the page stays while the curtain falls
        const bool wait = s.loading || s.calendar || (s.black && !s.event && !talk.key);
        waited = wait ? waited + 1 : 0;
        linger = waited > 90 || (wait && linger) ? 20 : talk.key ? 0 : std::max(0, linger - 1); // the curtain is enough for a short wait
        if (s.movie) scene = Film;
        else if (s.saves || s.naming) { scene = Idle; waited = linger = 0; }
        else if (s.title >= 0) {
            const bool up = s.title == Scene::TitleMenu || s.title == Scene::TitleMenu - 1;
            left = !up && (left || s.black);
            // The menu darkens with the top screen, and stays under a mere message up there; behind the black nothing shows, so a loading page is for long waits only.
            scene = up || (scene == Title_ && s.title > Scene::PressAny && s.title < 24 && !left) ? Title_ : s.title <= Scene::PressAny ? Start : linger ? Loading : Idle;
            if (scene == Title_ || scene == Start) scene = s.turn >= 0.5f ? Title_ : Start; // both under the bare ground halfway
            if (s.title == Scene::TitleMenu) { menu = {Mode::Title, s.cursor, 5, s.at}; entry = s.cursor; }
        }
        else if (s.calendar || (scene == Calendar && linger)) scene = Calendar;
        else if (linger) scene = Loading;
        // Through the short silences of a scene, but not under a help box; in play the day is back as soon as the window is gone.
        else if ((Said() && ((view != Map && view != Fight && view != Result) || (!talk.speaker.empty() && menu.mode == Mode::None))) || (scene == Talking && quiet < (s.event && !talk.key ? 120 : 10))) scene = Talking;
        // Neither in the field nor in battle: some menu of its own, or the logos before the title.
        else if (view == Wait && (s.event || talk.key)) scene = Idle; // a scene before there is anything to show about the day
        else if (started && view != Fight && view != Result && !s.field && !s.event && !talk.key) { if (++lost > 30) scene = Idle; return; }
        else scene = -1;
        lost = 0;
    }
    void Sample() {
        const Mode before = menu.mode;
        ReadMenus();
        ReadStage();
        if (menu.mode != before) ticks = 0;
        const Button press = once != Button::None ? once : drive.Step(menu.mode, menu.cursor, [&](int goal) { return reader.Move(menu, goal); }, menu.at);
        once = Button::None;
        try { Serve(); } catch (const std::exception&) {}
        if (menu.mode == before && menu.cursor != at) ticks = 0; // the line about the entry follows at once
        at = menu.cursor;
        const bool before_full = !dash.veiled;
        try { dash.Next(reader.ReadDash()); } catch (const std::exception&) {}
        if (dash.veiled && before_full) ticks = 0;
        const bool flooding = spill.Flooding();
        try { const auto [in, out] = reader.ReadSpill(); spill.Next(in, out); } catch (const std::exception&) {}
        if (flooding && !spill.Flooding()) ticks = 0;
        // While it goes dark on the way into a battle, or the results' circles grow, what lies under them stays as it is.
        if ((dash.state != 2 || dash.veiled) && !spill.Flooding() && ticks++ % (view == Map ? 3 : 6) == 0) {
            try { last = Build(); failures = 0; }
            catch (const std::exception&) {
                // A read torn by a scene change keeps the old values for half a second.
                if (++failures > 5) { last.clear(); view = Wait; }
            }
        }
        // Only what this screen shows right now is taken off the top one.
        const bool mirrored = menu.mode == Mode::Ring || menu.mode == Mode::Skills || menu.mode == Mode::Personas || Rows(menu.mode) || menu.mode == Mode::Target || menu.mode == Mode::Ally;
        Hide((view == Home ? HideDate | HidePlace : view == Map ? HideDate | HidePlace | HideMap : view == Fight && failures < 6 && (mirrored || (menu.mode == Mode::None && !misread)) ? HideCommands : 0) |
             (shop.kind >= 0 ? HideShop : 0) | (menu.mode == Mode::Town ? HideTown : 0) | (study.open && study.words ? HideVelvet : 0) | (slotted >= 0 || stage.saves ? HideSaves : 0) | (stage.title >= 0 ? HideTitle : 0) | // from the start: both fade in and out up there
             (Told() ? HideTalk : 0) | (!unread ? HideChoice : 0) | (inside.strange ? 0 : HideSystem) | HideCamp); // the last three and the battle's menu armed beforehand, or they would flash while they open
        const auto live = [&](const std::string& key, int64_t v) { host.publish_i64(host.userdata, key.c_str(), v); };
        // From the cut-in until the blow lands and nobody is down any more.
        try { if (const int n = view == Fight ? reader.Rush() : 0) { rush = std::max(rush, n); charged = clock; } } catch (const std::exception&) {}
        if (view != Fight || menu.mode != Mode::None || clock - charged > 900 || std::ranges::none_of(foes, [](const Enemy& e) { return e.state.down; })) rush = 0;
        // The owner's words come first; the shop's own question about a purchase stays on the top screen, its answers belong to the goods.
        const bool trading = shop.kind >= 0 && !Said() && !(scene == Talking && quiet < 10) && scene != Loading && scene != Falling && (asked.options.empty() || shop.step == Shop::Confirm);
        int now = (slotted >= 0 || (stage.panel > 0 && stage.panel < 5)) && !Said() ? int(Saves) : trading ? int(Trading) + shop.kind : learn.open && asked.options.empty() && !Said() && scene != Talking && scene != Loading && scene != Falling ? int(Learn) : study.open && asked.options.empty() && !Said() && scene != Talking && scene != Loading && scene != Falling ? int(Velvet) : !asked.options.empty() ? int(Choose) : menu.mode == Mode::Town && !Said() && scene != Loading && scene != Falling ? int(Town) : inside.up && scene != Talking && scene != Loading && scene != Falling && view != Fight ? int(Camping) : scene >= 0 ? scene : study.card ? int(Cards) : stripes.First(shown == Camp) ? int(Camp) : rush > 1 && rush <= int(fighters.size()) ? int(AllOut) : inside.what && view != Fight ? int(Camping) : view;
        // An answer that leads somewhere else: the page stays until the darkness that is on its way has closed.
        held = shown == Choose && now == Home && fade.amount > 0 && !fade.opening && cover < 1;
        if (held) now = Choose;
        if (now != shown) plain = (stage.panel && stage.panel < 5) || shown == Falling || now == Camp || stripes.Between() || Turning() || dash.On() || spill.Glow() > 0 || stage.flash > 0 || !stripes.Over().empty() || (fade.white && cover > 0); // a page fades in from black: not under a white screen
        // The host turns the page when this number changes, and not for the first one it sees: Wait, the page it starts with, goes first.
        if (clock < 4) plain = true;
        live("ui.page", clock < 3 ? int(Wait) : now + (plain ? 32 : 0));
        Animate(now);
        Curtain(now);
        if (now == Saves) ShowSaves();
        live("dash.on", dash.On()); live("dash.veil", dash.Veil()); live("dash.size", dash.Size());
        if (view != Fight) strip = {}; else strip.Step();
        for (size_t i = 0; i < Strip::Shown; ++i) live("turn." + std::to_string(i) + ".x", std::lround(strip.away[i] * 170));
        live("turn.gone.x", std::lround((strip.left - 1) * 200));
        live("flash", std::lround(stage.flash * 32));
        live("spill.on", spill.Flooding()); live("spill.size", std::lround(spill.Radius() * 2.264f / 600 * 1000)); live("spill.glow", spill.Glow());
        live("cut.on", spill.edge > Spill::Begins); live("cut.x", std::lround((spill.edge - Spill::Begins) * 2.264f) - 2320);
        Static();
        if (now == Calendar) ShowCalendar();
        if (now == AllOut) ShowRush();
        if (now == Falling) ShowTunnel();
        if (now == Title_ || now == Start) ShowTurn();
        if (scene >= 0 || view == Wait) {
            const auto text = [&](const std::string& key, const std::string& v) { host.publish_text(host.userdata, key.c_str(), v.c_str()); };
            for (int i = 0; i < 4; ++i) live("star." + std::to_string(i), 800 + std::lround(250 * std::sin(clock * 0.045 + i * 1.7)));
            text("runner", "module:p4g:run/" + std::to_string(clock / 4 % 12));
            text("static", "module:p4g:tv/" + std::to_string(clock / 5 % 4));
        }
        if (now == Choose || now == Talking) ShowTalk();
        std::string answers;
        for (const auto& o : asked.options) answers += o + '\n';
        const std::string size = std::to_string(TextSize(answers, Letters(), 570, 9, 6));
        for (size_t i = 0; i < asked.options.size(); ++i) {
            live("opt." + std::to_string(i) + ".on", 1); live("opt." + std::to_string(i) + ".sel", int(i) == asked.cursor);
            live("opt." + std::to_string(i) + (int(i) == asked.cursor ? ".k" : ".s") + size, 1); // black on the white bar
            host.publish_text(host.userdata, ("opt." + std::to_string(i) + ".text").c_str(), asked.options[i].c_str());
        }
        static constexpr int plates[]{11, 12, 13, 14, 16, 15, 17, 19, 20}; // the places' names on the map's sheet (0x634A68)
        for (int i = 0; now == Town && i < menu.count; ++i) {
            const auto p = "town." + std::to_string(Row(i, menu.count));
            if (const size_t id = size_t(menu.entries[size_t(i)]); id < std::size(plates)) host.publish_text(host.userdata, (p + ".name").c_str(), ("module:p4g:row/600x64/n/" + std::to_string(9500 + plates[id])).c_str());
            live(p + (i == menu.cursor ? ".sel" : ".on"), 1);
        }
        live("opt.count", int64_t(asked.options.size())); live("opt.at", asked.cursor); live("opt.y", std::max(0, 6 - int(asked.options.size())) * 55); // in the middle of the page
        live("opt.open", now == Choose && !answered && clock != entered); // the band comes up once the page is there
        live("camp.still", stripes.Still()); live("camp.moving", !stripes.Picture().empty());
        if (!stripes.Picture().empty()) host.publish_text(host.userdata, "camp.sweep", stripes.Picture().c_str());
        Turn(now);
        for (size_t i = 0; i < menu.entries.size(); ++i) {
            // The entries' names in the game's lettering, large and small.
            static constexpr int large[8]{267, 268, 269, 270, 271, 272, 275, 273}, small[8]{278, 279, 280, 281, 282, 283, 285, 284};
            const auto p = "camp." + std::to_string(i);
            if (stripes.Listed()) live(p + (int(i) == menu.cursor ? ".sel" : ".on"), 1); // their pictures are made ready while the stripes move
            host.publish_text(host.userdata, (p + ".large").c_str(), ("module:p4g:row/900x138/e/" + std::to_string(large[menu.entries[i]])).c_str());
            host.publish_text(host.userdata, (p + ".small").c_str(), ("module:p4g:row/700x96/e/" + std::to_string(small[menu.entries[i]])).c_str());
        }
        for (const auto& [name, is] : {std::pair{"ring", menu.mode == Mode::Ring}, {"skills", menu.mode == Mode::Skills}, {"stock", menu.mode == Mode::Personas}, {"rows", Rows(menu.mode)}, {"party", menu.mode == Mode::Ally}, {"aim", menu.mode == Mode::Target}})
            live(std::string("list.") + name, is);
        for (const auto& [key, button] : {std::pair{"drv.a", Button::A}, {"drv.b", Button::B}, {"drv.x", Button::X}, {"drv.y", Button::Y}, {"drv.l", Button::L}, {"drv.r", Button::R}}) live(key, press == button);
        live("drv.pending", press != Button::None);
        for (const auto& [name, mode] : {std::pair{"cmd", Mode::Ring}, {"atk", Mode::Skills}, {menu.count > 8 ? "sw" : "sv", Mode::Personas}, {"en", Mode::Target}, {"ally", Mode::Ally},  {"ttl", Mode::Title}})
            if (menu.mode == mode && menu.cursor >= 0)
                for (int i = menu.all ? 0 : menu.cursor, end = menu.all ? menu.count : i + 1; i < end; ++i) live(std::string(name) + "." + std::to_string(i) + ".sel", 1);
        for (int n = 1; n <= 5; ++n) for (int i = 0; i < n; ++i) { // the enemies' buttons share the width
            const auto p = "aim." + std::to_string(n) + "." + std::to_string(i);
            const bool on = menu.mode == Mode::Target && menu.count == n, sel = on && (menu.all || menu.cursor == i);
            live(p + ".on", on); live(p + ".sel", sel);
        }
        if (scene == Title_ && menu.mode == Mode::None) live("ttl." + std::to_string(entry) + ".sel", 1);
        host.publish_text(host.userdata, "act.aim", menu.all ? "All enemies" : "Tap an enemy");
        if (Rows(menu.mode)) { live("item." + std::to_string(menu.cursor) + ".sel", 1); live("item." + std::to_string(menu.cursor) + ".mark", menu.mode == Mode::Items); }
        for (const auto& o : last)
            if (o.is_text) host.publish_text(host.userdata, o.key.c_str(), o.text.c_str());
            else host.publish_i64(host.userdata, o.key.c_str(), o.value);
    }
    /// What the game waits for right now, every sample: a tap acts on it.
    void ReadMenus() {
        menu = {};
        choice = {};
        unread = true;
        slotted = -1;
        try {
            study = reader.ReadStudy();
            if (const Inside now = reader.ReadInside(); now != inside) { inside = now; ticks = 0; }
            Menu room;
            if (auto now = study.open ? reader.ReadVelvet(room) : std::vector<Line>{}; !now.empty()) { lines = std::move(now); line = room.cursor; gap = 0; }
            else if (!study.open || !study.words || study.who.id || ++gap > 8) lines.clear(); // one menu gives way to another within a few frames
            learn = reader.ReadLearning();
            choice = reader.ReadChoice();
            unread = false;
            Menu counter;
            if (view == Fight) shop = {};
            else if (Shop s = reader.ReadShop(counter); s.step || s.kind != shop.kind) shop = std::move(s); // in between, the last step stays
            if (!choice.options.empty()) menu = {Mode::Choice, choice.cursor, int(choice.options.size()), choice.at};
            else if (learn.choosing) menu = {Mode::Learn, learn.cursor, 9, learn.at};
            else if (view == Fight) menu = reader.ReadMenu(foes, friends);
            else if (shop.kind >= 0) menu = counter;
            else if (room.mode != Mode::None) menu = room;
            else if (menu = reader.ReadSlots(slotted); slotted < 0 && (menu = reader.ReadCamp()).mode == Mode::None) menu = reader.ReadTown();
            if (menu.mode == Mode::None && inside.what == Inside::Quests && view != Fight) menu = {Mode::Quests, inside.row, inside.rows, inside.at, inside.at + 2};
            if (menu.mode == Mode::None && inside.what == Inside::System && inside.at && view != Fight) menu = {Mode::System, inside.row, inside.rows, inside.at};
            // The game's screen shows them two frames after its memory.
            stripes = std::exchange(nearly, std::exchange(coming, view == Fight || shop.kind >= 0 ? Reader::Stripes{} : reader.ReadStripes()));
            // A list that is not the one shown here stays the game's own.
            if ((menu.mode == Mode::Skills && menu.count != usable) || (menu.mode == Mode::Personas && menu.count != stock) ||
                (menu.mode == Mode::Tactics && menu.count != int(friends.size())) || (menu.mode == Mode::Orders && menu.count != 5)) menu = {Mode::Other};
            misread = false;
        } catch (const std::exception&) { misread = true; }
        if (!choice.options.empty()) { asked = choice; answered = 0; }
        else if (!asked.options.empty() && ++answered > 8) asked = {};
    }
    /// Carries out a tap in a shop.
    void Serve() {
        const auto put = [&](u64 to, u16 v) { host.write_memory(host.userdata, to, &v, sizeof(v)); };
        if (menu.mode == Mode::ShopList && reach >= 0 && host.write_memory && reader.Move(menu, reach)) { menu.cursor = shop.cursor = reach; }
        if (menu.mode == Mode::ShopCount && amount > 0 && host.write_memory) { put(menu.at, u16(amount)); shop.amount = amount; ticks = 0; }
        reach = amount = -1;
        if (menu.mode != Mode::ShopList || !shop.selling || tab == shop.tab) tab = -1;
        else if (tab >= 0 && clock - turned_to > 20) { once = tab > shop.tab ? Button::R : Button::L; turned_to = clock; }
    }
    /// The page of the shop that is open.
    template <class I, class T, class N> void ShowShop(I&& on, T&& text, N&& number) {
        const Shop& s = shop;
        const auto tint = [](const char* rgb, const std::string& t) { return "{c:#FF" + std::string(rgb) + "}" + t + "{/c}"; };
        static constexpr const char* entry[]{"Buy Weapon", "Buy Armor", "Buy Accessory", "Buy items", "Item exchange", "Buy clothes", "Buy books", "Buy", "Sell", "Talk", "Leave", "?", "Talk"};
        const auto who = [&](int id) { return id > 0 && id < int(std::size(People)) ? People[id] : ""; };
        const bool rows = s.step == Shop::List, chosen = s.step >= Shop::List && size_t(s.cursor) < s.wares.size();
        const bool news = s.News();
        text("sh.title", news ? "New books" : s.step == Shop::Menu ? "What will you do?" : s.step == Shop::Who ? s.kind == Shop::Tailor ? "Buy for whom?" : "Whose equipment?" : s.step == Shop::Count ? "How many?" : s.step == Shop::Nothing ? "" : s.selling ? "What will you sell?" : s.kind == Shop::Trader ? "Trade Items" : "What will you buy?");
        on("sh.front", s.step <= Shop::Menu); on("sh.whole", s.step < Shop::List); on("sh.split", s.step >= Shop::List);
        on("sh.back", s.step && s.step != Shop::Confirm && !news); on("sh.fine", news || s.step == Shop::Count || (s.step == Shop::Confirm && asked.options.empty()));
        for (size_t i = 0; s.step == Shop::Confirm && i < asked.options.size(); ++i) { on("sh.ask." + std::to_string(i), 1); on("sh.pick." + std::to_string(i), int(i) == asked.cursor); }
        for (size_t i = 0; s.step == Shop::Menu && i < std::min<size_t>(s.entries.size(), 6); ++i) {
            const auto p = "sh.m." + std::to_string(i); const bool sel = int(i) == menu.cursor;
            on(p + ".on", 1); on(p + ".sel", sel);
            const std::string name = size_t(s.entries[i]) < std::size(entry) ? entry[s.entries[i]] : "?";
            text(p + ".name", sel ? tint("141414", name) : name);
        }
        const auto stat = [&](const Gear& g, int k) { return g.values[size_t(k + (s.category == 1 ? 2 : 0))]; };
        const bool fight = s.category < 2; // accessories have no values of their own
        static constexpr const char* stats[]{"At", "Hit", "Df", "Ev"};
        const auto label = [&](int k) { return std::string(stats[k + (s.category == 1 ? 2 : 0)]); };
        for (size_t i = 0; s.step == Shop::Who && i < std::min<size_t>(s.members.size(), 8); ++i) {
            const auto p = "sh.w." + std::to_string(i); const bool sel = int(i) == menu.cursor;
            const int worn = s.kind == Shop::Tailor ? 0 : reader.Worn(s.members[i], s.category); const Gear g = reader.ReadGear(worn);
            const auto ink = [&](const std::string& t) { return sel ? tint("141414", t) : t; };
            on(p + ".on", 1); on(p + ".sel", sel); text(p + ".name", ink(who(s.members[i]))); text(p + ".gear", worn ? ink(reader.ItemName(worn)) : "");
            text(p + ".values", ink(fight ? label(0) + " " + std::to_string(stat(g, 0)) + "   " + label(1) + " " + std::to_string(stat(g, 1)) : ""));
        }
        on("sh.count", rows ? int64_t(s.wares.size()) : 0); on("sh.at", s.cursor);
        for (size_t i = 0; rows && i < std::min<size_t>(s.wares.size(), 100); ++i) {
            const auto p = "sh." + std::to_string(i); const Ware& w = s.wares[i]; const bool sel = int(i) == s.cursor;
            const auto ink = [&](const std::string& t) { return !w.left ? tint("82786E", t) : sel ? tint("141414", t) : w.fresh ? tint("FFF03C", t) : t; };
            on(p + ".on", 1); on(p + ".sel", sel);
            text(p + ".name", ink(w.id == AllMaterials ? "Sell all materials" : reader.ItemName(w.id))); text(p + ".price", s.kind == Shop::Trader ? "" : ink(number(w.price)));
            text(p + ".own", ink(w.id == AllMaterials ? "" : "x" + std::to_string(s.selling ? w.left : reader.Owned(w.id))));
        }
        on("sh.tabs", s.selling && s.step >= Shop::List);
        if (s.selling) on("sh.tab." + std::to_string(s.tab), 1);
        const bool armed = !s.selling && s.kind == Shop::Armory && chosen && size_t(s.who) < s.members.size();
        const bool personal = armed || (s.kind == Shop::Tailor && chosen && size_t(s.who) < s.members.size());
        on("sh.turn", personal && rows);
        if (personal) text("sh.who", who(s.members[size_t(s.who)]));
        if (!chosen) return;
        const Ware& w = s.wares[size_t(s.cursor)];
        on("sh.info", 1);
        text("sh.name", w.id == AllMaterials ? "Sell all materials" : reader.ItemName(w.id));
        const std::string about = w.id == AllMaterials ? "" : reader.About(w.id);
        const std::string size = about.size() > 105 ? "sh.long" : "sh.about"; // two lines either way
        on(size + ".on", !about.empty()); text(size, about);
        text("sh.owned", w.id == AllMaterials ? "" : "Own " + std::to_string(reader.Owned(w.id)));
        for (size_t k = 0; k < 2; ++k) if (const auto [id, amount] = w.needs[k]; id) {
            const int need = amount * std::max(1, s.amount), have = reader.Owned(id);
            on("sh.need.on", 1);
            text("sh.need." + std::to_string(k), tint(have < need ? "FF78A0" : "FFFFFF", reader.ItemName(id) + "  x" + std::to_string(need) + "   own " + std::to_string(have)));
        }
        on("sh.total", s.step >= Shop::Count && s.kind != Shop::Trader);
        on("sh.number", s.step >= Shop::Count); on("sh.adjust", s.step == Shop::Count); on("sh.more", s.step == Shop::Count && s.amount < Most()); on("sh.full", s.step == Shop::Count && s.amount >= Most());
        if (s.step >= Shop::Count) {
            text("sh.n", std::to_string(s.amount)); text("sh.sum", number(uint32_t(w.price * u32(s.amount))));
            text("sh.most", s.step == Shop::Count ? "of " + std::to_string(Most()) : "");
        }
        const Gear g = w.id == AllMaterials ? Gear{3} : reader.ReadGear(w.id);
        if (g.kind > 2) return;
        const size_t first = g.kind == 1 ? 2 : 0;
        if (armed) {
            const int worn = reader.Worn(s.members[size_t(s.who)], int(g.kind)); const Gear now = reader.ReadGear(worn);
            on("sh.worn.on", 1); text("sh.worn", "Now: " + reader.ItemName(worn));
            for (size_t k = 0; g.kind < 2 && k < 2; ++k) {
                on("sh.v.on", 1);
                text("sh.v." + std::to_string(k), std::string(stats[first + k]) + " " + std::to_string(now.values[first + k]) + " > " + std::to_string(g.values[first + k]) + "  " + Change(now.values[first + k], g.values[first + k]));
            }
        } else if (g.kind < 2) {
            on("sh.v.on", 1);
            for (size_t k = 0; k < 2; ++k) text("sh.v." + std::to_string(k), std::string(stats[first + k]) + " " + std::to_string(g.values[first + k]));
        }
        std::string fits; int n = 0;
        for (const int id : s.members) if (g.wearers >> (id + 4) & 1) { fits += (fits.empty() ? "" : ", ") + std::string(who(id)); ++n; } // only those the game itself lists here
        if (n) { on("sh.fits.on", 1); text("sh.fits", n == int(s.members.size()) ? "For everyone" : "For " + fits); }
    }
    std::vector<Output> Build() {
        std::vector<Output> out;
        const auto I = [&](std::string key, int64_t v) { out.push_back({std::move(key), {}, v, false}); };
        const auto T = [&](std::string key, std::string v) { out.push_back({std::move(key), std::move(v), 0, true}); };
        const auto row = [](const char* box, const std::string& sprites) { return "module:p4g:row/" + std::string(box) + "/" + sprites; };
        const auto skills = [&](const std::string& prefix, const std::vector<Skill>& list, int max_hp) {
            for (size_t i = 0; i < list.size(); ++i) {
                const auto& s = list[i]; const auto p = prefix + std::to_string(i);
                I(p + ".on", 1); T(p + ".name", s.name); T(p + ".icon", row("56x56/c", std::to_string(SkillIcon(s.element))));
                T(p + ".cost", s.Cost(max_hp));
            }
        };
        const auto number = [](uint32_t n) { auto t = std::to_string(n); for (int i = int(t.size()) - 3; i > 0; i -= 3) t.insert(size_t(i), ","); return t; };
        // Everything about one Persona; it fights with the player's own HP and SP.
        const auto about = [&](const Persona& who, const char* box, const Snapshot& s, bool bare = false) { // bare: without the player's equipment
            I("pk.on", 1); I("pk.pic.on", 1); T("pk.name", reader.PersonaName(who.id)); T("pk.lv", "Lv " + std::to_string(who.level));
            T("pk.pic", "module:p4g:persona/" + std::to_string(who.id) + "/" + box);
            T("pk.hp", "HP " + std::to_string(s.hp)); T("pk.sp", "SP " + std::to_string(s.sp));
            const auto stats = bare ? who.stats : reader.Stats(who);
            for (size_t k = 0; k < stats.size(); ++k) { T("pk.st." + std::to_string(k), std::to_string(stats[k])); I("pk.bar." + std::to_string(k), stats[k]); I("pk.own." + std::to_string(k), std::min(who.stats[k], stats[k])); }
            const auto of = reader.PersonaAffinity(who.id);
            for (size_t k = 0; k < of.size(); ++k) { const auto n = std::to_string(k); T("pk.a." + n, of[k]); I("pk.wk." + n, of[k] == "Wk"); I("pk.good." + n, of[k] != "Wk" && of[k] != "-"); I("pk.any." + n, of[k] != "-"); }
            skills("sk.", reader.Skills(who.skills, 1), reader.MaxHp(1, s.hp));
        };
        if (slotted >= 0) { // also on the title screen, where nothing below can be read
            const auto slots = reader.Slots();
            I("slot.count", int64_t(slots.size())); I("slot.at", slotted);
            for (size_t i = 0; i < slots.size(); ++i) {
                static constexpr const char* week[]{"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"}; static constexpr const char* hard[]{"", "VERY EASY", "EASY", "NORMAL", "HARD", "VERY HARD"};
                const Slot& s = slots[i]; const auto p = "slot." + std::to_string(i); const bool sel = int(i) == slotted;
                I(p + ".sel", sel); I(p + ".off", !sel);
                T(p + ".n", std::to_string(i + 1));
                const auto ink = [&](const std::string& t) { return "{c:#FF" + std::string(sel ? "FFF03C" : "8C4600") + "}" + t + "{/c}"; };
                T(p + ".date", ink(!s.used ? "NO DATA" : std::to_string(s.month) + " / " + std::to_string(s.day) + "  (" + week[std::clamp(s.weekday, 0, 6)] + ")"));
                T(p + ".place", s.used ? ink(s.place + " : " + s.time) : "");
                T(p + ".who", s.used ? ink("PLV " + std::to_string(s.level) + "   " + s.name) : "");
                T(p + ".time", s.used ? ink(std::string(hard[std::clamp(s.difficulty, 0, 5)]) + "   " + std::to_string(s.hours) + " hr " + std::to_string(s.minutes) + " m") : "");
            }
            if (scene >= Title_ && !inside.up) return out;
        }
        const Snapshot s = reader.Read();
        I("study.idle", !study.who.id);
        if (study.who.id && study.known) about(study.who, "440x440", s, true);
        else if (study.open && !study.who.id) // while the menu is up: what there is to fuse with
        {
            I("room.on", !lines.empty()); I("room.off", lines.empty());
            const int cards = lines.empty() || lines[0].card < 0 ? 0 : int(lines.size()), top = cards > 4 ? (cards + 1) / 2 : cards;
            for (int i = 0; i < cards; ++i) { // one bent row, two from five cards on
                const auto p = "fan." + std::to_string(i);
                const int row = i >= top, of = row ? cards - top : top, off = 2 * (i - row * top) - of + 1; // half cards from the middle
                I(p + ".on", 1); I(p + ".sel", i == line);
                I(p + ".x", 682 - 122 + off * 134); I(p + ".y", (cards > 4 ? 290 + row * 370 : 430) + off * off * 4 - (i == line ? 14 : 0));
                T(p, "module:p4g:fan/0/" + std::to_string(lines[size_t(i)].card)); T(p + ".lit", "module:p4g:fan/1/" + std::to_string(lines[size_t(i)].card));
            }
            for (size_t i = 0; i < lines.size() && !cards; ++i) {
                const auto p = "room." + std::to_string(i);
                const bool sel = int(i) == line;
                T(p, lines[i].name); I(p + ".on", 1); I(p + ".sel", sel); I(p + ".open", lines[i].open && !sel); I(p + ".shut", !lines[i].open && !sel);
            }
            for (size_t i = 0; i < s.stock.size() && !cards; ++i) { const auto p = (lines.empty() ? "own." : "few.") + std::to_string(i); I(p + ".on", 1); T(p + ".name", reader.PersonaName(s.stock[i].id)); T(p + ".lv", "Lv " + std::to_string(s.stock[i].level)); }
        }
        else if (study.who.id) { I("pk.on", 1); T("pk.name", "??"); T("pk.lv", "Lv " + std::to_string(study.who.level)); }
        if (learn.open) {
            T("in.name", reader.PersonaName(learn.who.id)); T("in.side", "Lv " + std::to_string(learn.who.level));
            for (int i = 0; i < 9; ++i) {
                const int id = i < 8 ? learn.who.skills[size_t(i)] : learn.fresh; const auto one = reader.Skills({id}, 1);
                if (one.empty()) continue;
                const auto p = "ln." + std::to_string(i); const bool sel = i == learn.cursor;
                I(p + ".on", 1); I(p + ".sel", sel); T(p + ".name", one[0].name); T(p + ".icon", row("56x56/c", std::to_string(SkillIcon(one[0].element)))); T(p + ".cost", one[0].Cost(reader.MaxHp(1, s.hp)));
                if (sel) { I("ln.hint", learn.choosing); T("ln.name", one[0].name); T("ln.about", reader.Help("skill_000", id)); }
            }
        }
        Battle b = reader.ReadBattle(s);
        if (!b.active) places.clear();
        for (const auto& e : b.enemies) if (menu.mode != Mode::None || !places.contains(e.action)) places[e.action] = e.side;
        std::ranges::stable_sort(b.enemies, {}, [&](const Enemy& e) { return places[e.action]; }); // left to right, as they stand
        lost_battle = b.lost;
        if (!b.over) spoils = {};
        else {
            if (const auto now = reader.ReadSpoils(); now && (!now->added || now->party.size() != spoils.party.size())) spoils = *now;
            else if (now) for (size_t i = 0; i < spoils.party.size(); ++i) { auto& a = spoils.party[i]; const auto& b = now->party[i]; a.hp = b.hp; a.most = b.most; a.sp = b.sp; a.most_sp = b.most_sp; } // a level brings more
            view = Result; foes.clear(); friends.clear();
            T("money", row("500x70/r", Digits(number(s.money), 14, 24)));
            const auto growth = [&](const std::string& p, const Spoil& a) {
                const bool up = a.now.level > a.level;
                I(p + ".on", 1); I(p + (up ? ".up" : ".same"), 1); T(p + ".name", a.name); T(p + ".lv", "Lv " + std::to_string(a.now.level));
                T(p + ".gain", up ? "LEVEL UP!" : a.gain > 0 ? "+" + std::to_string(a.gain) + " EXP" : "");
                T(p + ".next", a.now.level < 99 ? "Next " + std::to_string(a.now.left) : ""); I(p + ".way", a.now.way);
            };
            for (size_t i = 0; i < std::min<size_t>(spoils.party.size(), 4); ++i) {
                const auto p = "won." + std::to_string(i); const auto& a = spoils.party[i];
                growth(p, a); T(p + ".pic", "module:p4g:persona/" + std::to_string(a.persona) + "/96x96");
                T(p + ".hp", "HP " + std::to_string(a.hp) + " / " + std::to_string(a.most)); I(p + ".hp.bar", a.hp * 1000 / std::max(a.most, 1));
                T(p + ".sp", "SP " + std::to_string(a.sp) + " / " + std::to_string(a.most_sp)); I(p + ".sp.bar", a.sp * 1000 / std::max(a.most_sp, 1));
            }
            I("grew.y", (int64_t(std::min<size_t>(spoils.party.size(), 4)) - 4) * 102);
            for (size_t i = 0; i < spoils.stock.size(); ++i) growth("grew." + std::to_string(i), spoils.stock[i]);
            return out;
        }
        foes = b.enemies; friends = b.allies;
        if (b.active) {
            view = Fight;
            fighters.clear();
            for (const auto& a : b.allies) if (a.hp && !a.down) fighters.push_back(a.id);
            if (fighters.size() > 4) fighters.resize(4);
            const int month = ToDate(s.day).month;
            summer = month >= 6 && month <= 9;
            // The panels are fetched as soon as someone is down: the attack itself leaves no time for that.
            if (fighters.size() > 1 && std::ranges::any_of(b.enemies, [](const Enemy& e) { return e.state.down; }))
                for (size_t i = 0; i < fighters.size(); ++i) { I("rush." + std::to_string(i) + ".near", 1); T("rush." + std::to_string(i), Panel(i, fighters.size(), fighters[i], summer)); }
            const bool foe = menu.mode != Mode::Personas && !b.enemies.empty(); // nobody's turn once the last one has fallen
            I("foe.on", foe);
            strip.Next(foe ? b.order : std::vector<struct Turn>{});
            const auto turn = [&](const std::string& p, const struct Turn& t) { I(p + ".on", 1); T(p + ".name", t.name); I(p + ".ally", t.ally); I(p + ".enemy", !t.ally); };
            for (size_t i = 0; i < strip.now.size(); ++i) turn("turn." + std::to_string(i), strip.now[i]);
            if (strip.left > 0) turn("turn.gone", strip.gone);
            const bool room = b.enemies.size() < 4; // for a line under every name
            for (size_t i = 0; menu.mode != Mode::Personas && i < std::min<size_t>(b.enemies.size(), 5); ++i) { // their place is the chosen Persona's then
                const auto p = "en." + std::to_string(i);
                const std::string aid = Protection(b.enemies[i].state);
                const int64_t y = int64_t(i) * (room ? 92 : 53);
                I(p + ".y", y); I(p + ".ny", y - (aid.empty() || room ? 0 : 9)); I(p + ".aid" + (room ? ".l" : ".s"), !aid.empty()); T(p + ".aid", aid);
                I(p + ".on", 1); T(p + ".name", b.enemies[i].name); I(p + ".down", b.enemies[i].state.down); T(p + ".stages", Stages(b.enemies[i].state));
                for (size_t k = 0; k < Shown.size(); ++k) {
                    const auto& a = b.enemies[i].affinity[k];
                    T(p + ".a." + std::to_string(k), a); I(p + ".wk." + std::to_string(k), a == "Wk");
                }
            }
            if (b.actor) T("act.title", b.actor == 1 ? b.now ? "Your turn" : "Your next turn" : b.actor_name + (b.now ? "'s turn" : " is next"));
            if (const int kind = reader.Asked()) { I("ask.on", 1); T("ask", kind == 1 ? "All-Out Attack?" : kind == 3 ? "Follow up?" : "Run away?"); }
            std::vector<Skill> usable;
            for (const auto& k : b.skills) if (k.id < 472) usable.push_back(k); // passives are not commands
            this->usable = int(usable.size()); stock = int(s.stock.size());
            const Mode m = menu.mode;
            I("mode.back", m != Mode::None && m != Mode::Ring);
            I("mode.on", m != Mode::None && m != Mode::Other && m != Mode::Target); I("mode.target", m == Mode::Target);
            I("mode.list", m != Mode::None && m != Mode::Other && m != Mode::Target && m != Mode::Ring);
            for (size_t i = 0; m == Mode::Ally && i < std::min<size_t>(b.allies.size(), 4); ++i) {
                const auto p = "ally." + std::to_string(i); const auto& a = b.allies[i];
                I(p + ".on", 1); T(p + ".name", a.name);
                T(p + ".hp", "HP " + std::to_string(a.hp) + (a.most ? " / " + std::to_string(a.most) : "")); T(p + ".sp", "SP " + std::to_string(a.sp));
            }
            if (m == Mode::Items) {
                const auto items = reader.ReadItems();
                for (size_t i = 0; i < std::min<size_t>(items.size(), 64); ++i) {
                    const auto p = "item." + std::to_string(i);
                    I(p + ".on", 1); I(p + ".icon", 1); T(p + ".name", items[i].name); T(p + ".count", "x " + std::to_string(items[i].count));
                }
                I("item.count", int64_t(items.size())); I("item.at", menu.cursor);
                if (size_t(menu.cursor) < items.size()) T("act.help", reader.About(items[size_t(menu.cursor)].id));
            } else if (m == Mode::Skills && size_t(menu.cursor) < usable.size()) T("act.help", reader.Help("skill_000", usable[size_t(menu.cursor)].id));
            if (m == Mode::Items || m == Mode::Skills) I("mode.help", 1);
            if (m == Mode::Tactics || m == Mode::Orders) {
                static constexpr const char* orders[]{"Act Freely", "Full Assault", "Conserve SP", "Heal/Support", "Direct Commands"};
                std::vector<std::pair<std::string, std::string>> rows;
                if (m == Mode::Tactics) rows.push_back({"All members", ""});
                for (const auto& a : b.allies) if (m == Mode::Tactics && a.id != 1) rows.push_back({a.name, size_t(a.orders) < std::size(orders) ? orders[a.orders] : ""});
                const size_t who = m == Mode::Orders ? size_t(reader.OrdersFor()) : 0;
                if (m == Mode::Orders) for (const char* o : orders) rows.push_back({o, ""});
                T("act.title", !who ? "Tactics" : who < b.allies.size() ? "Tactics: " + b.allies[who].name : "Tactics");
                for (size_t i = 0; i < rows.size(); ++i) {
                    const auto p = "item." + std::to_string(i);
                    I(p + ".on", 1); T(p + ".name", rows[i].first); T(p + ".count", rows[i].second);
                }
                I("item.count", int64_t(rows.size())); I("item.at", menu.cursor);
            }
            for (int i = 0; m == Mode::Ring && i < 8; ++i) { I("cmd." + std::to_string(i) + ".on", 1); I("cmd." + std::to_string(i) + ".shut", menu.shut >> i & 1); }
            for (size_t i = 0; m == Mode::Personas && i < s.stock.size(); ++i) {
                const auto p = (s.stock.size() > 8 ? "sw." : "sv.") + std::to_string(i); // up to eight have room for larger rows
                I(p + ".on", 1); I(p + ".used", int(i) == s.selected);
                T(p + ".name", reader.PersonaName(s.stock[i].id)); T(p + ".lv", "Lv " + std::to_string(s.stock[i].level));
            }
            if (m == Mode::Personas && size_t(menu.cursor) < s.stock.size()) {
                const auto& who = s.stock[size_t(menu.cursor)];
                about(who, "240x186", s);
                const auto list = reader.Skills(who.skills, 1);
                for (size_t i = 0; i < list.size(); ++i) I("sk." + std::to_string(i) + ".best", Advice(list[i], b.enemies) > 0);
            }
            if (m != Mode::Skills) return out; // nothing to choose from while the others act
            const int most = reader.MaxHp(b.actor, b.hp);
            skills("atk.", usable, most);
            for (size_t i = 0; i < usable.size(); ++i) {
                const auto p = "atk." + std::to_string(i); const int advice = Advice(usable[i], b.enemies);
                I(p + ".best", advice > 0); I(p + ".bad", advice < 0);
                I(p + ".poor", b.mute || usable[i].Beyond(b.hp, most, b.sp));
            }
            return out;
        }
        const Floor f = page == Home ? reader.ReadFloor() : Floor{};
        if (f.on) gone = 0;
        else if (page == Home && view == Map && ++gone < 10) return last; // the floor goes away just before a battle is up
        view = f.on ? int(Map) : page;
        if (f.on) {
            // The picture shows the explored part, so it grows with it; never closer than 6 x 8 cells.
            const int pc = std::clamp(int(std::lround(f.player.x)), 0, Floor::Cols - 1), pr = std::clamp(int(std::lround(f.player.y)), 0, Floor::Rows - 1);
            int c0 = pc, c1 = pc, r0 = pr, r1 = pr;
            const auto frame = [&](int c, int r, int w, int h) { c0 = std::min(c0, c); c1 = std::max(c1, c + w - 1); r0 = std::min(r0, r); r1 = std::max(r1, r + h - 1); };
            for (const auto& p : f.pieces) frame(p.col, p.row, p.Wide(), p.Tall());
            for (const auto& s : f.chests) frame(std::clamp(int(std::lround(s.x)), 0, Floor::Cols - 1), std::clamp(int(std::lround(s.y)), 0, Floor::Rows - 1), 1, 1);
            const auto widen = [](int& lo, int& hi, int least, int size) {
                while (hi - lo + 1 < least) { if (lo > 0) --lo; if (hi - lo + 1 < least && hi + 1 < size) ++hi; }
            };
            widen(c0, c1, 6, Floor::Cols); widen(r0, r1, 8, Floor::Rows);
            const p4g_art::MapFit fit(c1 - c0 + 1, r1 - r0 + 1);
            const auto X = [&](float v) { return int64_t(std::lround(float(fit.x) + (v - float(c0) + 0.5f) * float(fit.cell))); };
            const auto Y = [&](float v) { return int64_t(std::lround(float(fit.y) + (v - float(r0) + 0.5f) * float(fit.cell))); };
            std::string cells = std::to_string(c1 - c0 + 1) + "x" + std::to_string(r1 - r0 + 1) + "/";
            for (const auto& p : f.pieces)
                for (int v : {p.col - c0, p.row - r0, p.kind, p.part, p.turn}) cells += "0123456789abcdefghijklmno"[v];
            T("map", "module:p4g:map/" + cells);
            I("me.x", X(f.player.x)); I("me.y", Y(f.player.y)); I("me.turn", std::lround(f.heading * 57.29578f));
            for (const auto& [name, spots] : {std::pair{"foe.", &f.enemies}, {"box.", &f.chests}, {"npc.", &f.people}, {"up.", &f.stairs}})
                for (size_t i = 0; i < spots->size(); ++i) {
                    if (const auto s = (*spots)[i]; s.x < float(c0) - 0.5f || s.x > float(c1) + 0.5f || s.y < float(r0) - 0.5f || s.y > float(r1) + 0.5f) continue;
                    const auto p = name + std::to_string(i);
                    I(p + ".on", 1); I(p + ".x", X((*spots)[i].x)); I(p + ".y", Y((*spots)[i].y));
                }
        }
        if (scene != Calendar) today = {s.day, s.slot};
        const auto [month, day, weekday] = ToDate(s.day);
        const int now = reader.Weather(s.day, s.slot);
        T("date", row("580x110/l", Digits(Two(month) + "/" + Two(day), 227, 24)));
        T("wday", row("150x64/l", std::to_string(240 + weekday)));
        T("slot", row("420x120/l", std::to_string(SlotSprite(s.slot, weekday == 0))));
        T("weather", row("150x150/c", std::to_string(WeatherIcon(now)))); T("weather.name", WeatherName(now));
        T("lv", row("150x76/l", Digits(std::to_string(s.level), 14, 24)));
        T("hp", row("290x76/l", Digits(std::to_string(s.hp), 14, 24)));
        T("sp", row("280x76/l", Digits(std::to_string(s.sp), 14, 24)));
        T("place", s.place); I("place.on", !s.place.empty());
        T("money", row("500x70/r", Digits(number(s.money), 14, 24)));
        purse = s.money;
        if (shop.kind >= 0) ShowShop(I, T, number);
        if (inside.what) {
            static constexpr const char* arcana[]{"", "Fool", "Magician", "Priestess", "Empress", "Emperor", "Hierophant", "Lovers", "Chariot", "Justice", "Hermit", "Fortune", "Strength", "Hanged Man", "Death", "Temperance", "Devil", "Tower", "Star", "Moon", "Sun", "Judgement", "World"};
            const auto values = [&](const Gear& g, const Gear* from) { // of a weapon or an armour, `from`: what it would replace
                static constexpr const char* names[]{"Attack", "Hit", "Defense", "Evade"};
                std::string line;
                for (size_t k = g.kind * 2; g.kind < 2 && k < g.kind * 2 + 2; ++k) {
                    line += (line.empty() ? "" : "     ") + std::string(names[k]) + " " + std::to_string(g.values[k]);
                    if (from) line += " " + Change(from->values[k], g.values[k]);
                }
                return line;
            };
            switch (inside.what) {
            case Inside::Skill:
            case Inside::Item: {
                I("in.thing", 1);
                const bool skill = inside.what == Inside::Skill;
                if (skill) { const auto one = reader.Skills({inside.id}, 1); T("in.name", one.empty() ? "" : one[0].name); T("in.side", one.empty() ? "" : one[0].Cost(reader.MaxHp(1, s.hp))); }
                else { T("in.name", reader.ItemName(inside.id)); T("in.side", "x " + std::to_string(inside.count)); }
                T("in.about", skill ? reader.Help("skill_000", inside.id) : reader.About(inside.id));
                const auto all = reader.Fellows();
                for (size_t i = 0; i < all.size(); ++i) {
                    const auto p = "in.p." + std::to_string(i); const auto& a = all[i];
                    I(p + ".on", 1); T(p + ".name", a.name);
                    T(p + ".hp", "HP " + std::to_string(a.hp) + "/" + std::to_string(a.most)); I(p + ".hp.bar", a.hp * 1000 / std::max(a.most, 1));
                    T(p + ".sp", "SP " + std::to_string(a.sp) + "/" + std::to_string(a.most_sp)); I(p + ".sp.bar", a.sp * 1000 / std::max(a.most_sp, 1));
                }
                break;
            }
            case Inside::Gear: {
                I("in.gear", 1); T("in.name", People[inside.member]); T("in.side", "");
                for (int k = 0; k < 3; ++k) {
                    const auto p = "in.g." + std::to_string(k); const int id = reader.Worn(inside.member, k);
                    I(p + ".sel", k == inside.category); T(p + ".name", id ? reader.ItemName(id) : "Nothing"); T(p + ".values", id ? values(reader.ReadGear(id), nullptr) : ""); T(p + ".about", id ? reader.About(id) : "");
                }
                if (inside.id && inside.category >= 0 && inside.category < 3) {
                    const Gear now = reader.ReadGear(reader.Worn(inside.member, inside.category));
                    I("in.new", 1); T("in.new.name", reader.ItemName(inside.id)); T("in.new.values", values(reader.ReadGear(inside.id), &now)); T("in.new.about", reader.About(inside.id));
                }
                break;
            }
            case Inside::Sheet: {
                const Persona& who = inside.who;
                const bool own = inside.member == 1; // only the player's own equipment adds to what a Persona has
                I("in.sheet", 1); T("in.name", reader.PersonaName(who.id)); T("in.side", "Lv " + std::to_string(who.level));
                const auto stats = own ? reader.Stats(who) : who.stats;
                for (size_t k = 0; k < stats.size(); ++k) T("in.st." + std::to_string(k), std::to_string(stats[k]));
                const auto of = reader.PersonaAffinity(who.id);
                for (size_t k = 0; k < of.size(); ++k) { const auto n = std::to_string(k); T("in.a." + n, of[k]); I("in.wk." + n, of[k] == "Wk"); I("in.any." + n, of[k] != "Wk"); }
                const auto list = reader.Skills(who.skills, inside.member);
                for (size_t i = 0; i < list.size(); ++i) {
                    const auto p = "in.sk." + std::to_string(i);
                    I(p + ".on", 1); T(p + ".name", list[i].name); T(p + ".cost", list[i].Cost(reader.MaxHp(inside.member, inside.hp))); T(p + ".about", reader.Help("skill_000", list[i].id));
                    T(p + ".icon", row("56x56/c", std::to_string(SkillIcon(list[i].element))));
                }
                break;
            }
            case Inside::Link: {
                I("in.link", 1); T("in.name", size_t(inside.arcana) < std::size(arcana) ? arcana[inside.arcana] : "Social Link"); T("in.side", "Rank " + std::to_string(inside.rank));
                size_t n = 0;
                for (const auto& p : s.stock) if (n < 4 && reader.Arcana(p.id) == inside.arcana) {
                    const auto k = "in.l." + std::to_string(n++);
                    I(k + ".on", 1); T(k + ".name", reader.PersonaName(p.id)); T(k + ".lv", "Lv " + std::to_string(p.level)); T(k + ".pic", "module:p4g:persona/" + std::to_string(p.id) + "/370x370");
                }
                I(n ? "in.l.some" : "in.l.none", 1);
                break;
            }
            case Inside::Quests: {
                const auto& all = inside.quests; const auto open = size_t(std::ranges::count_if(all, [](const Quest& q) { return !q.done; }));
                T("in.name", "Quests"); T("in.side", std::to_string(open) + " open, " + std::to_string(all.size() - open) + " done");
                const auto names = reader.QuestNames(std::span(all).first(std::min<size_t>(all.size(), 10))); // shortcut: the first ten, no scrolling; more than ten open at once is rare
                I("in.q.none", names.empty());
                for (size_t i = 0; i < names.size(); ++i) {
                    const auto p = "in.q." + std::to_string(i); const Quest& q = all[i]; const bool sel = q.row == inside.row;
                    I(p + ".on", 1); I(p + ".sel", sel); I(p + ".done", q.done); I(p + ".new", q.fresh && !q.done); T(p + ".name", names[i]); T(p + ".no", (q.row < 9 ? "0" : "") + std::to_string(q.row + 1));
                }
                break;
            }
            case Inside::System: {
                static constexpr const char* names[]{"Settings", "Change Difficulty", "Suspend", "Load Data", "Return to Title", "Delete Data"};
                T("in.name", "System"); T("in.side", "");
                for (size_t i = 0; i < inside.entries.size(); ++i) if (!inside.deep || int(i) == inside.row) { // once one is open, only that one
                    const auto p = "in.o." + std::to_string(i);
                    I(p + ".on", 1); I(p + ".sel", int(i) == inside.row); T(p + ".name", names[inside.entries[i]]);
                }
                break;
            }
            case Inside::None: break;
            }
        }
        if (page == Forecast) {
            int n = 0;
            for (; n < ForecastDays && s.day + 1 + n <= 365; ++n) {
                const int d = s.day + 1 + n; const Date date = ToDate(d); const auto p = "day." + std::to_string(n);
                I(p + ".on", 1); T(p + ".date", row("190x44/l", Digits(Two(date.month) + "/" + Two(date.day), 227, 24)));
                T(p + ".wday", row("100x40/l", std::to_string(240 + date.weekday)));
                I(p + ".sunday", date.weekday == 0);
                for (const auto& [part, slot] : {std::pair{".am", 1}, {".pm", 4}}) {
                    const int w = reader.Weather(d, slot);
                    T(p + part, row("84x84/c", std::to_string(WeatherIcon(w)))); T(p + part + std::string(".name"), WeatherName(w));
                }
            }
            I("day.count", n);
        }
        if (page == Personas) {
            const int shown = picked >= 0 && size_t(picked) < s.stock.size() ? picked : s.selected;
            I("per.count", int64_t(s.stock.size()));
            for (size_t i = 0; i < s.stock.size(); ++i) {
                const auto p = (s.stock.size() > 8 ? "per." : "pev.") + std::to_string(i);
                I(p + ".on", 1); I(p + ".picked", int(i) == shown); I(p + ".used", int(i) == s.selected);
                T(p + ".name", reader.PersonaName(s.stock[i].id)); T(p + ".lv", "Lv " + std::to_string(s.stock[i].level));
            }
            if (!s.stock.empty() && !study.open) about(s.stock[size_t(shown)], "370x370", s);
        }
        return out;
    }
};
EdenDsmodBool Supports(const char* s) { return s && std::strcmp(s, Build) == 0 ? EDEN_DSMOD_TRUE : EDEN_DSMOD_FALSE; }
void* Create(const EdenDsmodHostApi* h, const char*) {
    if (!h || h->title_id != Title || !h->read_memory || !h->is_mapped || !h->publish_i64 || !h->publish_text) return nullptr;
    constexpr u8 expected[32]{0x66, 0xb2, 0xb6, 0xd5, 0x35, 0x49, 0xa6, 0x36, 0x4a, 0x43, 0xf6, 0x9e, 0x28, 0x2e, 0x38, 0x82, 0xf4, 0xd7, 0x02, 0x8e};
    if (std::memcmp(h->build_id, expected, 32)) return nullptr;
    try { return new Module(*h); } catch (...) { return nullptr; }
}
void Destroy(void* p) { delete static_cast<Module*>(p); }
void Sample(void* p, const EdenDsmodHostApi* h) {
    if (!p || !h) return;
    try { auto* m = static_cast<Module*>(p); m->host = *h; m->reader.host = *h; m->Sample(); } catch (...) {}
}
void Tick(void*, const EdenDsmodHostApi*) {}
void Configure(void* p, const EdenDsmodHostExtensions* ext) {
    if (p && ext && ext->version == EDEN_DSMOD_EXT_VERSION && ext->struct_size >= sizeof(*ext) && ext->abi_hash == EDEN_DSMOD_EXT_HASH)
        static_cast<Module*>(p)->ext = *ext;
}
EdenDsmodBool OnAction(void* p, const char* action, int64_t arg) {
    return p && action && static_cast<Module*>(p)->Action(action, arg) ? EDEN_DSMOD_TRUE : EDEN_DSMOD_FALSE;
}
EdenDsmodBool LoadImage(void* p, const EdenDsmodHostApi* h, const char* key, void* receiver, EdenDsmodImageSink sink) {
    try {
        if (!p || !h || !key || !sink || !h->read_romfs) return EDEN_DSMOD_FALSE;
        if (std::string_view{key} == "module:p4g_font") {
            p5r_font::Atlas atlas;
            if (!p4g_art::BuildFont(*h, atlas)) return EDEN_DSMOD_FALSE;
            sink(receiver, atlas.width, atlas.height, atlas.rgba.data(), atlas.rgba.size());
            return EDEN_DSMOD_TRUE;
        }
        p4g_art::Image image;
        if (uint32_t n{}; std::string_view{key}.starts_with("module:p4g:tunnel/") && p3p_art::Number(key + 18, 10, 9, n)) {
            const Reader reader{*h};
            if (n == 9) image = p4g_art::Library::TunnelLight(reader.TunnelLight());
            else { const Mesh m = reader.TunnelFrame(n); image = p4g_art::Library::TunnelFrame(m.points, m.corners); }
            sink(receiver, image.w, image.h, image.rgba.data(), image.rgba.size());
            return EDEN_DSMOD_TRUE;
        }
        if (!static_cast<Module*>(p)->art.Load(*h, key, image)) return EDEN_DSMOD_FALSE;
        sink(receiver, image.w, image.h, image.rgba.data(), image.rgba.size());
        return EDEN_DSMOD_TRUE;
    } catch (...) { return EDEN_DSMOD_FALSE; }
}
// The package's `font` file (magic "P4GFONT") stands for the metrics of the game's own font.
EdenDsmodBool DecodeFont(void* p, const uint8_t* bytes, size_t size, void* receiver, EdenDsmodFontSink sink) {
    try {
        p5r_font::Atlas atlas;
        if (!p || !sink || !bytes || size < 7 || std::memcmp(bytes, "P4GFONT", 7) || !p4g_art::BuildFont(static_cast<Module*>(p)->font_host, atlas))
            return EDEN_DSMOD_FALSE;
        std::vector<EdenDsmodFontGlyph> glyphs;
        {
            Module& m = *static_cast<Module*>(p);
            std::scoped_lock guard{m.letters_lock};
            for (size_t i = 0; i < m.letters.size() && i < atlas.glyphs.size(); ++i) m.letters[i] = float(atlas.glyphs[i].advance) * 5 / float(atlas.line_height);
        }
        for (const auto& g : atlas.glyphs) glyphs.push_back({g.x, g.y, g.w, g.h, g.bearing_x, g.bearing_y, g.advance});
        sink(receiver, atlas.line_height, p5r_font::FirstCodepoint, glyphs.data(), uint32_t(glyphs.size()));
        return EDEN_DSMOD_TRUE;
    } catch (...) { return EDEN_DSMOD_FALSE; }
}
const EdenDsmodModuleApi Api{EDEN_DSMOD_MODULE_ABI_VERSION, sizeof(EdenDsmodModuleApi), 0, EDEN_DSMOD_MODULE_ABI_HASH, Title,
    "Persona 4 Golden live companion", EDEN_DSMOD_CAP_NO_TICK_WHEN_HIDDEN | EDEN_DSMOD_CAP_EXTENSIONS | EDEN_DSMOD_CAP_ROMFS_READ,
    &Supports, &Create, &Destroy, &Sample, &Tick};
const EdenDsmodModuleExtensions Extensions{EDEN_DSMOD_EXT_VERSION, sizeof(EdenDsmodModuleExtensions), EDEN_DSMOD_EXT_HASH, &Configure, &OnAction, &LoadImage};
const EdenDsmodFontExtensions FontExtensions{EDEN_DSMOD_FONT_EXT_VERSION, sizeof(EdenDsmodFontExtensions), EDEN_DSMOD_FONT_EXT_HASH, &DecodeFont};
} // namespace
extern "C" __attribute__((visibility("default"))) const EdenDsmodModuleApi* eden_dsmod_get_module(uint32_t version, uint64_t hash) { return version == EDEN_DSMOD_MODULE_ABI_VERSION && hash == EDEN_DSMOD_MODULE_ABI_HASH ? &Api : nullptr; }
extern "C" __attribute__((visibility("default"))) const EdenDsmodModuleExtensions* eden_dsmod_get_extensions(uint32_t version, uint64_t hash) { return version == EDEN_DSMOD_EXT_VERSION && hash == EDEN_DSMOD_EXT_HASH ? &Extensions : nullptr; }
extern "C" __attribute__((visibility("default"))) const EdenDsmodFontExtensions* eden_dsmod_get_font_extensions(uint32_t version, uint64_t hash) { return version == EDEN_DSMOD_FONT_EXT_VERSION && hash == EDEN_DSMOD_FONT_EXT_HASH ? &FontExtensions : nullptr; }
