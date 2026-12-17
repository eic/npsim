#include <DDG4/Geant4SensDetAction.h>
#include <DDG4/Geant4VolumeManager.h>
#include <DDG4/Geant4Mapping.h>
#include <DDG4/Geant4Context.h>
#include <DDG4/Factories.h>
#include <DD4hep/Detector.h>
#include <DD4hep/IDDescriptor.h>
#include <G4Step.hh>
#include <G4VTouchable.hh>
#include <string>

namespace dd4hep {
  namespace sim {

    /** Filter out hits from specific sensitive volumes based on their name.
     *
     *  This is meant for the 2DStrip readout of MPGDs, where the sensitive
     * volume is subdivided in SUBVOLUMES of two distinct types, viz.:
     *  - Radiator SUBVOLUMES, collecting deposited energy @ simulation time,
     *  - Helper SUBVOLUMES, for supporting rawHits (originating from either
     *   simulation or real data taking) or else...
     *  Helper SUBVOLUMES are identified by a distinctive substring of their
     * name, typically "ThinGap". Rejecting their hits helps limiting the
     * size of output data. And this, harmlessly, given that they are very thin.
     * 
     */

    class VolumeNameRejectFilter : public Geant4Filter {
    protected:
      std::string m_targetString;

      mutable bool m_initialized{false};

      void initialize() const {
        if (m_initialized) return;
        m_initialized = true;
      }

    public:
      VolumeNameRejectFilter(Geant4Context* ctxt, const std::string& name)
        : Geant4Filter(ctxt, name) {
        declareProperty("TargetString", m_targetString);
      }

      virtual ~VolumeNameRejectFilter() = default;

      virtual bool operator()(const G4Step* step) const override {
        initialize();

        const G4VTouchable* touchable = step->GetPreStepPoint()->GetTouchable();
        if (!touchable || !touchable->GetVolume()) {
          return true;
        }
	// Get the name of the current volume, i.e. @ depth = 0.
	// (It is expected to be something like: 
	//  "AV_166!InnerMPGDBarrelModule_fwd_40#40!phiStripThinGap_13#13",
	// w/ its distinctive string at the end. => Therefore, reverse finding.)
	std::string volName = touchable->GetVolume(0)->GetName();
	if (volName.rfind(m_targetString) != std::string::npos) {
	  printout(DEBUG, name(), "Rejecting hit from volume \"%s\"", volName.c_str());
	  return false;
	}
	return true;
      }
    };

  } // namespace sim
} // namespace dd4hep
