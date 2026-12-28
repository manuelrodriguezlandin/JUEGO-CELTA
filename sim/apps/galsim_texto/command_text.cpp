// The command of El común in the text prototype (ADR 0062; modos-de-juego.md
// §4.10, P444-P447): the prestige and the rank in the parte, the choices of
// every "no" to an errand (Dejarlo, Pedírselo a otra casa, Mandar · N) and
// the orders «mandar <persona>» and «imponer <n.º>».

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <ostream>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "galsim/agenda.hpp"
#include "galsim/assembly.hpp"
#include "galsim/event_kinds.hpp"
#include "galsim/orders.hpp"
#include "galsim/food.hpp"
#include "galsim/prestige.hpp"
#include "galsim/zones.hpp"
#include "text_game.hpp"

namespace galsim::text {

namespace {

std::string signed_text(std::int64_t n) { return (n > 0 ? "+" : n < 0 ? "−" : "") + std::to_string(n < 0 ? -n : n); }

}  // namespace

std::string rank_words(std::uint8_t rank) {
    switch (rank) {
        case prestige_code::kHeard: return "Te oyen";
        case prestige_code::kListened: return "Te escuchan";
        case prestige_code::kFollowed: return "Te siguen";
        case prestige_code::kCommand: return "Mandas";
        default: return "";
    }
}

std::string TextGame::rank_progress(std::uint8_t rank, std::int32_t mean, bool falling) const {
    // The mean trust against the next threshold (P688) and, when it falls or
    // is near, against the one below (P703).
    const PrestigeParams& p = prestige_->data().params;
    const std::int32_t next = rank == prestige_code::kHeard      ? p.rank_listened
                              : rank == prestige_code::kListened ? p.rank_followed
                              : rank == prestige_code::kFollowed ? p.rank_command
                                                                 : -1;
    if (next < 0) return "por debajo de " + std::to_string(p.rank_command) + " bajas";
    std::string text = "«" + rank_words(static_cast<std::uint8_t>(rank + 1)) + "» en " + std::to_string(next);
    if (mean >= next) text += ": ya llegas; el rango sube un paso por estación, nunca en el primer año";
    const std::int32_t below = rank == prestige_code::kListened ? p.rank_listened
                               : rank == prestige_code::kFollowed ? p.rank_followed
                                                                  : -1;
    if (below >= 0 && (falling || mean - below <= kNearThreshold)) {
        text += "; por debajo de " + std::to_string(below) + ", «" + rank_words(static_cast<std::uint8_t>(rank - 1)) + "»";
    }
    return text;
}

std::string rival_words(std::uint32_t cause) {
    // Why the rival speaks (QA 2, N1): one text for the bar and the parte.
    return cause == event_kind::rival_code::kRisesResentful ? "resentida, habla contra ti en la asamblea"
                                                            : "habla por las casas, que ya no te escuchan";
}

const Event* TextGame::last_close() const {
    // The last close of the player's castro: a season is shorter than 100 days.
    const std::int64_t today = world_.days_elapsed();
    const std::span<const Event> recent = world_.events().between(std::max<std::int64_t>(0, today - 100), today);
    for (auto it = recent.rbegin(); it != recent.rend(); ++it) {
        if (it->kind == event_kind::kSeasonClose && static_cast<SettlementId>(it->subject) == castro_) return &*it;
    }
    return nullptr;
}

std::string TextGame::prestige_bar() const {
    if (prestige_ == nullptr) return {};
    const CastroPrestige* c = prestige_->castro(castro_);
    if (c == nullptr) return {};
    // Falling: the last close lowered the mean trust (P703).
    const Event* close = last_close();
    const bool falling = close != nullptr && static_cast<std::int32_t>(close->object) < static_cast<std::int32_t>(close->value & 0xFF);
    // QM20: what is left today (a burn you ordered that escaped counts the day it is told).
    const std::int32_t now = std::min<std::int32_t>(c->prestige, prestige_->available(world_, castro_));
    std::string line = "Prestigio: " + std::to_string(now) + (now >= 100 ? " (a rebosar)" : "") + " · " +
                       rank_words(c->rank) + " (confianza " + std::to_string(c->mean_trust) + "; " +
                       rank_progress(c->rank, c->mean_trust, falling) + ")";
    if (c->rival != kNobody) line += " · voz rival: " + plain_name(c->rival) + " (" + rival_words(c->rival_cause) + ")";
    return line;
}

namespace {

std::string names_list(const std::vector<std::string>& names) {
    std::string text;
    for (std::size_t i = 0; i < names.size(); ++i) {
        text += (i == 0 ? "" : i + 1 == names.size() ? " y " : ", ") + names[i];
    }
    return text;
}

}  // namespace

std::string TextGame::season_close_text(const Event& e) const {
    // The close of a season (P687, P688): the houses badly off one by one, the
    // neutral ones and the good ones in a line each, what the prestige really
    // changes at the top, and the mean trust against the next threshold.
    const PrestigeParams& p = prestige_->data().params;
    const auto mean = static_cast<std::int32_t>(e.object);
    const auto old_mean = static_cast<std::int32_t>(e.value & 0xFF);
    const auto before = static_cast<std::int32_t>((e.value >> 8) & 0xFF);
    const auto after = static_cast<std::int32_t>((e.value >> 16) & 0xFF);
    const auto rank = static_cast<std::uint8_t>((e.value >> 24) & 0xFF);
    std::vector<std::string> good;
    std::vector<std::string> neutral;
    std::vector<std::string> bad;
    // P1303, P1347 (calidad 0082 d, A2): what comes alone stops at techo_pasivo; the amount
    // says so when it was cut, as with 100 («nada más (…)» when nothing came).
    const auto passive_amount = [&](std::int32_t got, std::int32_t full) {
        const std::string cap = std::to_string(p.passive_cap);
        if (got >= full) return signed_text(got);
        if (got == 0) return "nada más (lo que llega solo ya está en su techo, " + cap + "; para subir, lo que hagas tú)";
        return signed_text(got) + " (lo que llega solo ya está en su techo, " + cap + ")";
    };
    std::int32_t gain = 0;
    std::int32_t loss = 0;
    // E2e (P671): the economy at the close (causes 11, 15 and 16; → Iria).
    std::vector<std::string> economy;
    std::int32_t economy_gain = 0;
    std::int32_t economy_loss = 0;
    std::int32_t winter_loss = 0;
    for (const Event& h : world_.events().between(e.day, e.day)) {
        if (h.kind == event_kind::kPrestigeSeason && static_cast<SettlementId>(h.subject) == castro_) {
            const std::int32_t amount = event_kind::prestige_amount(h.value);
            const std::uint32_t cause = event_kind::prestige_cause(h.value);
            if (cause == prestige_code::kHousesWell) gain += amount;
            if (cause == prestige_code::kHousesBad) loss -= amount;
            if (cause == prestige_code::kWinterStores) {
                economy_gain += amount;
                const auto houses = static_cast<std::int32_t>(h.object & 0xFFFF);
                const auto margin = static_cast<std::int32_t>(h.object >> 16);
                economy.push_back("Llegáis al invierno con reservas: " +
                                  (houses == 1 ? std::string("1 casa tiene") : std::to_string(houses) + " casas tienen") +
                                  " más de lo justo hasta la siega" +
                                  (margin == 0   ? std::string()
                                   : margin == 1 ? std::string(", y 1 también el margen")
                                                 : ", y " + std::to_string(margin) + " también el margen") +
                                  ": " + passive_amount(amount, std::min(houses * p.stores_house + margin * p.stores_margin, p.stores_cap)) +
                                  ".");
            }
            if (cause == prestige_code::kHoarding) {
                economy_loss -= amount;
                economy.push_back("Casa de " + name_of(h.object) +  // G1: the number if two alive are called so
                                  ": pasó hambre mientras lo apartado o lo que sobraba a otras casas podía cubrirla: " +
                                  (amount != 0 ? signed_text(amount) + " de prestigio." : std::string("no resta más (ya llegas al tope).")));
            }
            if (cause == prestige_code::kAvoidableHunger) {
                economy_loss -= amount;
                winter_loss -= amount;
                economy.push_back("El castro entra en el invierno sin lo justo hasta la siega, y no propusiste ni apartar grano tras la siega ni la ración: " +
                                  signed_text(amount) + " de prestigio.");
            }
            continue;
        }
        if (h.kind != event_kind::kHouseSeason || static_cast<SettlementId>(h.object) != castro_) continue;
        const auto verdict = static_cast<std::uint32_t>(h.value & 0xFF);
        const auto why = static_cast<std::uint32_t>((h.value >> 8) & 0xFF);
        const std::int64_t errands = (h.value >> 24) & 0xFFFF;
        const std::int64_t commanded = (h.value >> 40) & 0xFF;
        const std::string who = name_of(h.subject);  // G1 (QA of Uxía): «Caturo [18]» and «Caturo [49]»
        if (verdict == prestige_code::kVerdictWell) {
            good.push_back(who);
            continue;
        }
        std::vector<std::string> reasons;
        if ((why & prestige_code::kWhyHungry) != 0) reasons.emplace_back("pasó hambre");
        if ((why & prestige_code::kWhyRoofWinter) != 0) reasons.emplace_back("sin techo en invierno");
        // The rule's words: «por encima de la media» (QA 2, point 6).
        if ((why & prestige_code::kWhyLoaded) != 0) {
            reasons.push_back(std::to_string(errands) + " encargos esta estación, por encima de la media");
        }
        if ((why & prestige_code::kWhyRoofless) != 0) reasons.emplace_back("aún sin techo");
        if ((why & prestige_code::kWhyAboveMean) != 0) {
            reasons.push_back(std::to_string(errands) + (errands == 1 ? " encargo" : " encargos") + ", por encima de la media");
        }
        // Commanded, also when the house is badly off for another reason (N4),
        // in words that fit a man's name (N3, as in Iria's mock-up).
        if (commanded >= 1) {
            reasons.push_back(commanded == 1   ? std::string("mandaste a su casa")
                              : commanded == 2 ? std::string("mandaste a su casa dos veces")
                                               : "mandaste a su casa " + std::to_string(commanded) + " veces");
        }
        std::string list;
        for (std::size_t i = 0; i < reasons.size(); ++i) list += (i == 0 ? "" : " · ") + reasons[i];
        if (verdict == prestige_code::kVerdictBad) {
            bad.push_back("Casa de " + who + ": " + list + ": " + signed_text(-p.house_bad) + " de prestigio.");
        } else {
            neutral.push_back(who + " (" + list + ")");
        }
    }
    // What the prestige really changes (P687): the top and the bottom cut it.
    const std::int32_t nominal = gain - loss + economy_gain - economy_loss;
    const std::int32_t real = after - before;
    std::string cut;
    if (real != nominal) {
        if (after >= 100) {
            cut = real == 0 ? ", pero ya estás en lo más alto (100)" : " (sube " + std::to_string(real) + ": llegas a 100)";
        } else if (after <= 0) {
            cut = real == 0 ? ", pero ya estás en 0" : " (baja " + std::to_string(-real) + ": te quedas en 0)";
        }
    }
    const std::string indent = "\n      ";
    std::string text = "al cerrar la estación:";
    if (!good.empty()) {
        text += indent + std::to_string(good.size()) + (good.size() == 1 ? " casa bien (" : " casas bien (") + names_list(good) +
                "; comen, duermen bajo techo, sin cargar de más ni mandadas): " +
                passive_amount(gain, static_cast<std::int32_t>(good.size()) * p.house_well) + (bad.empty() ? cut : std::string()) + ".";
    }
    for (const std::string& line : bad) text += indent + line;
    if (!neutral.empty()) {
        std::string list;
        for (std::size_t i = 0; i < neutral.size(); ++i) list += (i == 0 ? "" : ", ") + neutral[i];
        text += indent + "Ni suman ni restan: " + list + ".";
    }
    for (const std::string& line : economy) text += indent + line;
    if (!bad.empty() || good.empty() || !economy.empty()) {
        std::vector<std::int32_t> parts;
        for (const std::int32_t v : {gain, -loss, economy_gain, -economy_loss}) {
            if (v != 0) parts.push_back(v);
        }
        std::string change;
        for (std::size_t i = 0; i < parts.size(); ++i) change += (i == 0 ? "" : " ") + signed_text(parts[i]);
        text += indent + "Prestigio: " + std::to_string(after) + " (" + (parts.size() > 1 ? change : signed_text(nominal)) + cut + ").";
    }
    // E2e: the rest of the season's account by cause, already counted when it
    // happened (only for the last close: the account is that of the castro).
    if (const CastroPrestige* c = prestige_->castro(castro_); c != nullptr && world_.days_elapsed() - e.day < 80) {
        const std::array<std::pair<std::uint32_t, const char*>, 7> kSpent = {{
            {prestige_code::kGoalMet, "la meta del año"},
            {prestige_code::kCommanded, "mandar"},
            {prestige_code::kImposed, "imponer"},
            {prestige_code::kShare, "repartir a casas en apuros"},
            {prestige_code::kOpenReserve, "abrir lo apartado"},
            {prestige_code::kAvoidableHunger, "muertes de hambre que se podían evitar"},
            {prestige_code::kBurnEscaped, "el fuego que se escapó"},
        }};
        std::string list;
        for (const auto& [cause, words] : kSpent) {
            const std::int32_t v = c->last_account[cause] + (cause == prestige_code::kAvoidableHunger ? winter_loss : 0);
            if (v != 0) list += (list.empty() ? "" : " · ") + signed_text(v) + " " + words;
        }
        if (!list.empty()) text += indent + "Esta estación, además (ya contado): " + list + ".";
    }
    text += indent + "Confianza media " + std::to_string(mean) + " (" +
            (mean == old_mean ? std::string("igual que") : signed_text(mean - old_mean) + " desde") +
            " la estación pasada" + watch_cost_note(e.day) + "): «" + rank_words(rank) + "»; " +
            rank_progress(rank, mean, mean < old_mean) + ".";
    // Decision 0105 (P1899, P1896; → Iria): «tenías razón» and the step towards the middle, from the close's trust changes.
    {
        std::vector<std::string> right;
        std::vector<std::string> middle;
        for (const Event& h : world_.events().between(e.day, e.day)) {
            if (h.kind != event_kind::kTrustChange || static_cast<SettlementId>(h.object) != castro_) continue;
            const std::uint32_t cause = event_kind::trust_cause_of(h.value);
            const std::int32_t delta = event_kind::trust_delta(h.value);
            if (cause == event_kind::trust_cause::kRightAfterAll) {
                right.push_back("Los de " + plain_name(h.subject) + ": «Tenías razón» (" + signed_text(delta) + " de confianza).");
            } else if (cause == event_kind::trust_cause::kTowardMiddle) {
                middle.push_back(plain_name(h.subject) + " " + signed_text(delta));
            }
        }
        for (const std::string& line : right) text += indent + line;
        if (!middle.empty()) {
            std::string list;
            for (std::size_t i = 0; i < middle.size(); ++i) list += (i == 0 ? "" : ", ") + middle[i];
            text += indent + "La confianza vuelve despacio hacia el medio (" + std::to_string(p.trust_middle) + "), sin nada que la mueva: " + list + ".";
        }
    }
    // Every close, each resentful house and what it still lacks (P702).
    for (const Event& h : world_.events().between(e.day, e.day)) {
        if (h.kind != event_kind::kHouseSeason || static_cast<SettlementId>(h.object) != castro_) continue;
        const auto trust = static_cast<std::int32_t>((h.value >> 16) & 0xFF);
        if (trust >= p.rival_resentment) continue;
        text += indent + "Casa de " + plain_name(h.subject) + ": resentida contigo (confianza " + std::to_string(trust) +
                "; se le pasa en " + std::to_string(p.rival_resentment) +
                (p.rival_resentment - trust == 1 ? std::string(", le falta 1")
                                                 : ", le faltan " + std::to_string(p.rival_resentment - trust)) +
                "): sube " + std::to_string(p.trust_back) +
                " cada estación hacia el medio, y más con lo que te salga bien (la meta, tus propuestas, repartir en el año malo).";
    }
    return text;
}

std::string TextGame::result_line(const Event& e) const {
    // Decision 0105 74 b (P1898-P1899; → Iria): what of yours was judged by its results, and what it moved.
    const PrestigeParams& p = prestige_->data().params;
    const std::uint8_t what = result_value::what_of(e.value);
    const bool went = result_value::outcome_of(e.value) == result_code::kWent;
    const std::int32_t prestige = result_value::prestige_of(e.value);
    const std::string points = prestige != 0 ? "; " + signed_text(prestige) + " de prestigio" : std::string();
    if (what == result_code::kReserveSaved) {
        const auto houses = static_cast<std::int64_t>(e.object);
        return "el año malo llega a la siega con lo que apartasteis: " +
               (houses == 1 ? std::string("1 casa comió") : std::to_string(houses) + " casas comieron") +
               " de lo apartado sin pasar hambre: " + signed_text(p.trust_reserve_saved) + " de confianza cada una" + points + ".";
    }
    if (what == result_code::kShareHard) {
        return "la casa de " + plain_name(e.object) + " llega a la siega sin pasar hambre en el año malo, con lo que le hiciste prestar: " +
               signed_text(p.trust_share_hard) + " de confianza.";
    }
    if (what != result_code::kProposal || assembly_ == nullptr) return {};
    const std::uint32_t kind = result_value::kind_of(e.value);
    const bool insisted = result_value::insisted_of(e.value);
    std::string why;
    switch (kind) {
        case order_kind::kHarvestStore: why = went ? "nadie ha pasado hambre hasta la siega" : "ha habido hambre antes de la siega"; break;
        case order_kind::kBurnShared: why = went ? "el monte prendió y el fuego no se escapó" : "el fuego no salió como se quería"; break;
        case order_kind::kGiveOut: why = went ? "en un año, el vecino respondió o se fía más de vosotros" : "en un año, ni vuelta ni menos recelo"; break;
        default: break;
    }
    const AssemblyParams& ap = assembly_->data().params;
    const Proposal* proposal = assembly_->data().find(kind);
    std::string line = "lo que propusiste (orden " + std::to_string(e.object) + (proposal != nullptr ? ", «" + proposal->name + "»" : std::string()) +
                       ") " + (went ? "salió bien" : "salió mal") + (why.empty() ? std::string() : ": " + why) + ". Las casas que votaron que sí, " +
                       signed_text(went ? ap.trust_success : ap.trust_failure) + " de confianza" + points;
    if (insisted) {
        line += went ? "; las que votaron que no te darán la razón al cerrar la estación"
                     : "; las que votaron que no, " + signed_text(-p.wrong_insisted_trust) + " más: no les hiciste caso y tenían razón";
    }
    return line + ".";
}

std::string TextGame::trust_note(const AssemblyHouse& house) const {
    std::string note;
    const CastroPrestige* c = prestige_ != nullptr ? prestige_->castro(castro_) : nullptr;
    if (c != nullptr && house.trust < prestige_->data().params.rival_resentment) note += "; resentida";
    if (options_.details) note += "; confianza " + std::to_string(house.trust);
    return note;
}

std::string TextGame::command_help() const {
    if (prestige_ == nullptr || prestige_->castro(castro_) == nullptr) return {};
    const PrestigeParams& p = prestige_->data().params;
    const auto n = [](std::int32_t v) { return std::to_string(v); };
    return "  El prestigio sube " + n(p.house_well) + " por cada casa bien al cerrar la estación y baja " + n(p.house_bad) +
           " por cada casa mal; se gasta al mandar (" + n(p.command_min) + "–" + n(p.command_max) + ") o al imponer (" +
           n(p.impose_min) + "–" + n(p.impose_max) + "), y más adelante al zanjar, mediar o convidar.\n"
           "  El rango sale de la confianza media de las casas (" + n(p.rank_listened) + " «Te escuchan», " +
           n(p.rank_followed) + " «Te siguen», " + n(p.rank_command) +
           " «Mandas»): sube con lo que te sale bien (la meta del año, tus propuestas el día que se juzgan, la reserva y el reparto en el año malo),\n"
           "  baja con lo que sale mal y al mandarlas, a ellas y a sus parientes; sin nada que la mueva, vuelve despacio al medio (" + n(p.trust_middle) + ").\n"
           "  Con prestigio y sin rango no puedes mandar, y al revés; una casa por debajo de " + n(p.rival_resentment) +
           " está resentida y, si sigue así, habla contra ti.\n";
}

void TextGame::command_test_view(std::ostream& out) const {
    // The numbers of the command (P688, QA 10): each house's trust, the mean
    // against the thresholds and how the open season would count each house.
    const CastroPrestige* c = prestige_ != nullptr ? prestige_->castro(castro_) : nullptr;
    if (c == nullptr) return;
    const PrestigeParams& p = prestige_->data().params;
    const std::vector<HouseSeasonView> houses = prestige_->season_houses(world_, castro_, c->season);
    Fixed weighted;
    Fixed total;
    for (const HouseSeasonView& h : houses) {
        weighted += h.weight * Fixed::from_int(h.trust);
        total += h.weight;
    }
    const std::int64_t mean = total > Fixed::zero() ? (weighted / total).round_int() : 0;
    out << "Mando (pruebas): prestigio " << c->prestige << " (gastable hoy " << prestige_->available(world_, castro_)
        << "), «" << rank_words(c->rank) << "»; confianza media hoy " << mean << " (al último cierre " << c->mean_trust
        << "; umbrales " << p.rank_listened << ", " << p.rank_followed << ", " << p.rank_command << "); casas resentidas por debajo de "
        << p.rival_resentment << "; cierres seguidos con alguna: " << c->resent_closes << "\n";
    out << "  Si la estación cerrara hoy:\n";
    for (const HouseSeasonView& h : houses) {
        const char* verdict = h.verdict == prestige_code::kVerdictWell      ? "bien"
                              : h.verdict == prestige_code::kVerdictNeutral ? "neutra"
                                                                             : "mal";
        out << "    Casa de " << plain_name(h.head) << ": confianza " << h.trust << " (propia " << h.base_trust
            << ", mando " << signed_text(h.trust - h.base_trust) << "), peso " << h.weight.to_string(2) << "; " << verdict
            << " · encargos " << h.errands << ", mandada " << h.commanded << (h.why != 0 ? " · motivos " : "");
        if (h.why != 0) {
            const char* const kWhy[] = {"hambre", "sin techo en invierno", "cargada", "mandada dos veces", "sin techo",
                                        "más encargos que la media", "mandada"};
            bool first = true;
            for (std::size_t b = 0; b < 7; ++b) {
                if ((h.why & (1U << b)) == 0) continue;
                out << (first ? "" : ", ") << kWhy[b];
                first = false;
            }
            if (h.commanded == 1 && (h.why & prestige_code::kWhyCommanded) == 0) out << ", mandada";  // N4
        }
        out << "\n";
    }
}

std::string TextGame::command_event_line(const Event& e) const {
    if (prestige_ == nullptr) return {};
    switch (e.kind) {
        case event_kind::kPrestigeSeason:
        case event_kind::kHouseSeason:
            return {};  // told with kSeasonClose
        case event_kind::kSeasonClose:
            if (static_cast<SettlementId>(e.subject) != castro_) return {};
            return season_close_text(e);
        case event_kind::kResultJudged:
            if (static_cast<SettlementId>(e.subject) != castro_) return {};
            return result_line(e);
        case event_kind::kCommandFailed: {
            // A command that could not be carried out (P685): not a new "no".
            if (e.subject == kNobody || e.subject > world_.people().size()) return {};
            const auto reason = static_cast<std::uint8_t>(e.value & 0xFF);
            const Order* o = world_.orders().find(static_cast<OrderId>(e.object));
            const auto errand = static_cast<std::uint8_t>(o != nullptr ? o->params[0] : 0);
            const bool woman = world_.people().all()[e.subject - 1].sex == Sex::Female;
            const std::string why = reason == zone_code::kAlreadyOut
                                        ? std::string("ya está de encargo")
                                        : "«" + (zones_ != nullptr ? errand_no_words(zones_->data(), errand, reason, woman)
                                                                   : zone_reason_words(reason, woman)) + "»";
            return "orden " + std::to_string(e.object) + " (mandar a " + plain_name(e.subject) + "): no va: " + why +
                   "; no gastas prestigio.";
        }
        case event_kind::kRankChange: {
            if (static_cast<SettlementId>(e.subject) != castro_) return {};
            const auto rank = static_cast<std::uint8_t>(e.object);
            const auto old = static_cast<std::uint8_t>(e.value & 0xFF);
            const std::int64_t trust = e.value >> 8;
            std::string line = rank > old ? "las casas confían más en ti (confianza media " + std::to_string(trust) + "): «" +
                                                rank_words(rank) + "»."
                                          : "las casas confían menos en ti (confianza media " + std::to_string(trust) + "): «" +
                                                rank_words(rank) + "».";
            switch (rank) {
                case prestige_code::kHeard: line += " Ya no puedes mandar lo que te rechazan."; break;
                case prestige_code::kListened:
                    line += rank > old ? " Puedes mandar un encargo rechazado, pagando prestigio." : " Ya no puedes zanjar.";
                    break;
                case prestige_code::kFollowed:
                    line += rank > old ? " Tu palabra pesa más: podrás zanjar las disputas entre casas con un arreglo, salvo que una no se fíe de ti." : " Ya no puedes imponer.";
                    break;
                case prestige_code::kCommand: line += " Puedes imponer una votación perdida, pagando mucho."; break;
                default: break;
            }
            return line;
        }
        case event_kind::kRivalVoice: {
            if (static_cast<SettlementId>(e.object) != castro_ || e.subject == kNobody) return {};
            const std::uint32_t code = event_kind::rival_code_of(e.value);
            const PrestigeParams& p = prestige_->data().params;
            switch (code) {
                case event_kind::rival_code::kWarning:
                    return "la casa de " + plain_name(e.subject) +
                           " está resentida contigo: si sigue así, hablará contra ti (cuídala: que coma, que duerma bajo techo, no la mandes).";
                case event_kind::rival_code::kRisesHeard:
                    return "las casas ya no te hacen caso: " + name_of(e.subject) + " habla por ellas («Eso que lo diga " +
                           plain_name(e.subject) + "»).";
                case event_kind::rival_code::kRisesResentful:
                    // Not a fall of the rank (QA 2, N1): one house speaks against you.
                    return "la casa de " + name_of(e.subject) + ", resentida contigo, habla contra ti en la asamblea («Eso que lo diga " +
                           plain_name(e.subject) + "»).";
                case event_kind::rival_code::kGoesOn: {
                    // What silences it, from the rule (P702).
                    const std::int32_t calm = event_kind::rival_calm_of(e.value);
                    const std::string seasons = p.rival_seasons == 1 ? std::string("una estación") : std::to_string(p.rival_seasons) + " estaciones seguidas";
                    return plain_name(e.subject) + " sigue siendo la voz rival (" + rival_words(event_kind::rival_rose_with(e.value)) +
                           "): se calla tras " + seasons + " sin ninguna casa resentida y fuera de «Te oyen»; " +
                           (calm == 0   ? std::string("aún no llevas ninguna")
                            : calm == 1 ? std::string("llevas una")
                                        : "llevas " + std::to_string(calm)) + ".";
                }
                default:
                    return plain_name(e.subject) + (event_kind::rival_rose_with(e.value) == event_kind::rival_code::kRisesResentful
                                                        ? " ya no habla contra ti en la asamblea."
                                                        : " ya no habla por las casas.");
            }
        }
        case event_kind::kPrestigeSpent: {
            if (event_kind::prestige_cause(e.value) == prestige_code::kBurnEscaped) return mountain_prestige_line(e);
            if (event_kind::prestige_cause(e.value) == prestige_code::kRaidBack ||
                event_kind::prestige_cause(e.value) == prestige_code::kRaidWounded ||
                event_kind::prestige_cause(e.value) == prestige_code::kRaidFailed) {
                // P1495 (ADR 0063 §21.27; Antía's words, → IRIA): the trust of an 804
                // you gave, told the day of the raid (applied the next morning).
                if (static_cast<SettlementId>(e.subject) != castro_ || e.object == kNobody || e.object > world_.people().size()) return {};
                const PersonId head = house_head(static_cast<PersonId>(e.object));
                const std::string casa = "La casa de " + plain_name(head != kNobody ? head : static_cast<PersonId>(e.object));
                if (event_kind::prestige_cause(e.value) == prestige_code::kRaidBack) {
                    return casa + " se fía más de ti: mandaste a buscar su ganado, y ha vuelto.";
                }
                if (event_kind::prestige_cause(e.value) == prestige_code::kRaidFailed) {  // P1598 (Iria, ADR 0063 §21.31.3)
                    return casa + " se fía algo menos de ti: fueron porque los mandaste y han vuelto sin nada.";
                }
                return "Las demás casas se fían algo menos de ti: mandaste a los nuestros a por el ganado, y han vuelto heridos.";
            }
            if (event_kind::prestige_cause(e.value) == prestige_code::kAvoidableHunger) {
                // E2e (P671, cause 16; → Iria): a death by hunger that could be avoided.
                if (static_cast<SettlementId>(e.subject) != castro_ || e.object == kNobody || e.object > world_.people().size()) return {};
                return plain_name(e.object) + " murió de hambre y en el castro había con qué ayudar a su casa: " +
                       signed_text(-event_kind::prestige_amount(e.value)) + " de prestigio.";
            }
            if (static_cast<SettlementId>(e.subject) != castro_ ||
                event_kind::prestige_cause(e.value) != prestige_code::kImposed) {
                return {};  // the commanded errands are told with their answer
            }
            const Order* o = world_.orders().find(e.object);
            const Proposal* p = o != nullptr && assembly_ != nullptr ? assembly_->data().find(o->kind) : nullptr;
            return "impones «" + (p != nullptr ? p->name : std::string("la propuesta")) + "»: " +
                   signed_text(-event_kind::prestige_amount(e.value)) +
                   " de prestigio; las casas que se opusieron te escuchan menos.";
        }
        default: return {};
    }
}

std::string TextGame::commanded_line(const Event& e) const {
    // The price: the spending recorded the same day for this person.
    std::int32_t price = 0;
    for (const Event& s : world_.events().between(e.day, e.day)) {
        if (s.kind == event_kind::kPrestigeSpent && s.object == e.subject &&
            event_kind::prestige_cause(s.value) == prestige_code::kCommanded) {
            price = event_kind::prestige_amount(s.value);
        }
    }
    const bool woman = e.subject <= world_.people().size() && world_.people().all()[e.subject - 1].sex == Sex::Female;
    return std::string(woman ? " porque la mandas (" : " porque lo mandas (") + signed_text(-price) +
           " de prestigio; su casa te escucha menos)";
}

// Someone of another house, not asked today, who would not surely say no: the one whose house
// trusts you most (the text's «Pedírselo a otra casa» and the card's, ADR 0099).
PersonId TextGame::refusal_other(PersonId id, std::uint8_t errand, std::uint8_t place) const {
    if (zones_ == nullptr || agenda_ == nullptr) return kNobody;
    const std::int64_t today = world_.days_elapsed();
    const std::vector<PersonId> houses = provisional_households(world_, agenda_->data().params, demography_, today);
    const PersonId own = id <= houses.size() ? houses[id - 1] : kNobody;
    std::vector<PersonId> asked;
    for (const Event& e : world_.events().between(today, today)) {
        if (e.kind == event_kind::kErrandAnswer) asked.push_back(e.subject);
    }
    PersonId other = kNobody;
    std::int32_t best = -1;
    for (const PersonId p : world_.people().living()) {
        const Person& q = world_.people().all()[p - 1];
        const std::int64_t age = People::age_years(q, today);
        if (q.home != castro_ || p > houses.size() || houses[p - 1] == own || age < 16 || age > 55) continue;
        if (std::find(asked.begin(), asked.end(), p) != asked.end()) continue;
        if (zones_->foreseen_no(world_, p, errand, place) != zone_code::kOk) continue;
        const std::int32_t trust = assembly_ != nullptr ? assembly_->trust_of(p).value_or(50) : 50;
        if (trust > best) {
            best = trust;
            other = p;
        }
    }
    return other;
}

std::string TextGame::refusal_options(PersonId id, std::uint8_t errand, std::uint8_t place, std::int64_t days,
                                      std::uint8_t reason) const {
    if (prestige_ == nullptr || zones_ == nullptr || agenda_ == nullptr) return {};
    const CastroPrestige* c = prestige_->castro(castro_);
    if (c == nullptr) return {};
    const ZonesData& d = zones_->data();
    const PersonId other = refusal_other(id, errand, place);
    const ZonePlace* zp = d.place(place);
    const std::string place_word = zp != nullptr && !zp->words.empty() ? zp->words.front() : agenda_->data().places[place].id;
    std::string text = "\n      Dejarlo";
    if (other != kNobody) {
        text += " · Pedírselo a otra casa: «encargo " + std::to_string(other) + " " + d.errands[errand].id + " " + place_word +
                " " + std::to_string(days) + "» (" + plain_name(other) + ")";
    }
    const std::int32_t price = prestige_->command_price(world_, id, reason);
    if (price < 0) return other != kNobody ? text : std::string();  // a "no" that is not commanded (P651)
    if (c->rank < prestige_code::kListened) return text + " · Mandar: no, con «Te oyen» no te escuchan";
    const std::int32_t have = std::max(0, prestige_->available(world_, castro_) - pending_command_spend());
    if (have < price) {
        return text + " · Mandar · " + std::to_string(price) + ": te falta prestigio (tienes " + std::to_string(have) + ")";
    }
    return text + " · Mandar · " + std::to_string(price) + ": «mandar " + std::to_string(id) +
           "» (mañana va porque lo mandas; su casa te escuchará menos)";
}

void TextGame::impose_hint(const AssemblyDecision& d, std::ostream& out) const {
    if (prestige_ == nullptr || assembly_ == nullptr) return;
    if (d.outcome != assembly_outcome::kPostponed && d.outcome != assembly_outcome::kDeclined) return;
    if (assembly_->imposable(world_, d.order) == nullptr) return;
    const CastroPrestige* c = prestige_->castro(castro_);
    if (c == nullptr || c->rank < prestige_code::kCommand) return;
    const std::int32_t price =
        prestige_->impose_price(AssemblySystem::against_share(d, assembly_->data().params.neutral_band));
    out << "  Con «Mandas» puedes imponerla: Imponer · " << price << " («imponer " << d.order
        << "»); las casas que se opusieron te escucharán menos.\n";
}

std::int32_t TextGame::pending_command_spend() const {
    // What the orders already sent for tomorrow will spend (750 and 751): the
    // price is the one the core will see (trust and prestige only change in the
    // prestige system's day, after the orders are applied).
    std::int32_t total = 0;
    const std::int64_t today = world_.days_elapsed();
    for (const Order& o : world_.orders().all()) {
        if (o.status != OrderStatus::kPending || o.day != today + 1) continue;
        if (o.kind == order_kind::kCommandErrand && zones_ != nullptr) {
            if (const auto refused = zones_->open_refusal(world_, o.target, today)) {
                total += std::max(0, prestige_->command_price(world_, o.target, refused->reason));
            }
        } else if (o.kind == order_kind::kOpenReserve && food_ != nullptr) {
            total += food_->data().params.reserve_cost;  // 901 (E2d)
        } else if (o.kind == order_kind::kImpose && assembly_ != nullptr) {
            if (const AssemblyDecision* d = assembly_->imposable(world_, o.target)) {
                total += prestige_->impose_price(AssemblySystem::against_share(*d, assembly_->data().params.neutral_band));
            }
        }
    }
    return total;
}

bool TextGame::command_pending(std::uint32_t kind, std::uint32_t target) const {
    const std::int64_t today = world_.days_elapsed();
    for (const Order& o : world_.orders().all()) {
        if (o.status == OrderStatus::kPending && o.day == today + 1 && o.kind == kind && o.target == target) return true;
    }
    return false;
}

void TextGame::command_order(const std::string& command, std::span<const std::string_view> words, std::ostream& out) {
    const CastroPrestige* c = prestige_ != nullptr ? prestige_->castro(castro_) : nullptr;
    if (c == nullptr || zones_ == nullptr) {
        out << "En esta partida no hay mando (prestigio y rangos).\n";
        return;
    }
    // Everything that can be known today is checked when the order is written
    // (P686), in this order: the person, the "no" still open (P685), the rank,
    // a reason that is not commanded and the prestige.
    const std::int32_t have = std::max(0, prestige_->available(world_, castro_) - pending_command_spend());
    if (command == "mandar") {
        if (words.empty()) {
            out << "Di a quién mandas (nombre o número): «mandar <persona>» repite el último encargo que te rechazó.\n";
            return;
        }
        const std::vector<PersonId> who = find_people(words[0]);
        const bool digits = std::all_of(words[0].begin(), words[0].end(), [](char ch) { return ch >= '0' && ch <= '9'; });
        if (who.empty() && digits) {
            out << "No hay nadie con el número " << words[0] << ".\n";
            return;
        }
        if (who.size() != 1) {
            out << (who.empty() ? "No encuentro a «" : "Hay varias personas llamadas «") << words[0]
                << "»; usa su número (lo ves en «gente»).\n";
            return;
        }
        const PersonId id = who[0];
        const Person& person = world_.people().all()[id - 1];
        if (person.is_dead() || person.home != castro_) {
            out << plain_name(id) << (person.is_dead() ? " ha muerto.\n" : " no vive en el castro.\n");
            return;
        }
        const bool woman = person.sex == Sex::Female;
        if (command_pending(order_kind::kCommandErrand, id)) {
            out << "Ya " << (woman ? "la" : "lo") << " mandas para mañana.\n";
            return;
        }
        const std::int64_t today = world_.days_elapsed();
        const std::optional<ZonesSystem::OpenRefusal> refused = zones_->open_refusal(world_, id, today);
        if (!refused) {
            bool away = false;
            for (const Errand& e : zones_->errands()) away = away || e.person == id;
            if (away) {
                out << plain_name(id) << " ya está de encargo: no hay «no» que mandar.\n";
            } else {
                out << plain_name(id) << " no te ha dicho que no a ningún encargo estos días (o después dijo que sí): pídeselo con «encargo».\n";
            }
            return;
        }
        if (c->rank < prestige_code::kListened) {
            out << "Con «Te oyen» no puedes mandar: cuida a las casas para que te escuchen.\n";
            return;
        }
        const auto errand = static_cast<std::uint8_t>(refused->what & 0xFF);
        const std::string said = errand_no_words(zones_->data(), errand, refused->reason, woman);
        const std::int32_t price = prestige_->command_price(world_, id, refused->reason);
        if (price < 0) {
            out << "Eso no se manda: «" << said << "».\n";
            return;
        }
        if (have < price) {
            out << "Te falta prestigio: cuesta " << price << " y tienes " << have << ".\n";
            return;
        }
        OrderRequest r;
        r.kind = order_kind::kCommandErrand;
        r.target = id;
        r.params = {static_cast<std::int64_t>(errand), static_cast<std::int64_t>((refused->what >> 8) & 0xFF),
                    static_cast<std::int64_t>(refused->what >> 16), 0};
        send_build(r, out);
        out << "Te dijo: «" << said << "». Mañana irá porque " << (woman ? "la" : "lo") << " mandas: " << price
            << " de prestigio (te quedarán " << have - price << "), salvo que algo se lo impida (en cama, un niño de pecho).\n";
        return;
    }
    // imponer <n.º de orden>
    const std::optional<std::int64_t> number =
        words.empty() ? std::nullopt : std::optional<std::int64_t>(std::atoll(std::string(words[0]).c_str()));
    if (!number || *number <= 0) {
        out << "Di el número de la propuesta perdida («imponer <n.º>»; lo ves en «mis-ordenes»).\n";
        return;
    }
    if (c->rank < prestige_code::kCommand) {
        out << "Imponer solo con «Mandas» (estás en «" << rank_words(c->rank) << "»).\n";
        return;
    }
    const AssemblyDecision* d = assembly_ != nullptr ? assembly_->imposable(world_, static_cast<OrderId>(*number)) : nullptr;
    if (d == nullptr || command_pending(order_kind::kImpose, static_cast<std::uint32_t>(*number))) {
        out << "Esa no se puede imponer: solo una propuesta que perdió en la asamblea de esta estación, y una vez.\n";
        return;
    }
    const std::int32_t price = prestige_->impose_price(AssemblySystem::against_share(*d, assembly_->data().params.neutral_band));
    if (have < price) {
        out << "Te falta prestigio: cuesta " << price << " y tienes " << have << ".\n";
        return;
    }
    OrderRequest r;
    r.kind = order_kind::kImpose;
    r.target = static_cast<std::uint32_t>(*number);
    send_build(r, out);
}

}  // namespace galsim::text
