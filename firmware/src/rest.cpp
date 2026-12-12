#include "rest.h"
#include "bleedtest.h"
#include "lift.h"
#include "pendulum.h"
#include "revsrc.h"
#include "run.h"

namespace rest {
bool still() {
  return revsrc::standing() && !run::busy() && bleedtest::phase() == bleedtest::IDLE
      && !pendulum::requested() && !lift::moving();
}
}  // namespace rest
