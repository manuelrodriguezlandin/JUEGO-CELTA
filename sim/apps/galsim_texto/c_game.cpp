// The C bridge of block 3 (galsim/c_game.h; ADR 0045, P1034): a galsim_game
// owns a TextGame and hands its texts to Unreal as they are written.
#include "galsim/c_game.h"

#include <cstring>
#include <memory>
#include <new>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "galsim/c_world.hpp"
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
                    const std::uint32_t flags = (n.shown ? GALSIM_LINE_SHOWN : 0U) | (n.kept ? GALSIM_LINE_KEPT : 0U);
                    lines.push_back(Line{galsim_line{n.day, flags, 0}, n.text});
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
    const bool goes_on = game->game->execute(line, out);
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

uint32_t galsim_game_warning_count(const galsim_game* game) {
    return game != nullptr ? static_cast<uint32_t>(game->warnings.size()) : 0U;
}

int galsim_game_warning(const galsim_game* game, uint32_t index, galsim_warning* out) {
    if (game == nullptr || out == nullptr || index >= game->warnings.size()) return 0;
    const TextGame::Warning& w = game->warnings[index];
    galsim_warning r{};
    r.day = game->warnings_day;
    r.who = w.theft ? 0U : w.cut.who;
    r.cause = w.theft ? GALSIM_WARNING_THEFT : w.cut.kind;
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
        default: {
            // The panels are the text's own commands (read only), in El común without a led person.
            const char* command = nullptr;
            switch (kind) {
                case GALSIM_SHEET_WORK: command = "obra"; break;
                case GALSIM_PANEL_PEOPLE: command = "gente"; break;
                case GALSIM_PANEL_HERD: command = "ganado"; break;
                case GALSIM_PANEL_LARDER: command = "despensa"; break;
                case GALSIM_PANEL_COMMONS: command = "despensa castro"; break;
                case GALSIM_PANEL_MOUNTAIN: command = "monte"; break;
                case GALSIM_PANEL_ZONES: command = "zonas"; break;
                case GALSIM_PANEL_WORKS: command = "obras"; break;
                case GALSIM_PANEL_SKILLS: command = "oficios"; break;
                case GALSIM_PANEL_ASSEMBLY: command = "asamblea"; break;
                case GALSIM_PANEL_ORDERS: command = "mis-ordenes"; break;
                case GALSIM_PANEL_PLAN: command = "plan"; break;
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

}  // extern "C"
