#include "galsim/scenario.hpp"

#include <memory>
#include <utility>

namespace galsim {

CastroSetup setup_castro(World& world, std::size_t founders, const std::string& data_dir) {
    CastroSetup setup;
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
    if (founders > 0) demography->add_population(world, founders);
    naming->name_newcomers(world);
    setup.demography = demography;
    setup.naming = naming;
    return setup;
}

}  // namespace galsim
