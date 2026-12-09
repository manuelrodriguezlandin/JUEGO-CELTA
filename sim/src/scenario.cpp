#include "galsim/scenario.hpp"

#include <memory>

namespace galsim {

CastroSetup setup_castro(World& world, std::size_t founders, const std::string& data_dir) {
    CastroSetup setup;
    const DemographyLoadResult params = load_demography(data_dir + "/demografia.json");
    if (!params) {
        setup.error = params.error;
        return setup;
    }
    setup.demography =
        static_cast<DemographySystem*>(world.add_system(std::make_unique<DemographySystem>(*params.params)));
    if (founders > 0) setup.demography->add_population(world, founders);
    return setup;
}

}  // namespace galsim
