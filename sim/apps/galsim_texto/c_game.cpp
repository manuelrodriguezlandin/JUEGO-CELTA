// The C bridge of block 3 (galsim/c_game.h; ADR 0045, P1034): a galsim_game
// owns a TextGame and hands its texts to Unreal as they are written.
#include "galsim/c_game.h"

#include <algorithm>
#include <cstring>
#include <memory>
#include <new>
#include <optional>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include "galsim/assembly.hpp"
#include "galsim/calendar.hpp"
#include "galsim/agenda.hpp"
#include "galsim/c_world.hpp"
#include "galsim/larder.hpp"
#include "galsim/life.hpp"
#include "galsim/prestige.hpp"
#include "text_game.hpp"

namespace {

using galsim::text::TextGame;

struct Line {
    galsim_line info{};
    std::string text;
};

size_t copy_text(std::string_view text, char* out, size_t capacity) {
    if (out != nullptr && capacity > text.size()) {
        std::memcpy(out, text.data(), text.size());
        out[text.size()] = '\0';
    }
    return text.size();
}

void write_error(char* error, size_t capacity, std::string_view text) {
    if (error == nullptr || capacity == 0) return;
    const size_t n = text.size() < capacity - 1 ? text.size() : capacity - 1;
    std::memcpy(error, text.data(), n);
    error[n] = '\0';
}

galsim::text::GameOptions options_for(uint64_t seed, uint32_t flags, const char* data_dir) {
    galsim::text::GameOptions options;
    options.seed = seed;
    options.data_dir = data_dir;
    options.record_path.clear();  // the game writes no file
    // The same switches as galsim_world_create_game (P1034).
    options.founding.prestige = (flags & GALSIM_GAME_PRESTIGE) != 0U;
    options.founding.neighbours = (flags & GALSIM_GAME_NEIGHBOURS) != 0U;
    options.founding.conflicts = (flags & GALSIM_GAME_CONFLICTS) != 0U;
    options.founding.mountain = (flags & GALSIM_GAME_MOUNTAIN) != 0U;
    options.founding.larder = (flags & GALSIM_GAME_LARDER) != 0U;
    options.founding.trade = (flags & GALSIM_GAME_TRADE) != 0U;
    options.founding.outside = (flags & GALSIM_GAME_OUTSIDE) != 0U;
    options.founding.arrivals = (flags & GALSIM_GAME_ARRIVALS) != 0U;
    options.founding.neighbour_weddings = (flags & GALSIM_GAME_WEDDINGS) != 0U;
    options.details = (flags & GALSIM_GAME_TEST) != 0U;
    options.cards = (flags & GALSIM_GAME_CARDS) != 0U;  // ADR 0099: galsim_texto's card view
    options.founding.mode = (flags & GALSIM_GAME_LIFE) != 0U ? galsim::play_mode::kLife : galsim::play_mode::kCommon;
    return options;
}

}  // namespace

struct galsim_game {
    std::unique_ptr<TextGame> game;
    std::string data_dir;
    galsim_world view;  // the read-only view of galsim_game_world
    std::string text;   // what the last intro, execute or finish wrote
    // The last report split in lines, rebuilt when a new one is written.
    std::uint64_t split_report = 0;
    std::vector<Line> parts[GALSIM_REPORT_PARTS];
    std::uint32_t hidden = 0;
    // The warnings of the last day lived (read after each command that lived days).
    std::vector<TextGame::Warning> warnings;
    std::int64_t warnings_day = 0;
    std::uint32_t orders_sent = 0;  // block 4: orders the last command gave to the world
    // Block 5: the view of the day being lived (the copy), remade at each galsim_game_life_world.
    std::optional<galsim_world> life_view;
    // The last view of Una vida split in lines, rebuilt when a new one is written.
    std::uint64_t split_view = 0;
    std::vector<std::string> view_parts[GALSIM_VIEW_PARTS];

    galsim_game(std::unique_ptr<TextGame> g, std::string dir)
        : game(std::move(g)), data_dir(std::move(dir)), view{nullptr, game->bridge_world()} {}

    void split() {
        if (split_report == game->reports()) return;
        split_report = game->reports();
        const TextGame::ReportText& r = game->last_report();
        hidden = 0;
        std::size_t begin = 0;
        for (std::uint32_t part = 0; part < GALSIM_REPORT_PARTS; ++part) {
            std::vector<Line>& lines = parts[part];
            lines.clear();
            const std::size_t end = r.ends[part] < begin ? begin : r.ends[part];
            if (part == GALSIM_REPORT_NEWS) {
                for (const TextGame::NewsLine& n : r.news) {
                    const std::uint32_t flags = (n.shown ? GALSIM_LINE_SHOWN : 0U) | (n.kept ? GALSIM_LINE_KEPT : 0U) |
                                                (n.house ? GALSIM_LINE_HOUSE : 0U) | (n.joined >= 3 ? GALSIM_LINE_JOINED : 0U) |
                                                (static_cast<std::uint32_t>(n.block & 0xFU) << 8);  // P1297
                    lines.push_back(Line{galsim_line{n.day, flags, n.who}, n.text});
                    hidden += n.shown ? 0U : 1U;
                }
            } else {
                const std::string_view written = std::string_view(r.text).substr(begin, end - begin);
                std::size_t at = 0;
                while (at < written.size()) {
                    std::size_t nl = written.find('\n', at);
                    if (nl == std::string_view::npos) nl = written.size();
                    if (nl > at) lines.push_back(Line{galsim_line{r.day, GALSIM_LINE_SHOWN, 0}, std::string(written.substr(at, nl - at))});
                    at = nl + 1;
                }
            }
            begin = end;
        }
    }

    void split_life_view() {
        if (split_view == game->views()) return;
        split_view = game->views();
        const TextGame::ViewText& v = game->last_view();
        std::size_t begin = 0;
        for (std::uint32_t part = 0; part < GALSIM_VIEW_PARTS; ++part) {
            std::vector<std::string>& lines = view_parts[part];
            lines.clear();
            const std::size_t end = std::min(v.ends[part] < begin ? begin : v.ends[part], v.text.size());
            const std::string_view written = std::string_view(v.text).substr(begin, end - begin);
            std::size_t at = 0;
            while (at < written.size()) {
                std::size_t nl = written.find('\n', at);
                if (nl == std::string_view::npos) nl = written.size();
                if (nl > at) lines.emplace_back(written.substr(at, nl - at));
                at = nl + 1;
            }
            begin = end;
        }
    }

    // After a command: the warnings of the day just lived, if it lived any.
    void read_warnings(std::int64_t before) {
        const std::int64_t today = game->world().days_elapsed();
        if (today == before) return;
        warnings = game->warnings(false);
        warnings_day = today;
    }
};

extern "C" {

galsim_game* galsim_game_create(uint64_t seed, uint32_t flags, const char* data_dir, char* error, size_t error_capacity) {
    if (data_dir == nullptr) {
        write_error(error, error_capacity, "data_dir is NULL");
        return nullptr;
    }
    std::string why;
    std::unique_ptr<TextGame> game = TextGame::create(options_for(seed, flags, data_dir), why);
    if (game == nullptr) {
        write_error(error, error_capacity, why);
        return nullptr;
    }
    galsim_game* g = new (std::nothrow) galsim_game(std::move(game), data_dir);
    write_error(error, error_capacity, g != nullptr ? "" : "out of memory");
    return g;
}

galsim_game* galsim_game_load(const uint8_t* data, size_t size, const char* data_dir, char* error, size_t error_capacity) {
    if (data_dir == nullptr || (data == nullptr && size != 0)) {
        write_error(error, error_capacity, "data_dir or data is NULL");
        return nullptr;
    }
    // Only data_dir, record_path and details are taken from the options: the rest comes from the save.
    galsim::text::GameOptions options = options_for(0, 0, data_dir);
    std::string why;
    const auto* bytes = reinterpret_cast<const std::byte*>(data);
    std::unique_ptr<TextGame> game = TextGame::load(options, std::span<const std::byte>(bytes, size), why);
    if (game == nullptr) {
        write_error(error, error_capacity, why);
        return nullptr;
    }
    galsim_game* g = new (std::nothrow) galsim_game(std::move(game), data_dir);
    write_error(error, error_capacity, g != nullptr ? "" : "out of memory");
    return g;
}

size_t galsim_game_save(const galsim_game* game, uint8_t* out, size_t capacity) {
    if (game == nullptr) return 0;
    const std::vector<std::byte> bytes = game->game->save();
    if (out != nullptr && capacity >= bytes.size()) std::memcpy(out, bytes.data(), bytes.size());
    return bytes.size();
}

void galsim_game_destroy(galsim_game* game) { delete game; }

const galsim_world* galsim_game_world(galsim_game* game) {
    if (game == nullptr) return nullptr;
    // «cargar» replaces the game's systems (not the world's place): refresh them.
    game->view.set_systems(game->game->bridge_systems());
    return &game->view;
}

void galsim_game_intro(galsim_game* game) {
    if (game == nullptr) return;
    std::ostringstream out;
    const std::int64_t before = game->game->world().days_elapsed() - 1;  // the first day counts as lived
    game->game->intro(out);
    game->text = std::move(out).str();
    game->read_warnings(before);
}

int galsim_game_execute(galsim_game* game, const char* line) {
    if (game == nullptr || line == nullptr) return -1;
    std::ostringstream out;
    const std::int64_t before = game->game->world().days_elapsed();
    const std::size_t orders = game->game->recorded().size();
    const bool goes_on = game->game->execute(line, out);
    const std::size_t now = game->game->recorded().size();
    game->orders_sent = now > orders ? static_cast<std::uint32_t>(now - orders) : 0U;  // «cargar» may shrink it
    game->text = std::move(out).str();
    game->read_warnings(before);
    return goes_on ? 1 : 0;
}

void galsim_game_finish(galsim_game* game) {
    if (game == nullptr) return;
    std::ostringstream out;
    game->game->finish(out);
    game->text = std::move(out).str();
}

size_t galsim_game_text(const galsim_game* game, char* out, size_t capacity) {
    return game != nullptr ? copy_text(game->text, out, capacity) : 0;
}

int galsim_game_report(const galsim_game* game, galsim_report* out) {
    if (game == nullptr || out == nullptr || game->game->reports() == 0) return 0;
    auto* g = const_cast<galsim_game*>(game);  // the split is a cache of the last report
    g->split();
    galsim_report r{};
    r.day = game->game->last_report().day;
    r.from_day = game->game->last_report().from_day;
    r.number = game->game->reports();
    for (std::uint32_t part = 0; part < GALSIM_REPORT_PARTS; ++part) r.lines[part] = static_cast<uint32_t>(g->parts[part].size());
    r.hidden = g->hidden;
    *out = r;
    return 1;
}

size_t galsim_game_report_line(const galsim_game* game, uint32_t part, uint32_t index, galsim_line* info, char* out,
                               size_t capacity) {
    if (game == nullptr || part >= GALSIM_REPORT_PARTS || game->game->reports() == 0) return 0;
    auto* g = const_cast<galsim_game*>(game);
    g->split();
    if (index >= g->parts[part].size()) return 0;
    const Line& line = g->parts[part][index];
    if (info != nullptr) *info = line.info;
    return copy_text(line.text, out, capacity);
}

namespace {

// Decision 0102: news line `index` of the last report (the same list as GALSIM_REPORT_NEWS).
const TextGame::NewsLine* news_line(const galsim_game* game, uint32_t index) {
    if (game == nullptr || game->game->reports() == 0) return nullptr;
    const std::vector<TextGame::NewsLine>& news = game->game->last_report().news;
    return index < news.size() ? &news[index] : nullptr;
}

}  // namespace

int galsim_game_news(const galsim_game* game, uint32_t index, galsim_news* out) {
    const TextGame::NewsLine* n = news_line(game, index);
    if (n == nullptr || out == nullptr) return 0;
    galsim_news r{};
    r.first_day = n->first_day;
    r.last_day = n->last_day;
    const bool castro = !n->houses.empty() || !n->outside;
    r.flags = (TextGame::news_important(*n) ? GALSIM_NEWS_IMPORTANT : 0U) | (n->yours ? GALSIM_NEWS_YOURS : 0U) |
              (castro ? GALSIM_NEWS_CASTRO : 0U) | (n->outside ? GALSIM_NEWS_OUTSIDE : 0U) |
              (n->story != 0 ? GALSIM_NEWS_STORY : 0U);
    r.kind = n->kind;
    r.story = TextGame::news_case(*n);
    r.steps = n->steps.empty() ? 1U : static_cast<uint32_t>(n->steps.size());
    r.site = n->site;
    r.houses = static_cast<uint32_t>(n->houses.size());
    *out = r;
    return 1;
}

uint32_t galsim_game_news_houses(const galsim_game* game, uint32_t index, uint32_t* out, uint32_t capacity) {
    const TextGame::NewsLine* n = news_line(game, index);
    if (n == nullptr) return 0;
    for (std::size_t k = 0; out != nullptr && k < n->houses.size() && k < capacity; ++k) out[k] = n->houses[k];
    return static_cast<uint32_t>(n->houses.size());
}

size_t galsim_game_news_text(const galsim_game* game, uint32_t index, uint32_t what, char* out, size_t capacity) {
    const TextGame::NewsLine* n = news_line(game, index);
    if (n == nullptr) return 0;
    const TextGame& g = *game->game;
    switch (what) {
        case GALSIM_NEWS_TEXT_WORDS: return copy_text(n->steps.empty() ? g.news_words(*n) : n->steps.front().second, out, capacity);
        case GALSIM_NEWS_TEXT_WHEN: return copy_text(g.news_when(n->first_day, n->last_day), out, capacity);
        case GALSIM_NEWS_TEXT_TITLE: {
            const std::string title = g.news_story_title(*n);
            return copy_text(title.empty() ? g.news_words(*n) : title, out, capacity);
        }
        case GALSIM_NEWS_TEXT_STATE: return copy_text(g.news_story_state(*n), out, capacity);
        default: break;
    }
    if (what < GALSIM_NEWS_TEXT_STEP(0)) return 0;
    const std::size_t step = (what - GALSIM_NEWS_TEXT_STEP(0)) / 2;
    if (n->steps.empty()) {
        // A line of its own is its only step.
        if (step != 0) return 0;
        return copy_text((what & 1U) != 0 ? g.news_when(n->first_day, n->last_day) : g.news_words(*n), out, capacity);
    }
    if (step >= n->steps.size()) return 0;
    const auto& [day, words] = n->steps[step];
    return copy_text((what & 1U) != 0 ? g.news_when(day, day) : words, out, capacity);
}

uint32_t galsim_game_warning_count(const galsim_game* game) {
    return game != nullptr ? static_cast<uint32_t>(game->warnings.size()) : 0U;
}

int galsim_game_warning(const galsim_game* game, uint32_t index, galsim_warning* out) {
    if (game == nullptr || out == nullptr || index >= game->warnings.size()) return 0;
    const TextGame::Warning& w = game->warnings[index];
    galsim_warning r{};
    r.day = game->warnings_day;
    r.who = w.theft ? 0U : w.cut.who;
    r.cause = w.theft ? GALSIM_WARNING_THEFT : w.cause != 0 ? w.cause : w.cut.kind;
    r.detail = w.theft ? 0U : w.cut.detail;
    *out = r;
    return 1;
}

size_t galsim_game_warning_text(const galsim_game* game, uint32_t index, char* out, size_t capacity) {
    if (game == nullptr || index >= game->warnings.size()) return 0;
    return copy_text(game->warnings[index].words, out, capacity);
}

size_t galsim_game_sheet(galsim_game* game, uint32_t kind, uint32_t id, char* out, size_t capacity) {
    if (game == nullptr) return 0;
    TextGame& t = *game->game;
    std::ostringstream text;
    bool any = false;
    switch (kind) {
        case GALSIM_SHEET_PERSON: any = t.person_sheet(id, text); break;
        case GALSIM_SHEET_HOUSE: any = t.house_sheet(id, text); break;
        case GALSIM_SHEET_LARDER: any = !t.life_mode() && t.larder_sheet(id, text); break;
        case GALSIM_PANEL_THEFTS:
            // Also in Una vida (P1449): who heads the house robbed looks into them.
            any = t.life_mode() == (t.led() != galsim::kNobody) && t.thefts_sheet(text);
            break;
        case GALSIM_PANEL_ME:
        case GALSIM_PANEL_HOME:
        case GALSIM_PANEL_KNOWN:
            // The person lived, in Una vida or led from El común: her own commands (read only).
            if (t.led() == galsim::kNobody) return 0;
            any = t.execute(kind == GALSIM_PANEL_ME ? "yo" : kind == GALSIM_PANEL_HOME ? "casa" : "sabes", text);
            break;
        case GALSIM_SHEET_HERD: any = !t.life_mode() && t.herd_sheet(id, text); break;
        default: {
            // The panels are the text's own commands (read only), in El común without a led person.
            const char* command = nullptr;
            switch (kind) {
                case GALSIM_SHEET_WORK: command = "obra"; break;
                case GALSIM_PANEL_PEOPLE: command = "gente"; break;
                case GALSIM_PANEL_HERD: command = "ganado"; break;
                case GALSIM_PANEL_LARDER: command = "despensa tabla"; break;  // despensa v2: «despensa» is the cards now
                case GALSIM_PANEL_COMMONS: command = "despensa castro"; break;
                case GALSIM_PANEL_MOUNTAIN: command = "monte"; break;
                case GALSIM_PANEL_ZONES: command = "zonas"; break;
                case GALSIM_PANEL_WORKS: command = "obras"; break;
                case GALSIM_PANEL_SKILLS: command = "oficios"; break;
                case GALSIM_PANEL_ASSEMBLY: command = "asamblea"; break;
                case GALSIM_PANEL_ORDERS: command = "mis-ordenes"; break;
                case GALSIM_PANEL_PLAN: command = "plan"; break;
                case GALSIM_PANEL_SITES: command = "sitios"; break;
                default: return 0;
            }
            if (t.led() != galsim::kNobody || t.life_mode()) return 0;
            std::string line = command;
            if (kind == GALSIM_SHEET_WORK) line += " " + std::to_string(id);
            const std::size_t reports = t.reports();
            (void)t.execute(line, text);
            any = t.reports() == reports;  // a view never writes a report
            break;
        }
    }
    if (!any) return 0;
    std::string s = std::move(text).str();
    while (!s.empty() && s.back() == '\n') s.pop_back();
    return copy_text(s, out, capacity);
}

uint32_t galsim_game_orders_sent(const galsim_game* game) { return game != nullptr ? game->orders_sent : 0U; }

uint32_t galsim_game_order_count(const galsim_game* game) {
    return game != nullptr ? static_cast<uint32_t>(game->game->recorded().size()) : 0U;
}

int galsim_game_command(const galsim_game* game, galsim_command* out) {
    if (game == nullptr || out == nullptr) return 0;
    const TextGame& t = *game->game;
    const galsim::PrestigeSystem* prestige = t.bridge_systems().prestige;
    const galsim::CastroPrestige* c = prestige != nullptr ? prestige->castro(t.castro()) : nullptr;
    if (c == nullptr) return 0;
    galsim_command r{};
    // As the bar (prestige_bar): what is left today.
    r.prestige = std::min<std::int32_t>(c->prestige, prestige->available(t.world(), t.castro()));
    r.mean_trust = c->mean_trust;
    r.rank = c->rank;
    r.rival = c->rival;
    *out = r;
    return 1;
}

uint32_t galsim_game_site_houses(const galsim_game* game, uint32_t* out, uint32_t capacity) {
    if (game == nullptr) return 0;
    const std::vector<TextGame::SiteCardLine> card = game->game->site_card();
    for (std::size_t i = 0; out != nullptr && i < card.size() && i < capacity; ++i) out[i] = card[i].house;
    return static_cast<uint32_t>(card.size());
}

uint32_t galsim_game_sites(const galsim_game* game, uint32_t house, galsim_site* out, uint32_t capacity) {
    if (game == nullptr || house == 0) return 0;
    const TextGame& t = *game->game;
    std::vector<galsim::PersonId> by;
    const std::vector<galsim::ConstructionSystem::SiteValue> values = t.site_view(house, &by);
    const galsim::ConstructionSystem* construction = t.bridge_systems().construction;
    for (std::size_t i = 0; out != nullptr && construction != nullptr && i < values.size() && i < capacity; ++i) {
        const galsim::ConstructionSystem::SiteValue& v = values[i];
        const galsim::BuildSite& s = construction->data().sites[v.site];
        galsim_site r{};
        r.site = static_cast<uint32_t>(v.site + 1);
        r.x_dm = s.x_dm;
        r.y_dm = s.y_dm;
        r.diameter_dm = static_cast<uint32_t>(s.max_diameter_dm);
        r.free = by[i] != galsim::kNobody ? static_cast<uint8_t>(GALSIM_SITE_TAKEN) : v.free;
        r.state = v.state;
        r.reason = v.reason;
        r.rank = v.rank;
        r.chosen_by = by[i];
        out[i] = r;
    }
    return static_cast<uint32_t>(values.size());
}

size_t galsim_game_site_sheet(const galsim_game* game, uint32_t house, uint32_t site, char* out, size_t capacity) {
    if (game == nullptr || site == 0) return 0;
    std::ostringstream text;
    if (!game->game->site_sheet(house, site - 1, text)) return 0;
    std::string s = std::move(text).str();
    while (!s.empty() && s.back() == '\n') s.pop_back();
    return copy_text(s, out, capacity);
}

size_t galsim_game_site_label(uint32_t what, char* out, size_t capacity) {
    if (what >= GALSIM_SITE_LABEL_STATE) {
        if (what - GALSIM_SITE_LABEL_STATE > GALSIM_SITE_BAD) return 0;
        return copy_text(TextGame::site_state_word(static_cast<std::uint8_t>(what - GALSIM_SITE_LABEL_STATE)), out, capacity);
    }
    if (what > GALSIM_SITE_STONE && what != GALSIM_SITE_NO_REASON) return 0;
    return copy_text(TextGame::site_reason_word(static_cast<std::uint8_t>(what)), out, capacity);
}

uint32_t galsim_game_zones(const galsim_game* game, galsim_zone* out, uint32_t capacity) {
    if (game == nullptr) return 0;
    const std::vector<TextGame::ZoneMark> marks = game->game->zone_marks();
    for (std::size_t i = 0; out != nullptr && i < marks.size() && i < capacity; ++i) {
        out[i] = {marks[i].id, marks[i].house, marks[i].kind, marks[i].site, marks[i].people, static_cast<uint8_t>(marks[i].stopped ? 1 : 0)};
    }
    return static_cast<uint32_t>(marks.size());
}

uint32_t galsim_game_zone_kinds(const galsim_game* game, uint32_t site) {
    return game != nullptr && site < 256U ? game->game->zone_kinds_open(static_cast<std::uint8_t>(site)) : 0;
}

size_t galsim_game_zone_text(const galsim_game* game, uint32_t what, uint32_t index, char* out, size_t capacity) {
    const galsim::ZonesSystem* zones = game != nullptr ? game->game->bridge_systems().zones : nullptr;
    if (zones == nullptr) return 0;
    const galsim::ZonesData& d = zones->data();
    if (what == GALSIM_ZONE_TEXT_KIND) return index < d.kinds.size() ? copy_text(d.kinds[index].name, out, capacity) : 0;
    if (what == GALSIM_ZONE_TEXT_WORD) return index < d.kinds.size() ? copy_text(d.kinds[index].id, out, capacity) : 0;
    if (what == GALSIM_ZONE_TEXT_HOUSE) return copy_text(game->game->zone_house_words(index), out, capacity);
    if (index >= d.sites.size()) return 0;
    if (what == GALSIM_ZONE_TEXT_NAME) return copy_text(d.sites[index].name, out, capacity);
    return what == GALSIM_ZONE_TEXT_SHEET ? copy_text(game->game->zone_site_sheet(static_cast<std::uint8_t>(index)), out, capacity) : 0;
}

uint32_t galsim_game_errands(const galsim_game* game, uint32_t site, uint32_t* out, uint32_t capacity) {
    if (game == nullptr) return 0;
    const std::vector<std::uint32_t> codes = game->game->errand_codes(site);
    for (std::size_t i = 0; out != nullptr && i < codes.size() && i < capacity; ++i) out[i] = codes[i];
    return static_cast<uint32_t>(codes.size());
}

size_t galsim_game_errand_text(const galsim_game* game, uint32_t what, uint32_t errand, uint32_t person, char* out, size_t capacity) {
    return game != nullptr ? copy_text(game->game->errand_words(what, errand, person), out, capacity) : 0;
}

size_t galsim_game_rank_label(uint32_t rank, char* out, size_t capacity) {
    if (rank > GALSIM_RANK_COMMAND) return 0;
    return copy_text(galsim::text::rank_words(static_cast<std::uint8_t>(rank)), out, capacity);
}

uint32_t galsim_game_larder(const galsim_game* game, galsim_larder_house* out, uint32_t capacity) {
    if (game == nullptr) return 0;
    const TextGame& t = *game->game;
    const galsim::LarderSystem* larder = t.bridge_systems().larder;
    if (t.life_mode() || larder == nullptr || !larder->enabled_for(t.castro()) || larder->castro(t.castro()) == nullptr) return 0;
    const std::span<const galsim::LarderHouse> houses = larder->houses(t.castro());
    for (std::size_t i = 0; out != nullptr && i < houses.size() && i < capacity; ++i) {
        galsim_larder_house r{};
        r.house = houses[i].house;
        r.members = static_cast<uint32_t>(houses[i].members.size());
        for (std::size_t k = 0; k < GALSIM_LARDER_THINGS; ++k) r.light[k] = houses[i].colour[k];
        out[i] = r;
    }
    return static_cast<uint32_t>(houses.size());
}

namespace {
const galsim::AssemblySystem* assembly_of(const galsim_game* game) {
    return game != nullptr ? game->game->bridge_systems().assembly : nullptr;
}
}  // namespace

namespace {
// P1819: the catalogue holds only the proposals offered (galsim::proposal_offered),
// in file order; `index` counts those.
const galsim::Proposal* offered_proposal(const galsim::AssemblySystem* a, uint32_t index) {
    if (a == nullptr) return nullptr;
    for (const galsim::Proposal& p : a->data().proposals) {
        if (!galsim::proposal_offered(p.kind)) continue;
        if (index-- == 0) return &p;
    }
    return nullptr;
}
}  // namespace

uint32_t galsim_game_proposal_count(const galsim_game* game) {
    const galsim::AssemblySystem* a = assembly_of(game);
    if (a == nullptr) return 0U;
    uint32_t n = 0;
    for (const galsim::Proposal& p : a->data().proposals) n += galsim::proposal_offered(p.kind) ? 1U : 0U;
    return n;
}

int galsim_game_proposal(const galsim_game* game, uint32_t index, galsim_proposal* out) {
    const galsim::AssemblySystem* a = assembly_of(game);
    const galsim::Proposal* offered = offered_proposal(a, index);
    if (offered == nullptr || out == nullptr) return 0;
    const galsim::Proposal& p = *offered;
    const galsim::World& w = game->game->world();
    galsim_proposal r{};
    r.kind = p.kind;
    r.options = static_cast<uint32_t>(p.options.size());
    r.default_option = static_cast<uint32_t>(p.default_option);
    r.next_assembly = a->next_assembly_day(w, w.days_elapsed());
    if (r.next_assembly >= 0) {
        const galsim::Season season =
            galsim::season_of(galsim::date_from_days(w.config().start_year, r.next_assembly).day_of_year);
        r.in_season = p.in_season(season) ? 1U : 0U;
    }
    *out = r;
    return 1;
}

size_t galsim_game_proposal_text(const galsim_game* game, uint32_t index, uint32_t what, char* out, size_t capacity) {
    const galsim::Proposal* offered = offered_proposal(assembly_of(game), index);
    if (offered == nullptr) return 0;
    const galsim::Proposal& p = *offered;
    if (what == GALSIM_PROPOSAL_KEY) return copy_text(p.id, out, capacity);
    if (what == GALSIM_PROPOSAL_NAME) return copy_text(p.name, out, capacity);
    const uint32_t option = what & 0xFFU;
    if (option >= p.options.size()) return 0;
    if ((what & ~0xFFU) == GALSIM_OPTION_LETTER) return copy_text(p.options[option].id, out, capacity);
    if ((what & ~0xFFU) == GALSIM_OPTION_TEXT) return copy_text(p.options[option].text, out, capacity);
    return 0;
}

}  // extern "C"

// ---- Despensa v2, D5: the larder's views of the text (TextGame::larder_*),
// copied field by field (Unreal gets the figures and the words of the text).
namespace {

constexpr unsigned u(std::size_t v) { return static_cast<unsigned>(v); }
static_assert(GALSIM_LARDER_STATES == u(galsim::larder_code::kStates) && GALSIM_LARDER_SPARE == u(galsim::larder_code::kSpare));
static_assert(GALSIM_LARDER_FOOD == u(galsim::larder_code::kCatFood) && GALSIM_LARDER_WORKS == u(galsim::larder_code::kCatWorks));
static_assert(GALSIM_LARDER_UNIT_PERSON == u(TextGame::kUnitPerson) && GALSIM_LARDER_UNIT_DAYS == u(TextGame::kUnitDays) &&
              GALSIM_LARDER_UNIT_LOADS == u(TextGame::kUnitLoads));
static_assert(GALSIM_LARDER_ITEM_PILE == u(TextGame::kItemPile) && GALSIM_LARDER_ITEM_SEED == u(TextGame::kItemSeed) &&
              GALSIM_LARDER_ITEM_SPECIES == u(TextGame::kItemSpecies) && GALSIM_LARDER_PARTS == u(TextGame::kBarParts));
static_assert(GALSIM_LARDER_PART_KNOWN == u(TextGame::kPartKnown) && GALSIM_LARDER_PART_SOWN == u(TextGame::kPartSown) &&
              GALSIM_LARDER_PART_NONE == u(TextGame::kPartNone));

// The larder answers in El común, once it has a day.
const TextGame* larder_game(const galsim_game* game) {
    if (game == nullptr) return nullptr;
    const TextGame& t = *game->game;
    const galsim::LarderSystem* larder = t.bridge_systems().larder;
    if (t.life_mode() || larder == nullptr || !larder->enabled_for(t.castro()) || larder->castro(t.castro()) == nullptr) return nullptr;
    return &t;
}

bool chart_unit(uint32_t unit) { return unit == GALSIM_LARDER_UNIT_KG || unit == GALSIM_LARDER_UNIT_PERSON || unit == GALSIM_LARDER_UNIT_DAYS; }

template <class T, class F>
uint32_t copy_out(const std::vector<T>& views, F&& convert, std::invoke_result_t<F, const T&>* out, uint32_t capacity) {
    for (std::size_t i = 0; out != nullptr && i < views.size() && i < capacity; ++i) out[i] = convert(views[i]);
    return static_cast<uint32_t>(views.size());
}

}  // namespace

extern "C" {

int galsim_game_larder_card(const galsim_game* game, uint32_t category, galsim_larder_card* out) {
    const TextGame* t = larder_game(game);
    if (t == nullptr || out == nullptr) return 0;
    for (const TextGame::LarderCardView& v : t->larder_card_views()) {
        if (v.category != category) continue;
        galsim_larder_card r{};
        r.category = v.category;
        r.state = v.state;
        r.unit = v.unit;
        r.flags = (v.approx ? GALSIM_LARDER_CARD_APPROX : 0U) | (v.counts ? GALSIM_LARDER_CARD_COUNTS : 0U) |
                  (v.arrow ? GALSIM_LARDER_CARD_ARROW : 0U) | (v.stopped ? GALSIM_LARDER_CARD_STOPPED : 0U);
        r.amount = v.amount;
        r.per_day = v.per_day;
        r.runs_out = v.runs_out;
        for (std::size_t s = 0; s < GALSIM_LARDER_STATES; ++s) r.houses[s] = v.houses[s];
        *out = r;
        return 1;
    }
    return 0;
}

int galsim_game_larder_thing(const galsim_game* game, uint32_t thing, galsim_larder_thing* out) {
    const TextGame* t = larder_game(game);
    if (t == nullptr || out == nullptr || thing >= galsim::larder_code::kThings) return 0;
    const galsim::LarderCastro& c = *t->bridge_systems().larder->castro(t->castro());
    galsim_larder_thing r{};
    r.thing = thing;
    r.state = c.state[thing];
    r.amount = c.amount[thing];
    for (std::size_t i = 0; i < 4; ++i) r.line[i] = c.lines[thing].at[i] == galsim::larder_rules::kNoLine ? -1 : c.lines[thing].at[i];
    for (std::size_t s = 0; s < GALSIM_LARDER_STATES; ++s) r.houses[s] = c.houses_in[thing][s];
    *out = r;
    return 1;
}

uint32_t galsim_game_larder_items(const galsim_game* game, uint32_t category, galsim_larder_item* out, uint32_t capacity) {
    const TextGame* t = larder_game(game);
    if (t == nullptr || category >= GALSIM_LARDER_CATEGORIES) return 0;
    return copy_out(
        t->larder_items(static_cast<std::uint8_t>(category)),
        [](const TextGame::LarderItemView& v) {
            galsim_larder_item r{};
            r.item = v.item;
            r.unit = v.unit;
            r.state = v.state;
            r.flags = (v.approx ? GALSIM_LARDER_ITEM_APPROX : 0U) | (v.arrow ? GALSIM_LARDER_ITEM_ARROW : 0U) |
                      (v.sown ? GALSIM_LARDER_ITEM_SOWN : 0U) | (v.stopped ? GALSIM_LARDER_ITEM_STOPPED : 0U);
            r.amount = v.amount;
            r.exact = v.exact;
            r.per_day = v.per_day;
            for (std::size_t i = 0; i < 4; ++i) r.line[i] = v.line[i];
            return r;
        },
        out, capacity);
}

uint32_t galsim_game_larder_bars(const galsim_game* game, uint32_t category, galsim_larder_bar* out, uint32_t capacity) {
    const TextGame* t = larder_game(game);
    if (t == nullptr || category > GALSIM_LARDER_HERD) return 0;
    return copy_out(
        t->larder_bars(static_cast<std::uint8_t>(category)),
        [](const TextGame::LarderBarView& v) {
            galsim_larder_bar r{};
            r.house = v.house;
            r.members = v.members;
            r.state = v.state;
            r.flags = (v.known ? GALSIM_LARDER_BAR_KNOWN : 0U) | (v.drawn ? GALSIM_LARDER_BAR_DRAWN : 0U) |
                      (v.almost ? GALSIM_LARDER_BAR_ALMOST : 0U);
            r.amount = v.amount;
            r.just = v.just;
            r.margin = v.margin;
            r.slack = v.slack;
            for (std::size_t i = 0; i < GALSIM_LARDER_PARTS; ++i) {
                r.part[i] = v.part[i];
                r.part_hi[i] = v.part_hi[i];
                r.part_state[i] = v.part_state[i];
                r.part_flags[i] = v.part_flags[i];
            }
            return r;
        },
        out, capacity);
}

uint32_t galsim_game_larder_series(const galsim_game* game, uint32_t house, uint32_t resolution, uint32_t unit,
                                   galsim_larder_point* out, uint32_t capacity) {
    const TextGame* t = larder_game(game);
    if (t == nullptr || resolution > GALSIM_LARDER_WEEKLY || !chart_unit(unit)) return 0;
    return copy_out(
        t->larder_series(house, resolution == GALSIM_LARDER_WEEKLY, static_cast<std::uint8_t>(unit)),
        [](const TextGame::LarderPointView& v) {
            galsim_larder_point r{};
            r.day = v.day;
            r.value = v.value;
            r.seen = v.seen;
            r.seen_hi = v.seen_hi;
            for (std::size_t i = 0; i < 4; ++i) {
                r.line[i] = v.line[i];
                r.line_kcal[i] = v.line_kcal[i];
            }
            r.kcal = v.kcal;
            r.need_kcal = v.need_kcal;
            r.people = v.people;
            r.state = v.state;
            r.flags = static_cast<uint8_t>((v.harvest ? GALSIM_LARDER_POINT_HARVEST : 0U) | (v.range ? GALSIM_LARDER_POINT_RANGE : 0U));
            r.wood_state = v.wood_state;
            r.stone_state = v.stone_state;
            r.wood_days = v.wood_days;
            r.stone_loads = v.stone_loads;
            return r;
        },
        out, capacity);
}

uint32_t galsim_game_larder_counts(const galsim_game* game, uint32_t category, uint32_t resolution, galsim_larder_count* out,
                                   uint32_t capacity) {
    const TextGame* t = larder_game(game);
    if (t == nullptr || category > GALSIM_LARDER_HERD || resolution > GALSIM_LARDER_WEEKLY) return 0;
    return copy_out(
        t->larder_counts(static_cast<std::uint8_t>(category), resolution == GALSIM_LARDER_WEEKLY),
        [](const TextGame::LarderCountView& v) {
            galsim_larder_count r{};
            r.day = v.day;
            for (std::size_t s = 0; s < GALSIM_LARDER_STATES; ++s) {
                r.houses[s] = v.houses[s];
                r.people[s] = v.people[s];
            }
            r.castro_state = v.castro_state;
            return r;
        },
        out, capacity);
}

uint32_t galsim_game_larder_pulls(const galsim_game* game, uint32_t category, uint32_t span_days, galsim_larder_pull* out,
                                  uint32_t capacity) {
    const TextGame* t = larder_game(game);
    if (t == nullptr || category > GALSIM_LARDER_HERD) return 0;
    return copy_out(
        t->larder_pulls(static_cast<std::uint8_t>(category), span_days),
        [](const TextGame::LarderPullView& v) {
            galsim_larder_pull r{};
            r.house = v.house;
            r.line = v.line;
            r.from_day = v.from_day;
            r.change = v.change;
            r.slack_from = v.slack_from;
            r.slack_to = v.slack_to;
            return r;
        },
        out, capacity);
}

int galsim_game_larder_projection(const galsim_game* game, uint32_t house, uint32_t unit, galsim_larder_projection* out) {
    const TextGame* t = larder_game(game);
    if (t == nullptr || out == nullptr || !chart_unit(unit)) return 0;
    const TextGame::LarderAheadView v = t->larder_ahead(house, static_cast<std::uint8_t>(unit));
    if (!v.on) return 0;
    galsim_larder_projection r{};
    r.day = v.day;
    for (std::size_t k = 0; k < GALSIM_LARDER_AHEAD && k < v.lo.size(); ++k) {
        r.lo[k] = v.lo[k];
        r.hi[k] = v.hi[k];
        r.seen_lo[k] = v.seen_lo[k];
        r.seen_hi[k] = v.seen_hi[k];
    }
    for (std::size_t i = 0; i < 4; ++i) r.line_kcal[i] = v.lines.at[i] == galsim::larder_rules::kNoLine ? -1 : v.lines.at[i];
    r.state_lo = v.state_lo;
    r.state_hi = v.state_hi;
    r.known = v.known;
    *out = r;
    return 1;
}

size_t galsim_game_larder_text(const galsim_game* game, uint32_t what, uint32_t category, uint32_t index, char* out,
                               size_t capacity) {
    const TextGame* t = larder_game(game);
    if (t == nullptr) return 0;
    const auto cat = static_cast<std::uint8_t>(category);
    switch (what) {
        case GALSIM_LARDER_TEXT_STATE: {
            const uint32_t state = index & ~GALSIM_LARDER_UNSURE;
            if (state >= GALSIM_LARDER_STATES) return 0;
            return copy_text(t->larder_state_word(static_cast<std::uint8_t>(state), (index & GALSIM_LARDER_UNSURE) == 0), out, capacity);
        }
        case GALSIM_LARDER_TEXT_STATE_LOWER:
            return index < GALSIM_LARDER_STATES ? copy_text(t->larder_state_lower(static_cast<std::uint8_t>(index)), out, capacity) : 0;
        case GALSIM_LARDER_TEXT_CATEGORY:
            return category < GALSIM_LARDER_CATEGORIES ? copy_text(t->larder_category_label(cat), out, capacity) : 0;
        case GALSIM_LARDER_TEXT_CARD:
        case GALSIM_LARDER_TEXT_CARD_HOUSES:
        case GALSIM_LARDER_TEXT_CARD_WORD:
            for (const TextGame::LarderCardView& v : t->larder_card_views()) {
                if (v.category != category) continue;
                return copy_text(what == GALSIM_LARDER_TEXT_CARD ? v.text : what == GALSIM_LARDER_TEXT_CARD_WORD ? v.word : v.houses_text,
                                 out, capacity);
            }
            return 0;
        case GALSIM_LARDER_TEXT_ITEM_NAME:
        case GALSIM_LARDER_TEXT_ITEM_AMOUNT:
        case GALSIM_LARDER_TEXT_ITEM_GOES: {
            if (category >= GALSIM_LARDER_CATEGORIES) return 0;
            const std::vector<TextGame::LarderItemView> items = t->larder_items(cat);
            if (index >= items.size()) return 0;
            const TextGame::LarderItemView& v = items[index];
            return copy_text(what == GALSIM_LARDER_TEXT_ITEM_NAME     ? v.name
                             : what == GALSIM_LARDER_TEXT_ITEM_AMOUNT ? v.amount_text
                                                                      : v.goes_text,
                             out, capacity);
        }
        case GALSIM_LARDER_TEXT_BAR_NAME:
        case GALSIM_LARDER_TEXT_BAR_CELL:
        case GALSIM_LARDER_TEXT_BAR_SLACK: {
            if (category > GALSIM_LARDER_HERD) return 0;
            const std::vector<TextGame::LarderBarView> bars = t->larder_bars(cat);
            if (index >= bars.size()) return 0;
            const TextGame::LarderBarView& v = bars[index];
            return copy_text(what == GALSIM_LARDER_TEXT_BAR_NAME ? v.name : what == GALSIM_LARDER_TEXT_BAR_CELL ? v.cell : v.slack_text, out,
                             capacity);
        }
        case GALSIM_LARDER_TEXT_HOUSE: return index != 0 ? copy_text(t->larder_house_label(index), out, capacity) : 0;
        case GALSIM_LARDER_TEXT_HARVEST: return copy_text(t->larder_harvest_text(), out, capacity);
        case GALSIM_LARDER_TEXT_AHEAD: {
            const TextGame::LarderAheadView v = t->larder_ahead(index, TextGame::kUnitKg);
            return v.on ? copy_text(v.words, out, capacity) : 0;
        }
        case GALSIM_LARDER_TEXT_AHEAD_NOTE: return copy_text(TextGame::larder_ahead_note(), out, capacity);
        case GALSIM_LARDER_TEXT_DAY: return copy_text(t->larder_day_label(static_cast<std::int64_t>(index)), out, capacity);
        case GALSIM_LARDER_TEXT_RAYAS: return copy_text(t->larder_rayas_text(index), out, capacity);
        default: return 0;
    }
}

}  // extern "C"

namespace {

using galsim::LifeSystem;

// The day being lived in Una vida, or in a person led in El común («llevar»): the copy and its life system (null with nobody led).
struct LifeNow {
    const galsim::World* copy = nullptr;
    const LifeSystem* life = nullptr;
    bool today = false;  // the approaches and chats of the life system are of the copy's day
};

// Una vida, or somebody led in El común: there is a day lived to read.
bool lived(const TextGame& t) { return t.life_mode() || t.led() != galsim::kNobody; }

LifeNow life_now(const TextGame& t) {
    LifeNow n;
    if (t.led() == galsim::kNobody || t.life_copy() == nullptr) return n;
    n.copy = t.life_copy();
    n.life = t.life_systems().life;
    n.today = n.life != nullptr && n.life->today_day() == n.copy->days_elapsed();
    return n;
}

// Who came up in the slot being lived, in the order the slot says them.
std::vector<LifeSystem::Approach> slot_approaches(const TextGame& t, const LifeNow& n) {
    std::vector<LifeSystem::Approach> list;
    // P1166: at the stop before leaving for a visit, the evening (who is there, the chats) has not come yet.
    if (!n.today || t.living_slot() >= galsim::agenda_code::kSlots || t.visit_leaving()) return list;
    for (const LifeSystem::Approach& a : n.life->today()) {
        if (a.slot == t.living_slot()) list.push_back(a);
    }
    return list;
}

// The chats she has heard today (their number is their place in the list, as «responder»).
std::span<const LifeSystem::TalkLine> heard_talks(const TextGame& t, const LifeNow& n) {
    if (!n.today) return {};
    const std::span<const LifeSystem::TalkLine> talks = n.life->talks();
    std::size_t heard = 0;
    const std::size_t slot = t.living_slot() - (t.visit_leaving() ? 1U : 0U);
    while (heard < talks.size() && talks[heard].slot <= slot) ++heard;
    return talks.first(heard);
}

// Bits of the answers the text lists for a chat (an answer not open is not listed, Q2-3).
uint32_t open_answers(const TextGame& t, const LifeSystem::TalkLine& line) {
    if (line.topic == galsim::talk_topic::kNone) return 0;
    uint32_t bits = 0;
    for (std::size_t a = 0; a < 3; ++a) bits |= t.talk_answer(line, a).empty() ? 0U : 1U << a;
    return bits;
}

// The chat of an approach with a topic: the first of its slot (as chat_phrase), or none.
std::size_t approach_talk(const LifeNow& n, const LifeSystem::Approach& a) {
    const std::span<const LifeSystem::TalkLine> talks = n.life->talks();
    if (a.motive != galsim::approach_code::kChat || a.detail != galsim::chat_code::kTopic) return talks.size();
    for (std::size_t i = 0; i < talks.size(); ++i) {
        if (talks[i].slot == a.slot) return i;
    }
    return talks.size();
}

bool food_asked(const TextGame& t, const LifeNow& n) {
    if (!n.today) return false;
    for (const LifeSystem::Approach& a : n.life->today()) {
        if (a.motive == galsim::approach_code::kFood && a.slot <= t.living_slot()) return true;
    }
    return false;
}

}  // namespace

extern "C" {

int galsim_game_life(const galsim_game* game, galsim_life* out) {
    if (game == nullptr || out == nullptr || !lived(*game->game)) return 0;
    const TextGame& t = *game->game;
    galsim_life r{};
    r.site = GALSIM_NO_SITE;
    const LifeNow n = life_now(t);
    if (n.copy == nullptr) {
        r.day = t.world().days_elapsed();
        r.flags = GALSIM_LIFE_CHOOSING;
        r.cards = static_cast<uint32_t>(t.life_cards().size());
        *out = r;
        return 1;
    }
    const std::size_t slot = std::min<std::size_t>(t.living_slot(), galsim::agenda_code::kSlots);
    r.day = n.copy->days_elapsed();
    r.person = t.led();
    r.slot = static_cast<uint32_t>(slot);
    const galsim::CastroSetup& systems = t.life_systems();
    if (slot < galsim::agenda_code::kSlots && systems.agenda != nullptr) {
        if (const galsim::SlotPlan* p = systems.agenda->plan(t.led(), slot); p != nullptr) {
            r.activity = p->activity;
            r.place = p->place;
            r.secondary = p->secondary;
        }
        if (slot < 2 && systems.zones != nullptr) r.site = systems.zones->site_of_slot(t.led(), slot);
    }
    if (n.life != nullptr && slot == galsim::agenda_code::kEvening) {
        const LifeSystem::VisitDay& v = n.life->visit_today();
        if (v.day == n.copy->days_elapsed() && v.went && v.host != galsim::kNobody) r.visiting = v.host;
    }
    const TextGame::ViewText& view = t.last_view();
    r.flags |= t.life_mode() ? 0U : GALSIM_LIFE_COMMON;
    r.flags |= t.visit_leaving() ? GALSIM_LIFE_LEAVING : 0U;
    r.flags |= t.views() > 0 && view.lead_stop && view.day == r.day && view.slot == slot ? GALSIM_LIFE_LEAD_STOP : 0U;
    r.flags |= n.copy->people().all()[t.led() - 1].is_dead() ? GALSIM_LIFE_DEAD : 0U;
    r.approaches = static_cast<uint32_t>(slot_approaches(t, n).size());
    r.talks = static_cast<uint32_t>(heard_talks(t, n).size());
    r.thefts = static_cast<uint32_t>(t.thefts_to_decide().size());
    *out = r;
    return 1;
}

const galsim_world* galsim_game_life_world(galsim_game* game) {
    if (game == nullptr) return nullptr;
    game->life_view.reset();
    const TextGame& t = *game->game;
    if (life_now(t).copy == nullptr) return nullptr;
    // The copy may be remade by a decision: a fresh view each time.
    game->life_view.emplace(galsim_world{nullptr, const_cast<galsim::World&>(*t.life_copy())});
    game->life_view->set_systems(t.life_systems());
    return &*game->life_view;
}

uint32_t galsim_game_life_card(const galsim_game* game, uint32_t index) {
    if (game == nullptr || !game->game->life_mode()) return 0;
    const std::vector<galsim::PersonId> cards = game->game->life_cards();
    return index < cards.size() ? static_cast<uint32_t>(cards[index]) : 0U;
}

uint32_t galsim_game_life_theft(const galsim_game* game, uint32_t index) {
    if (game == nullptr) return 0;
    const std::vector<std::uint32_t> numbers = game->game->thefts_to_decide();
    return index < numbers.size() ? numbers[index] : 0U;
}

int galsim_game_life_approach(const galsim_game* game, uint32_t index, galsim_approach* out) {
    if (game == nullptr || out == nullptr) return 0;
    const TextGame& t = *game->game;
    const LifeNow n = life_now(t);
    const std::vector<LifeSystem::Approach> list = slot_approaches(t, n);
    if (index >= list.size()) return 0;
    const LifeSystem::Approach& a = list[index];
    galsim_approach r{};
    r.who = static_cast<uint32_t>(a.who);
    r.motive = a.motive;
    r.detail = a.detail;
    r.cuts = a.cuts ? 1U : 0U;
    if (const std::size_t talk = approach_talk(n, a); talk < n.life->talks().size()) {
        r.talk = static_cast<uint32_t>(talk + 1);
        r.answers = open_answers(t, n.life->talks()[talk]);
    } else if (a.motive == galsim::approach_code::kFood) {
        for (std::size_t k = 0; k < 3; ++k) r.answers |= t.food_answer(k).empty() ? 0U : 1U << k;
    } else if (a.motive == galsim::approach_code::kLend) {
        for (std::size_t k = 0; k < 3; ++k) r.answers |= t.lend_answer(k).empty() ? 0U : 1U << k;
    } else if (a.motive == galsim::approach_code::kTrade) {
        for (std::size_t k = 0; k < 3; ++k) r.answers |= t.trade_offer_answer(k).empty() ? 0U : 1U << k;
    }
    *out = r;
    return 1;
}

int galsim_game_life_talk(const galsim_game* game, uint32_t number, galsim_talk* out) {
    if (game == nullptr || out == nullptr) return 0;
    const TextGame& t = *game->game;
    const LifeNow n = life_now(t);
    const std::span<const LifeSystem::TalkLine> talks = heard_talks(t, n);
    if (number >= talks.size()) return 0;
    const LifeSystem::TalkLine& line = talks[number];
    galsim_talk r{};
    r.who = static_cast<uint32_t>(line.who);
    r.slot = line.slot;
    r.topic = line.topic;
    r.answers = open_answers(t, line);
    r.answered = line.answer;
    for (const LifeSystem::Approach& a : n.life->today()) {
        if (a.cuts && approach_talk(n, a) == number) r.flags |= GALSIM_TALK_CUTS;
    }
    r.flags |= line.evening ? GALSIM_TALK_EVENING : 0U;
    *out = r;
    return 1;
}

size_t galsim_game_life_text(const galsim_game* game, uint32_t what, uint32_t index, char* out, size_t capacity) {
    if (game == nullptr || !lived(*game->game)) return 0;
    const TextGame& t = *game->game;
    if (what == GALSIM_LIFE_TEXT_CARD) return copy_text(t.card_text(index), out, capacity);
    if (what == GALSIM_LIFE_TEXT_CUT) return t.views() > 0 && t.last_view().cut ? copy_text(t.last_view().cut_words, out, capacity) : 0;
    if (what == GALSIM_LIFE_TEXT_LOOKED) return copy_text(t.looked_at(index), out, capacity);
    const LifeNow n = life_now(t);
    if (what == GALSIM_LIFE_TEXT_APPROACH) {
        const std::vector<LifeSystem::Approach> list = slot_approaches(t, n);
        return index < list.size() ? copy_text(t.approach_line(list[index]), out, capacity) : 0;
    }
    if (what >= GALSIM_LIFE_TEXT_FOOD && what < GALSIM_LIFE_TEXT_FOOD + 3) {
        // E2d: a kin house's request in this slot has these answers too (the text answers it first).
        if (const LifeSystem::Approach* lend = t.lend_asked(); lend != nullptr && lend->slot == t.living_slot()) {
            return copy_text(t.lend_answer(what - GALSIM_LIFE_TEXT_FOOD), out, capacity);
        }
        // E3c: and the trade of the week offered to her house (motive 8).
        if (const LifeSystem::Approach* offered = t.trade_offered(); offered != nullptr && offered->slot == t.living_slot()) {
            return copy_text(t.trade_offer_answer(what - GALSIM_LIFE_TEXT_FOOD), out, capacity);
        }
        return food_asked(t, n) ? copy_text(t.food_answer(what - GALSIM_LIFE_TEXT_FOOD), out, capacity) : 0;
    }
    const std::span<const LifeSystem::TalkLine> talks = heard_talks(t, n);
    if (index >= talks.size()) return 0;
    if (what == GALSIM_LIFE_TEXT_SAID) return copy_text(t.talk_said(talks[index]), out, capacity);
    if (what >= GALSIM_LIFE_TEXT_ANSWER && what < GALSIM_LIFE_TEXT_ANSWER + 3) {
        if (talks[index].topic == galsim::talk_topic::kNone) return 0;  // a line of company: nothing to answer
        return copy_text(t.talk_answer(talks[index], what - GALSIM_LIFE_TEXT_ANSWER), out, capacity);
    }
    return 0;
}

size_t galsim_game_departure(const galsim_game* game, char* out, size_t capacity) {
    return game != nullptr ? copy_text(game->game->departure_line(), out, capacity) : 0;
}

size_t galsim_game_wood_hint(const galsim_game* game, char* out, size_t capacity) {
    return game != nullptr ? copy_text(game->game->wood_hint(), out, capacity) : 0;
}

int galsim_game_view(const galsim_game* game, galsim_view* out) {
    if (game == nullptr || out == nullptr || game->game->views() == 0) return 0;
    auto* g = const_cast<galsim_game*>(game);  // the split is a cache of the last view
    g->split_life_view();
    const TextGame::ViewText& v = game->game->last_view();
    galsim_view r{};
    r.day = v.day;
    r.number = game->game->views();
    r.slot = static_cast<uint32_t>(std::min<std::size_t>(v.slot, galsim::agenda_code::kSlots));
    for (std::uint32_t part = 0; part < GALSIM_VIEW_PARTS; ++part) r.lines[part] = static_cast<uint32_t>(g->view_parts[part].size());
    r.cut = v.cut ? 1U : 0U;
    r.cut_kind = v.cut ? v.why.kind : 0U;
    r.cut_detail = v.cut ? v.why.detail : 0U;
    r.cut_who = v.cut ? v.why.who : 0U;
    *out = r;
    return 1;
}

size_t galsim_game_view_line(const galsim_game* game, uint32_t part, uint32_t index, char* out, size_t capacity) {
    if (game == nullptr || part >= GALSIM_VIEW_PARTS || game->game->views() == 0) return 0;
    auto* g = const_cast<galsim_game*>(game);
    g->split_life_view();
    if (index >= g->view_parts[part].size()) return 0;
    return copy_text(g->view_parts[part][index], out, capacity);
}

}  // extern "C"

// ---- the decision cards (ADR 0099): views of TextGame::cards, and the choice through the text.

namespace {

std::string_view without_newline(std::string_view text) {
    while (!text.empty() && text.back() == '\n') text.remove_suffix(1);
    return text;
}

}  // namespace

uint32_t galsim_game_cards(const galsim_game* game, galsim_card* out, uint32_t capacity) {
    if (game == nullptr) return 0;
    const std::vector<TextGame::Card> cards = game->game->cards();
    std::size_t in_sight = 0;  // a card folded inside the one before it is not one of the 3 (P1815)
    for (std::size_t i = 0; out != nullptr && i < cards.size() && i < capacity; ++i) {
        const TextGame::Card& c = cards[i];
        const bool inside = c.folded && i > 0 && cards[i - 1].key == c.parent;
        const bool shown = inside ? in_sight <= 3 : in_sight < 3;
        in_sight += inside ? 0U : 1U;
        galsim_card card;
        std::memset(&card, 0, sizeof card);
        card.key = c.key;
        card.subject = c.subject;
        card.source = c.source;
        card.type = c.type;
        card.flags = static_cast<uint8_t>((c.stops ? GALSIM_CARD_STOPS : 0U) | (shown ? GALSIM_CARD_SHOWN : 0U) | (c.folded ? GALSIM_CARD_FOLDED : 0U));
        card.options = static_cast<uint8_t>(std::min<std::size_t>(c.options.size(), GALSIM_CARD_OPTIONS));
        card.chips = static_cast<uint8_t>(std::min<std::size_t>(c.chips.size(), GALSIM_CARD_CHIPS));
        for (std::size_t k = 0; k < card.chips; ++k) card.chip_icon[k] = c.chips[k].icon;
        for (std::size_t k = 0; k < card.options; ++k) {
            const TextGame::CardOption& o = c.options[k];
            card.option[k].flags = static_cast<uint8_t>((o.is_default ? GALSIM_OPTION_DEFAULT : 0U) |
                                                        (o.possible ? GALSIM_OPTION_POSSIBLE : 0U) | (o.opens ? GALSIM_OPTION_OPENS : 0U) |
                                                        (o.insist.empty() ? 0U : GALSIM_OPTION_INSIST) | (o.chips.empty() ? 0U : GALSIM_OPTION_CHIPS));
            card.option[k].reason = o.reason;
        }
        out[i] = card;
    }
    return static_cast<uint32_t>(cards.size());
}

size_t galsim_game_card_text(const galsim_game* game, uint64_t key, uint32_t what, uint32_t index, char* out, size_t capacity) {
    if (game == nullptr) return 0;
    const TextGame& t = *game->game;
    if (what == GALSIM_CARD_TEXT_LABEL) {
        static constexpr std::uint8_t kLabels[] = {galsim::card_phrase::kIfNot, galsim::card_phrase::kDefault, galsim::card_phrase::kWhy,
                                                   galsim::card_phrase::kStops, galsim::card_phrase::kRuns,    galsim::card_phrase::kTodo,
                                                   galsim::card_phrase::kCannot, galsim::card_phrase::kQueueMore,
                                                   galsim::card_phrase::kInsist, galsim::card_phrase::kInsistThen};
        if (index >= std::size(kLabels) || t.card_data() == nullptr) return 0;
        return copy_text(t.card_data()->phrase(kLabels[index]), out, capacity);
    }
    if (what == GALSIM_CARD_TEXT_TODO) {
        const std::vector<TextGame::TodoItem> items = t.todo();
        return index < items.size() ? copy_text(items[index].text, out, capacity) : 0;
    }
    const std::vector<TextGame::Card> cards = t.cards();
    const auto it = std::find_if(cards.begin(), cards.end(), [&](const TextGame::Card& c) { return c.key == key; });
    if (it == cards.end()) return 0;
    const TextGame::Card& c = *it;
    switch (what) {
        case GALSIM_CARD_TEXT_TITLE: return copy_text(c.title, out, capacity);
        case GALSIM_CARD_TEXT_SITUATION: return copy_text(c.situation, out, capacity);
        case GALSIM_CARD_TEXT_CHIP: return index < c.chips.size() ? copy_text(c.chips[index].text, out, capacity) : 0;
        case GALSIM_CARD_TEXT_VERB: return index < c.options.size() ? copy_text(c.options[index].verb, out, capacity) : 0;
        case GALSIM_CARD_TEXT_THEN: return index < c.options.size() ? copy_text(c.options[index].then, out, capacity) : 0;
        case GALSIM_CARD_TEXT_WHY_NOT: return index < c.options.size() ? copy_text(c.options[index].why_not, out, capacity) : 0;
        case GALSIM_CARD_TEXT_IF_NOT: return copy_text(c.if_not, out, capacity);
        case GALSIM_CARD_TEXT_WHY: return copy_text(without_newline(c.why), out, capacity);
        case GALSIM_CARD_TEXT_OPTION_CHIP: {
            const std::size_t k = index / GALSIM_CARD_CHIPS;
            const std::size_t chip = index % GALSIM_CARD_CHIPS;
            return k < c.options.size() && chip < c.options[k].chips.size() ? copy_text(c.options[k].chips[chip].text, out, capacity) : 0;
        }
        default: return 0;
    }
}

uint32_t galsim_game_todo(const galsim_game* game, galsim_todo* out, uint32_t capacity) {
    if (game == nullptr) return 0;
    const std::vector<TextGame::TodoItem> items = game->game->todo();
    for (std::size_t i = 0; out != nullptr && i < items.size() && i < capacity; ++i) {
        galsim_todo item;
        std::memset(&item, 0, sizeof item);
        item.card = items[i].card;
        item.icon = items[i].icon;
        out[i] = item;
    }
    return static_cast<uint32_t>(items.size());
}

int galsim_game_choose(galsim_game* game, uint64_t key, uint32_t option) {
    if (game == nullptr) return -1;
    if (option >= GALSIM_CARD_OPTIONS) return 0;
    // The text's own command for a card of the queue: the same path as typing it (galsim_game_execute).
    const std::string line = "tarjeta " + std::to_string(key) + " " + std::to_string(option + 1U);
    galsim_game_execute(game, line.c_str());
    return game->game->last_choice_ok() ? 1 : 0;
}

int galsim_game_choose_insist(galsim_game* game, uint64_t key, uint32_t option) {
    if (game == nullptr) return -1;
    if (option >= GALSIM_CARD_OPTIONS) return 0;
    const std::string line = "tarjeta " + std::to_string(key) + " " + std::to_string(option + 1U) + " insistir";
    galsim_game_execute(game, line.c_str());
    return game->game->last_choice_ok() ? 1 : 0;
}
