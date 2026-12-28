#include "galsim/card_data.hpp"

#include <algorithm>
#include <utility>

namespace galsim {

static_assert(!kCardPhraseIds.back().empty(), "kCardPhraseIds must name every card_phrase");

namespace {

CardDataLoadResult fail(std::string message) {
    CardDataLoadResult result;
    result.error = std::move(message);
    return result;
}

std::string text_of(const json::Value* value) {
    if (value == nullptr) return {};
    const auto text = value->as_string();
    return text ? std::string(*text) : std::string();
}

constexpr std::size_t kMaxOptions = 6;

}  // namespace

const CardProposal* CardData::proposal(std::string_view id) const noexcept {
    for (const CardProposal& p : proposals) {
        if (p.proposal == id) return &p;
    }
    return nullptr;
}

CardDataLoadResult card_data_from_json(const json::Value& document) {
    if (text_of(document.find("esquema")) != "tarjetas") return fail("expected \"esquema\": \"tarjetas\"");
    const json::Value* records = document.find("registros");
    if (records == nullptr || !records->is_array() || records->size() == 0) {
        return fail("tarjetas: missing or empty \"registros\" array");
    }
    CardData data;
    std::array<bool, card_phrase::kCount> seen{};
    std::vector<std::string> ids;
    for (std::size_t i = 0; i < records->size(); ++i) {
        const json::Value& record = records->items()[i];
        const std::string where = "tarjetas registros[" + std::to_string(i) + "]";
        const std::string id = text_of(record.find("id"));
        if (id.empty()) return fail(where + ": missing \"id\"");
        if (std::find(ids.begin(), ids.end(), id) != ids.end()) return fail(where + ": repeated id \"" + id + "\"");
        ids.push_back(id);
        const std::string kind = text_of(record.find("tipo"));
        if (kind == "frase") {
            const auto it = std::find(kCardPhraseIds.begin(), kCardPhraseIds.end(), id);
            if (it == kCardPhraseIds.end()) return fail(where + ": unknown phrase \"" + id + "\"");
            const std::string text = text_of(record.find("texto"));
            if (text.empty()) return fail(where + ": \"texto\" must be a non-empty text");
            const auto at = static_cast<std::size_t>(it - kCardPhraseIds.begin());
            data.phrases[at] = text;
            seen[at] = true;
            continue;
        }
        if (kind != "propuesta") return fail(where + ": \"tipo\" must be frase or propuesta");
        CardProposal p;
        p.proposal = text_of(record.find("propuesta"));
        p.title = text_of(record.find("titulo"));
        p.situation = text_of(record.find("situacion"));
        p.if_not = text_of(record.find("si_no"));
        if (p.proposal.empty() || p.title.empty() || p.situation.empty() || p.if_not.empty()) {
            return fail(where + ": needs non-empty \"propuesta\", \"titulo\", \"situacion\" and \"si_no\"");
        }
        if (data.proposal(p.proposal) != nullptr) return fail(where + ": repeated proposal \"" + p.proposal + "\"");
        const json::Value* options = record.find("opciones");
        if (options == nullptr || !options->is_array() || options->size() == 0 || options->size() > kMaxOptions) {
            return fail(where + ": \"opciones\" must be a list of 1 to 6");
        }
        for (const json::Value& o : options->items()) {
            CardProposalOption option;
            option.id = text_of(o.find("id"));
            option.verb = text_of(o.find("verbo"));
            option.then = text_of(o.find("consecuencia"));
            if (option.id.empty() || option.verb.empty() || option.then.empty()) {
                return fail(where + ": every option needs non-empty \"id\", \"verbo\" and \"consecuencia\"");
            }
            if (std::any_of(p.options.begin(), p.options.end(), [&](const CardProposalOption& q) { return q.id == option.id; })) {
                return fail(where + ": repeated option \"" + option.id + "\"");
            }
            p.options.push_back(std::move(option));
        }
        data.proposals.push_back(std::move(p));
    }
    for (std::size_t k = 0; k < seen.size(); ++k) {
        if (!seen[k]) return fail("tarjetas: missing phrase \"" + std::string(kCardPhraseIds[k]) + "\"");
    }
    CardDataLoadResult result;
    result.data = std::move(data);
    return result;
}

CardDataLoadResult load_card_data(const std::string& path) {
    const json::ParseResult parsed = json::parse_file(path);
    if (!parsed) {
        return fail(path + ":" + std::to_string(parsed.error.line) + ":" + std::to_string(parsed.error.column) + ": " +
                    parsed.error.message);
    }
    CardDataLoadResult result = card_data_from_json(*parsed.value);
    if (!result) result.error = path + ": " + result.error;
    return result;
}

}  // namespace galsim
