#include "galsim/scenario.hpp"

#include <memory>
#include <utility>

namespace galsim {

CastroSetup setup_castro(World& world, std::size_t founders, const std::string& data_dir,
                         std::string_view name) {
    CastroSetup setup;
    if (founders > 0 && (name.empty() || name.size() > Settlements::kMaxNameBytes)) {
        setup.error = "invalid settlement name";
        return setup;
    }
    const DemographyLoadResult params = load_demography(data_dir + "/demografia.json");
    if (!params) {
        setup.error = params.error;
        return setup;
    }
    NameLoadResult names = load_names(data_dir + "/nombres.json");
    if (!names) {
        setup.error = names.error;
        return setup;
    }
    EpochLoadResult epochs = load_epochs(data_dir + "/epocas.json");
    if (!epochs) {
        setup.error = epochs.error;
        return setup;
    }
    auto* demography =
        static_cast<DemographySystem*>(world.add_system(std::make_unique<DemographySystem>(*params.params)));
    auto* naming = static_cast<NamingSystem*>(
        world.add_system(std::make_unique<NamingSystem>(std::move(*names.table), std::move(*epochs.table))));
    if (founders > 0) {
        setup.settlement = world.add_settlement(name, world.days_elapsed());
        demography->add_population(world, founders, setup.settlement);
    }
    naming->name_newcomers(world);
    setup.demography = demography;
    setup.naming = naming;
    return setup;
}

}  // namespace galsim
